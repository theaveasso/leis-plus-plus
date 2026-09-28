#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <math.h>
#include <stdlib.h>

#include <leis/leis.hpp>
#include <leis/window.hpp>

#include "quad_shared.h"
// #include "triangle_shared.h"

namespace lw = leis::window;

static leis::Span<uint32> readSpirv(const char* path);
static leis::PSO* loadGraphicsPSO(leis::Device* device, const char* stem);

constexpr uint32 kQuadCount = 500000;
constexpr uint32 kFramesInFlight = 2;
constexpr float kQuadHalfSize = 3.0f;
constexpr float kSwirlRadius = 40.0f;

int main()
{
    void* window = lw::openWindow("Leis::Sandbox", 1280, 720);
    if (!window)
    {
        fprintf(stderr, "lw::openWindow failed\n");
        return EXIT_FAILURE;
    }

    leis::DeviceInit init = leis::createDevice({ .window = window, .swapchainFormat = leis::Format::BGRA8_SRGB });
    if (init.error != leis::Error::NONE)
    {
        fprintf(stderr, "leis::createDevice failed\n");
        lw::closeWindow(window);
        return EXIT_FAILURE;
    }
    leis::Device* device = init.device;

    leis::ClearColor clear = { .r = 0.1f, .g = 0.4f, .b = 0.4f, .a = 1.0f };

    leis::Events events;

    leis::PSO* quadPSO = loadGraphicsPSO(device, "quad");
    if (!quadPSO)
    {
        fprintf(stderr, "leis::createGraphicsPSO failed\n");
        leis::destroyDevice(device);
        lw::closeWindow(window);
        return EXIT_FAILURE;
    }

    leis::GpuHeap heap = leis::createGpuHeap(device, kFramesInFlight * kQuadCount * sizeof(Quad));
    static float2 basePositions[kQuadCount];
    static uint32 colors[kQuadCount];
    uint32 seed = 12345;
    for (uint32 i = 0; i < kQuadCount; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        const float x = float(seed >> 8) / 16777216.0f;
        seed = seed * 1664525u + 1013904223u;
        const float y = float(seed >> 8) / 16777216.0f;
        seed = seed * 1664525u + 1013904223u;
        basePositions[i] = { .x = x, .y = y };
        colors[i] = seed | 0xFF000000u;
    }

    leis::TimelineSemaphore* timeline = leis::createTimelineSemaphore(device);
    uint64 frameValue = 0;
    leis::TimelinePoint slotPoints[kFramesInFlight] = {};
    uint32 slot = 0;

    while (lw::pumpWindow(window, events))
    {
        leis::SwapchainFrame frame = leis::acquire(device);
        if (!frame.view)
            continue;

        if (slotPoints[slot].semaphore)
            leis::waitTimeline(slotPoints[slot]);

        Quad* cpuQuads = reinterpret_cast<Quad*>(heap.range.cpu) + slot * kQuadCount;
        Quad* gpuQuads = reinterpret_cast<Quad*>(heap.range.gpu) + slot * kQuadCount;

        const float2 passSize = { .x = float(frame.extentX), .y = float(frame.extentY) };
        const float t = float(frameValue) / 60.0f;
        for (uint32 i = 0; i < kQuadCount; ++i)
        {
            const float cx = basePositions[i].x * passSize.x + sinf(t + float(i) * 0.1f) * kSwirlRadius;
            const float cy = basePositions[i].y * passSize.y + cosf(t + float(i) * 0.1f) * kSwirlRadius;
            cpuQuads[i] = {
                .min = { .x = cx - kQuadHalfSize, .y = cy - kQuadHalfSize },
                .max = { .x = cx + kQuadHalfSize, .y = cy + kQuadHalfSize },
                .color = colors[i],
            };
        }
        const QuadConstants constants = { .quads = gpuQuads, .passSize = passSize };
        leis::CommandBuffer* cmd = leis::beginCommands(device);
        leis::beginRendering(cmd, { .colors = { { .view = frame.view, .load = leis::LoadOp::CLEAR, .clear = clear } } });
        leis::bindPSO(cmd, quadPSO);
        leis::draw(cmd, constants, kQuadCount * 6);
        leis::endRendering(cmd);
        leis::submitAndPresent(device, { cmd }, { .semaphore = timeline, .value = ++frameValue });

        slotPoints[slot] = { .semaphore = timeline, .value = frameValue };
        slot = (slot + 1) % kFramesInFlight;
    }
    leis::waitIdle(device);
    leis::destroyTimelineSemaphore(timeline);
    leis::destroyGpuHeap(heap);
    leis::destroyPSO(quadPSO);
    leis::destroyDevice(init.device);
    lw::closeWindow(window);
    return 0;
}

static leis::Span<uint32> readSpirv(const char* path)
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

static leis::PSO* loadGraphicsPSO(leis::Device* device, const char* stem)
{
    char vertPath[64];
    char fragPath[64];
    snprintf(vertPath, sizeof(vertPath), "%s.vert.spv", stem);
    snprintf(fragPath, sizeof(fragPath), "%s.frag.spv", stem);
    const leis::Span<uint32> vertex = readSpirv(vertPath);
    const leis::Span<uint32> fragment = readSpirv(fragPath);
    leis::PSO* pso = nullptr;
    if (vertex.data && fragment.data)
        pso = leis::createGraphicsPSO(device, { .vertexSpirv = vertex, .fragmentSpirv = fragment, .colorTargets = { { .format = leis::Format::BGRA8_SRGB } } });
    free(vertex.data);
    free(fragment.data);
    return pso;
}
