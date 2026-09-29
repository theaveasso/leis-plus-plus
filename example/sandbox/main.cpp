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

static leis::Span<uint32> ReadSpirv(const char* path);
static leis::PSO* LoadGraphicsPSO(leis::Device* device, const char* stem);
static leis::PSO* LoadComputePSO(leis::Device* Device, const char* Stem);

constexpr uint32 UNIT_COUNT = 1000000;
constexpr uint32 FRAMES_IN_FLIGHT = 2;
constexpr uint32 WINDOW_WIDTH = 1280;
constexpr uint32 WINDOW_HEIGHT = 720;
constexpr float MAX_SPEED = 100.0f;

int main()
{
    void* Window = lw::openWindow("Leis::Sandbox", WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!Window)
    {
        fprintf(stderr, "lw::openWindow failed\n");
        return EXIT_FAILURE;
    }

    leis::DeviceInit Init = leis::createDevice({ .window = Window, .swapchainFormat = leis::Format::BGRA8_SRGB });
    if (Init.error != leis::Error::NONE)
    {
        fprintf(stderr, "leis::createDevice failed\n");
        lw::closeWindow(Window);
        return EXIT_FAILURE;
    }
    leis::Device* Device = Init.device;

    leis::PSO* QuadPSO = LoadGraphicsPSO(Device, "quad");
    leis::PSO* MovePSO = LoadComputePSO(Device, "move");
    if (!QuadPSO || !MovePSO)
    {
        fprintf(stderr, "createPSO failed\n");
        if (QuadPSO)
            leis::destroyPSO(QuadPSO);
        if (MovePSO)
            leis::destroyPSO(MovePSO);
        leis::destroyDevice(Device);
        lw::closeWindow(Window);
        return EXIT_FAILURE;
    }

    leis::GpuHeap Heap = leis::createGpuHeap(Device, UNIT_COUNT * (sizeof(unit) + sizeof(quad)));
    unit* CpuUnits = reinterpret_cast<unit*>(Heap.range.cpu);
    unit* GpuUnits = reinterpret_cast<unit*>(Heap.range.gpu);
    quad* GpuQuads = reinterpret_cast<quad*>(Heap.range.gpu + UNIT_COUNT * sizeof(unit));

    uint32 Seed = 12345;
    for (uint32 I = 0; I < UNIT_COUNT; ++I)
    {
        float R[4];
        for (uint32 J = 0; J < 4; ++J)
        {
            Seed = Seed * 1664525u + 1013904223u;
            R[J] = float(Seed >> 8) / 16777216.0f;
        }
        CpuUnits[I] = {
            .Position = { .x = R[0] * WINDOW_WIDTH, .y = R[1] * WINDOW_HEIGHT },
            .Velocity = { .x = (R[2] * 2.0f - 1.0f) * MAX_SPEED, .y = (R[3] * 2.0f - 1.0f) * MAX_SPEED },
            .Color = Seed | 0xFF000000u,
        };
    }

    leis::TimelineSemaphore* Timeline = leis::createTimelineSemaphore(Device);
    uint64 FrameValue = 0;
    leis::TimelinePoint SlotPoints[FRAMES_IN_FLIGHT] = {};
    uint32 Slot = 0;
    const leis::clear_color Clear = { .r = 0.1f, .g = 0.4f, .b = 0.4f, .a = 1.0f };

    leis::Events Events;
    while (lw::pumpWindow(Window, Events))
    {
        leis::SwapchainFrame Frame = leis::acquire(Device);
        if (!Frame.view)
            continue;

        if (SlotPoints[Slot].semaphore)
            leis::waitTimeline(SlotPoints[Slot]);

        const float2 PassSize = { .x = float(Frame.extentX), .y = float(Frame.extentY) };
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
        leis::CommandBuffer* Cmd = leis::beginCommands(Device);

        leis::Barrier(Cmd, leis::stage::Stage_Compute | leis::stage::Stage_Vertex, leis::access::Access_ShaderWrite, leis::Stage_Compute, leis::access::Access_ShaderRead | leis::access::Access_ShaderWrite);
        leis::BindPSO(Cmd, MovePSO);
        leis::Dispatch(Cmd, MoveConstants, { .x = (UNIT_COUNT + 63) / 64, .y = 1, .z = 1 });
        leis::Barrier(Cmd, leis::stage::Stage_Compute, leis::access::Access_ShaderWrite, leis::Stage_Vertex, leis::access::Access_ShaderRead);

        leis::BeginRendering(Cmd, { .colors = { { .view = Frame.view, .load = leis::LoadOp::CLEAR, .Clear = Clear } } });
        leis::BindPSO(Cmd, QuadPSO);
        leis::Draw(Cmd, QuadConstants, UNIT_COUNT * 6);
        leis::EndRendering(Cmd);
        leis::SubmitAndPresent(Device, { Cmd }, { .semaphore = Timeline, .value = ++FrameValue });

        SlotPoints[Slot] = { .semaphore = Timeline, .value = FrameValue };
        Slot = (Slot + 1) % FRAMES_IN_FLIGHT;
    }
    leis::waitIdle(Device);
    leis::destroyTimelineSemaphore(Timeline);
    leis::destroyGpuHeap(Heap);
    leis::destroyPSO(QuadPSO);
    leis::destroyPSO(MovePSO);
    leis::destroyDevice(Device);
    lw::closeWindow(Window);
    return 0;
}

static leis::Span<uint32> ReadSpirv(const char* path)
{
    const leis::Span<byte> file = lw::readFile(path);
    if (file.size % 4 != 0)
    {
        fprintf(stderr, "readSpirv: %s is %zu bytes, not a multiple of 4\n", path, file.size);
        free(file.data);
        return {};
    }
    return { reinterpret_cast<uint32*>(file.data), file.size / 4 };
}

static leis::PSO* LoadGraphicsPSO(leis::Device* device, const char* stem)
{
    char vertPath[64];
    char fragPath[64];
    snprintf(vertPath, sizeof(vertPath), "%s.vert.spv", stem);
    snprintf(fragPath, sizeof(fragPath), "%s.frag.spv", stem);
    const leis::Span<uint32> vertex = ReadSpirv(vertPath);
    const leis::Span<uint32> fragment = ReadSpirv(fragPath);
    leis::PSO* pso = nullptr;
    if (vertex.data && fragment.data)
        pso = leis::createGraphicsPSO(device, { .vertexSpirv = vertex, .fragmentSpirv = fragment, .colorTargets = { { .format = leis::Format::BGRA8_SRGB } } });
    free(vertex.data);
    free(fragment.data);
    return pso;
}

static leis::PSO* LoadComputePSO(leis::Device* Device, const char* Stem)
{
    char ComputePath[64];
    snprintf(ComputePath, sizeof(ComputePath), "%s.comp.spv", Stem);
    const leis::Span<uint32> Compute = ReadSpirv(ComputePath);
    leis::PSO* PSO = nullptr;
    if (Compute.data)
        PSO = leis::createComputePSO(Device, { .computeSpirv = Compute });
    free(Compute.data);
    return PSO;
}
