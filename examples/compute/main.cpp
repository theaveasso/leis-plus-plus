#include "compute_shared.h"

#include <cmath>
#include <cstdlib>
#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

struct app {
    leis::window* Window = nullptr;
    leis::device* Device = nullptr;
    leis::gpu_heap Heap = {};
    leis::command_pool* Pools[2] = {};
    leis::timeline_point Completion = {};
    leis::pso* CompactPSO = nullptr;
    leis::pso* BuildArgsPSO = nullptr;
    leis::pso* SpawnPSO = nullptr;
    leis::pso* ComputePSO = nullptr;
    leis::pso* GraphicsPSO = nullptr;
};

static bool InitApp(app* App, const leis::window_desc* WindowDesc);
static void DestroyApp(app* App);

int main() {
    app App = {};
    const leis::window_desc WindowDesc = {.Width = WINDOW_WIDTH, .Height = WINDOW_HEIGHT, .Title = "Leis Compute"};
    bool Okay = InitApp(&App, &WindowDesc);
    if (Okay) {
        u64 Offset = 0;
        leis::gpu_cpu_range<particle> Particles = leis::Allocate<particle>(&App.Heap, &Offset, MAX_PARTICLES);
        for (u32 I = 0; I < MAX_PARTICLES; ++I) {
            Particles.Cpu[I] = {.Position = {0.0, 0.0}, .Velocity = {0.0, 0.0}, .Age = 0, .Lifespan = 0};
        }

        leis::gpu_cpu_range<u32> AliveList = leis::Allocate<u32>(&App.Heap, &Offset, MAX_PARTICLES);

        leis::gpu_cpu_range<dispatch_args> DispatchArgs = leis::Allocate<dispatch_args>(&App.Heap, &Offset, 1);
        DispatchArgs.Cpu[0] = {.X = 0, .Y = 0, .Z = 0};

        leis::gpu_cpu_range<draw_args> DrawArgs = leis::Allocate<draw_args>(&App.Heap, &Offset, 1);
        DrawArgs.Cpu[0] = {.VertexCount = 6, .InstanceCount = 0, .FirstVertex = 0, .FirstInstance = 0};

        const f32 Dt = 1.0f / 60;
        f32 Time = 0, SpawnAccum = 0;
        u32 SpawnHead = 0;
        while (!leis::WindowShouldClose(App.Window)) {
            leis::PumpEvents(App.Window);
            if (App.Completion.Value >= 2) {
                leis::WaitTimeline({.Semaphore = App.Completion.Semaphore, .Value = App.Completion.Value - 1});
            }

            leis::command_pool* Pool = App.Pools[App.Completion.Value % 2];
            leis::ResetCommandPool(Pool);
            leis::command_buffer* Cmd = leis::BeginCommands(Pool);

            if (!leis::Acquire(Cmd)) {
                continue;
            }

            int Width = 0, Height = 0;
            leis::GetSwapchainExtent(App.Device, &Width, &Height);

            Time += Dt;
            const f32 SpawnRate = 3000.0f + 2500.0f * sinf(Time);
            SpawnAccum += SpawnRate * Dt;
            const u32 SpawnCount = (u32)SpawnAccum;
            SpawnAccum -= (f32)SpawnCount;

            particle_root Root = {
                .ParticlePtr = Particles.Gpu,
                .AliveListPtr = AliveList.Gpu,
                .DispatchArgs = DispatchArgs.Gpu,
                .DrawArgs = DrawArgs.Gpu,
                .Count = MAX_PARTICLES,
                .Dt = Dt,
                .Aspect = (f32)Width / (f32)Height,
                .Size = 0.005f,
                .SpawnHead = SpawnHead,
                .SpawnCount = SpawnCount,
                .Time = Time,
            };

            u32 SpawnGroups = (SpawnCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
            if (SpawnGroups == 0) {
                SpawnGroups = 1;
            }
            leis::Barrier(Cmd);
            leis::BindPSO(Cmd, App.SpawnPSO);
            leis::Dispatch(Cmd, Root, SpawnGroups);

            const u32 AllGroups = (MAX_PARTICLES + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
            leis::Barrier(Cmd);
            leis::BindPSO(Cmd, App.CompactPSO);
            leis::Dispatch(Cmd, Root, AllGroups);

            leis::Barrier(Cmd);
            leis::BindPSO(Cmd, App.BuildArgsPSO);
            leis::Dispatch(Cmd, Root, 1);

            leis::Barrier(Cmd);
            leis::BindPSO(Cmd, App.ComputePSO);
            leis::DispatchIndirect(Cmd, Root, &App.Heap, DispatchArgs.Gpu);
            leis::Barrier(Cmd);

            leis::rendering_desc PassDesc = {.Colors = {{.Clear = {0.1f, 0.4f, 0.7f, 1.0f}}}};
            leis::BeginRendering(Cmd, &PassDesc);
            leis::BindPSO(Cmd, App.GraphicsPSO);
            leis::SetCullMode(Cmd, leis::cull_mode::CULL_MODE_NONE);
            leis::DrawIndirect(Cmd, Root, &App.Heap, DrawArgs.Gpu);
            leis::EndRendering(Cmd);
            leis::EndCommands(Cmd);

            SpawnHead = (SpawnHead + SpawnCount) % MAX_PARTICLES;
            App.Completion.Value++;
            leis::submit_desc SubmitDesc = {.Commands = Cmd, .Completion = App.Completion};
            leis::SubmitAndPresent(&SubmitDesc);
        }
    }
    DestroyApp(&App);
    return EXIT_SUCCESS;
}

static bool InitApp(app* App, const leis::window_desc* WindowDesc) {
    if (App->Window = leis::OpenWindow(WindowDesc); !App->Window) {
        return false;
    }

    leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(App->Window)};
    if (App->Device = leis::InitDevice(&DeviceDesc); !App->Device) {
        return false;
    }

    if (App->Heap = leis::CreateGpuHeap(App->Device, (u64)64 * 1024 * 1024); !App->Heap.Owner) {
        return false;
    }

    App->Pools[0] = leis::CreateCommandPool(App->Device);
    App->Pools[1] = leis::CreateCommandPool(App->Device);
    if (!App->Pools[0] || !App->Pools[1]) {
        return false;
    }

    if (App->Completion.Semaphore = leis::CreateTimelineSemaphore(App->Device); !App->Completion.Semaphore) {
        return false;
    }

    leis::compute_pso_desc CompactDesc = {.ComputeSpv = leis::ReadSpv("compact.comp.spv")};
    if (App->CompactPSO = leis::CreateComputePSO(App->Device, &CompactDesc); !App->CompactPSO) {
        return false;
    }

    leis::compute_pso_desc BuildArgsDesc = {.ComputeSpv = leis::ReadSpv("build_args.comp.spv")};
    if (App->BuildArgsPSO = leis::CreateComputePSO(App->Device, &BuildArgsDesc); !App->BuildArgsPSO) {
        return false;
    }

    leis::compute_pso_desc SpawnDesc = {.ComputeSpv = leis::ReadSpv("spawn.comp.spv")};
    if (App->SpawnPSO = leis::CreateComputePSO(App->Device, &SpawnDesc); !App->SpawnPSO) {
        return false;
    }

    leis::compute_pso_desc ComputeDesc = {.ComputeSpv = leis::ReadSpv("compute.comp.spv")};
    if (App->ComputePSO = leis::CreateComputePSO(App->Device, &ComputeDesc); !App->ComputePSO) {
        return false;
    }

    leis::graphics_pso_desc GraphicsDesc = {
        .VertexSpv = leis::ReadSpv("compute.vert.spv"),
        .FragmentSpv = leis::ReadSpv("compute.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(App->Device)},
        .ColorCount = 1,
        .BlendMode = leis::blend_mode::BLEND_MODE_ADDITIVE,
    };
    if (App->GraphicsPSO = leis::CreateGraphicsPSO(App->Device, &GraphicsDesc); !App->GraphicsPSO) {
        return false;
    }

    return true;
}

static void DestroyApp(app* App) {
    leis::WaitIdle(App->Device);
    if (App->GraphicsPSO) {
        leis::DestroyPSO(App->GraphicsPSO);
    }
    if (App->ComputePSO) {
        leis::DestroyPSO(App->ComputePSO);
    }
    if (App->SpawnPSO) {
        leis::DestroyPSO(App->SpawnPSO);
    }
    if (App->BuildArgsPSO) {
        leis::DestroyPSO(App->BuildArgsPSO);
    }
    if (App->CompactPSO) {
        leis::DestroyPSO(App->CompactPSO);
    }
    if (App->Completion.Semaphore) {
        leis::DestroyTimelineSemaphore(App->Completion.Semaphore);
    }
    if (App->Pools[1]) {
        leis::DestroyCommandPool(App->Pools[1]);
    }
    if (App->Pools[0]) {
        leis::DestroyCommandPool(App->Pools[0]);
    }
    if (App->Heap.Owner) {
        leis::DestroyGpuHeap(&App->Heap);
    }
    if (App->Device) {
        leis::DestroyDevice(App->Device);
    }
    if (App->Window) {
        leis::CloseWindow(App->Window);
    }
}
