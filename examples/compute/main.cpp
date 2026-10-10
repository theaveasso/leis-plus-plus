#include <cmath>
#include <cstdlib>

#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

#include "compute_shared.h"

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

static f32 RandomRange(f32 Min, f32 Max)
{
    const f32 T = (f32)rand() / ((f32)RAND_MAX + 1.0f);
    return Min + (Max - Min) * T;
}

struct app
{
    leis::window *Window = nullptr;
    leis::device *Device = nullptr;
    leis::gpu_heap Heap = {};
    leis::command_pool *Pools[2] = {};
    leis::timeline_point Completion = {};
    leis::pso *ComputePSO = nullptr;
    leis::pso *GraphicsPSO = nullptr;
};

static bool InitApp(app *App, int Width, int Height, const char *Title);
static void DestroyApp(app *App);

constexpr u32 PARTICLE_COUNT = 1'000;

int main()
{
    app App = {};
    bool Okay = InitApp(&App, WINDOW_WIDTH, WINDOW_HEIGHT, "Leis Compute");
    if(Okay)
    {
        u64 Offset = 0;
        leis::gpu_cpu_range<particle> Particles = leis::Allocate<particle>(&App.Heap, &Offset, PARTICLE_COUNT);
        srand(12345);
        for(u32 I = 0; I < PARTICLE_COUNT; ++I)
        {
            const f32 Angle = RandomRange(0.0f, 2.0f * 3.14159265f);
            const f32 Speed = RandomRange(0.2f, 0.6f);

            Particles.Cpu[I] = {
                .Position = {RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f)},
                .Velocity = {cosf(Angle) * Speed, sinf(Angle) * Speed},
            };
        }

        while(!leis::WindowShouldClose(App.Window))
        {
            leis::PumpEvents();
            if(App.Completion.Value >= 2) leis::WaitTimeline({.Semaphore = App.Completion.Semaphore, .Value = App.Completion.Value - 1});

            leis::command_pool *Pool = App.Pools[App.Completion.Value % 2];
            leis::ResetCommandPool(Pool);
            leis::command_buffer *Cmd = leis::BeginCommands(Pool);

            if(!leis::Acquire(Cmd)) continue;

            int Width = 0, Height = 0;
            leis::GetSwapchainExtent(App.Device, &Width, &Height);

            particle_root Root = {
                .ParticlePtr = Particles.Gpu,
                .Count = PARTICLE_COUNT,
                .Dt = (f32)1 / 60,
                .Size = 0.005,
                .Aspect = (f32)Width / (f32)Height,
            };

            const u32 GroupsX = (PARTICLE_COUNT + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
            leis::Barrier(Cmd);
            leis::BindPSO(Cmd, App.ComputePSO);
            leis::Dispatch(Cmd, Root, GroupsX);
            leis::Barrier(Cmd);

            leis::rendering_desc PassDesc = {.Colors = {{.Clear = {0.1, 0.4, 0.7, 1.0}}}};
            leis::BeginRendering(Cmd, &PassDesc);
            leis::BindPSO(Cmd, App.GraphicsPSO);
            leis::Draw(Cmd, Root, 6, PARTICLE_COUNT);
            leis::EndRendering(Cmd);
            leis::EndCommands(Cmd);

            App.Completion.Value++;
            leis::submit_desc SubmitDesc = {.Commands = Cmd, .Completion = App.Completion};
            leis::SubmitAndPresent(&SubmitDesc);
        }
    }
    DestroyApp(&App);
    return EXIT_SUCCESS;
}

static bool InitApp(app *App, int Width, int Height, const char *Title)
{
    App->Window = leis::OpenWindow(Width, Height, Title);
    if(!App->Window) return false;

    leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(App->Window)};
    App->Device = leis::InitDevice(&DeviceDesc);
    if(!App->Device) return false;

    App->Heap = leis::CreateGpuHeap(App->Device, (u64)64 * 1024 * 1024);
    if(!App->Heap.Owner) return false;

    App->Pools[0] = leis::CreateCommandPool(App->Device);
    App->Pools[1] = leis::CreateCommandPool(App->Device);
    if(!App->Pools[0] || !App->Pools[1]) return false;

    App->Completion.Semaphore = leis::CreateTimelineSemaphore(App->Device);
    if(!App->Completion.Semaphore) return false;

    leis::compute_pso_desc ComputeDesc = {
        .ComputeSpv = leis::ReadSpv("compute.comp.spv"),
    };
    App->ComputePSO = leis::CreateComputePSO(App->Device, &ComputeDesc);
    if(!App->ComputePSO) return false;

    leis::graphics_pso_desc GraphicsDesc = {
        .VertexSpv = leis::ReadSpv("compute.vert.spv"),
        .FragmentSpv = leis::ReadSpv("compute.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(App->Device)},
        .ColorCount = 1,
    };
    App->GraphicsPSO = leis::CreateGraphicsPSO(App->Device, &GraphicsDesc);
    if(!App->GraphicsPSO) return false;

    return true;
}

static void DestroyApp(app *App)
{
    leis::WaitIdle(App->Device);
    if(App->GraphicsPSO) leis::DestroyPSO(App->GraphicsPSO);
    if(App->ComputePSO) leis::DestroyPSO(App->ComputePSO);
    if(App->Completion.Semaphore) leis::DestroyTimelineSemaphore(App->Completion.Semaphore);
    if(App->Pools[1]) leis::DestroyCommandPool(App->Pools[1]);
    if(App->Pools[0]) leis::DestroyCommandPool(App->Pools[0]);
    if(App->Heap.Owner) leis::DestroyGpuHeap(&App->Heap);
    if(App->Device) leis::DestroyDevice(App->Device);
    if(App->Window) leis::CloseWindow(App->Window);
}
