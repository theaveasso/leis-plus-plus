#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <math.h>
#include <stdlib.h>

#include <leis/leis.hpp>
#include <leis/window.hpp>

#include "move_shared.h"

namespace lw = leis::window;

static leis::span<u32> ReadSpirv(const char* Path);
static leis::pso* LoadGraphicsPSO(leis::device* Device, const char* Stem);
static leis::pso* LoadComputePSO(leis::device* Device, const char* Stem);

constexpr u32 UNIT_COUNT = 1000000;
constexpr u32 FRAMES_IN_FLIGHT = 2;
constexpr u32 WINDOW_WIDTH = 1280;
constexpr u32 WINDOW_HEIGHT = 720;
constexpr r32 MAX_SPEED = 100.0f;

int main()
{
    void* Window = lw::OpenWindow("Leis::Sandbox", WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!Window)
    {
        fprintf(stderr, "lw::OpenWindow failed\n");
        return EXIT_FAILURE;
    }

    leis::device_init Init = leis::CreateDevice({ .Window = Window, .SwapchainFormat = leis::Format_BGRA8_SRGB });
    if (Init.Error != leis::Error_None)
    {
        fprintf(stderr, "leis::CreateDevice failed\n");
        lw::CloseWindow(Window);
        return EXIT_FAILURE;
    }
    leis::device* Device = Init.Device;

    leis::pso* QuadPSO = LoadGraphicsPSO(Device, "quad");
    leis::pso* MovePSO = LoadComputePSO(Device, "move");
    if (!QuadPSO || !MovePSO)
    {
        fprintf(stderr, "CreatePSO failed\n");
        if (QuadPSO)
            leis::DestroyPSO(QuadPSO);
        if (MovePSO)
            leis::DestroyPSO(MovePSO);
        leis::DestroyDevice(Device);
        lw::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::gpu_heap Heap = leis::CreateGpuHeap(Device, UNIT_COUNT * (sizeof(unit) + sizeof(quad)));
    unit* CpuUnits = reinterpret_cast<unit*>(Heap.Range.Cpu);
    unit* GpuUnits = reinterpret_cast<unit*>(Heap.Range.Gpu);
    quad* GpuQuads = reinterpret_cast<quad*>(Heap.Range.Gpu + UNIT_COUNT * sizeof(unit));

    u32 Seed = 12345;
    for (u32 I = 0; I < UNIT_COUNT; ++I)
    {
        r32 R[4];
        for (u32 J = 0; J < 4; ++J)
        {
            Seed = Seed * 1664525u + 1013904223u;
            R[J] = r32(Seed >> 8) / 16777216.0f;
        }
        CpuUnits[I] = {
            .Position = { .x = R[0] * WINDOW_WIDTH, .y = R[1] * WINDOW_HEIGHT },
            .Velocity = { .x = (R[2] * 2.0f - 1.0f) * MAX_SPEED, .y = (R[3] * 2.0f - 1.0f) * MAX_SPEED },
            .Color = Seed | 0xFF000000u,
        };
    }

    leis::timeline_semaphore* Timeline = leis::CreateTimelineSemaphore(Device);
    u64 FrameValue = 0;
    leis::timeline_point SlotPoints[FRAMES_IN_FLIGHT] = {};
    u32 Slot = 0;
    const leis::clear_color Clear = { .r = 0.1f, .g = 0.4f, .b = 0.4f, .a = 1.0f };

    leis::events Events;
    while (lw::PumpWindow(Window, Events))
    {
        leis::swapchain_frame Frame = leis::Acquire(Device);
        if (!Frame.View)
            continue;

        if (SlotPoints[Slot].Semaphore)
            leis::WaitTimeline(SlotPoints[Slot]);

        const float2 PassSize = { .x = r32(Frame.ExtentX), .y = r32(Frame.ExtentY) };
        const move_constants MoveConstants = {
            .Units = GpuUnits,
            .Quads = GpuQuads,
            .PassSize = PassSize,
            .Count = UNIT_COUNT,
            .Dt = 1.0f / 60.0f,
        };
        const quad_constants QuadConstants = {
            .Quads = GpuQuads,
            .PassSize = PassSize,
        };
        leis::command_buffer* Cmd = leis::BeginCommands(Device);

        leis::Barrier(Cmd, leis::Stage_Compute | leis::Stage_Vertex, leis::Access_ShaderWrite, leis::Stage_Compute, leis::Access_ShaderRead | leis::Access_ShaderWrite);
        leis::BindPSO(Cmd, MovePSO);
        leis::Dispatch(Cmd, MoveConstants, { .x = (UNIT_COUNT + 63) / 64, .y = 1, .z = 1 });
        leis::Barrier(Cmd, leis::Stage_Compute, leis::Access_ShaderWrite, leis::Stage_Vertex, leis::Access_ShaderRead);

        leis::BeginRendering(Cmd, { .Colors = { { .View = Frame.View, .Load = leis::LoadOp_Clear, .Clear = Clear } } });
        leis::BindPSO(Cmd, QuadPSO);
        leis::Draw(Cmd, QuadConstants, UNIT_COUNT * 6);
        leis::EndRendering(Cmd);
        leis::SubmitAndPresent(Device, { Cmd }, { .Semaphore = Timeline, .Value = ++FrameValue });

        SlotPoints[Slot] = { .Semaphore = Timeline, .Value = FrameValue };
        Slot = (Slot + 1) % FRAMES_IN_FLIGHT;
    }
    leis::WaitIdle(Device);
    leis::DestroyTimelineSemaphore(Timeline);
    leis::DestroyGpuHeap(Heap);
    leis::DestroyPSO(QuadPSO);
    leis::DestroyPSO(MovePSO);
    leis::DestroyDevice(Device);
    lw::CloseWindow(Window);
    return 0;
}

static leis::span<u32> ReadSpirv(const char* Path)
{
    const leis::span<byte> File = lw::ReadFile(Path);
    if (File.Size % 4 != 0)
    {
        fprintf(stderr, "ReadSpirv: %s is %zu bytes, not a multiple of 4\n", Path, File.Size);
        free(File.Data);
        return {};
    }
    return { reinterpret_cast<u32*>(File.Data), File.Size / 4 };
}

static leis::pso* LoadGraphicsPSO(leis::device* Device, const char* Stem)
{
    char VertPath[64];
    char FragPath[64];
    snprintf(VertPath, sizeof(VertPath), "%s.vert.spv", Stem);
    snprintf(FragPath, sizeof(FragPath), "%s.frag.spv", Stem);
    const leis::span<u32> Vertex = ReadSpirv(VertPath);
    const leis::span<u32> Fragment = ReadSpirv(FragPath);
    leis::pso* PSO = nullptr;
    if (Vertex.Data && Fragment.Data)
        PSO = leis::CreateGraphicsPSO(Device, { .VertexSpirv = Vertex, .FragmentSpirv = Fragment, .ColorTargets = { { .Format = leis::Format_BGRA8_SRGB } } });
    free(Vertex.Data);
    free(Fragment.Data);
    return PSO;
}

static leis::pso* LoadComputePSO(leis::device* Device, const char* Stem)
{
    char ComputePath[64];
    snprintf(ComputePath, sizeof(ComputePath), "%s.comp.spv", Stem);
    const leis::span<u32> Compute = ReadSpirv(ComputePath);
    leis::pso* PSO = nullptr;
    if (Compute.Data)
        PSO = leis::CreateComputePSO(Device, { .ComputeSpirv = Compute });
    free(Compute.Data);
    return PSO;
}
