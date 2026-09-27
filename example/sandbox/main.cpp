#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <stdlib.h>

#include <leis/leis.hpp>
#include <leis/window.hpp>

#include "triangle_shared.h"

namespace lw = leis::window;

static leis::Span<uint32> readSpirv(const char* path);
static leis::PSO* loadGraphicsPSO(leis::Device* device, const char* stem);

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

    leis::PSO* trianglePSO = loadGraphicsPSO(device, "triangle");
    if (!trianglePSO)
    {
        fprintf(stderr, "leis::createGraphicsPSO failed\n");
        leis::destroyDevice(device);
        lw::closeWindow(window);
        return EXIT_FAILURE;
    }

    leis::GpuHeap heap = leis::createGpuHeap(device, 1024 * 1024);
    float2* positions = reinterpret_cast<float2*>(heap.range.cpu);
    positions[0] = { .x = 0.0f, .y = -0.5f };
    positions[1] = { .x = 0.5f, .y = 0.5f };
    positions[2] = { .x = -0.5f, .y = 0.5f };

    const TriangleConstants constants = { .positions = reinterpret_cast<float2*>(heap.range.gpu) };

    while (lw::pumpWindow(window, events))
    {
        leis::SwapchainFrame frame = leis::acquire(device);
        if (!frame.view)
            continue;

        leis::CommandBuffer* cmd = leis::beginCommands(device);
        leis::beginRendering(cmd, { .colors = { { .view = frame.view, .load = leis::LoadOp::CLEAR, .clear = clear } } });
        leis::bindPSO(cmd, trianglePSO);
        leis::draw(cmd, constants, 3);
        leis::endRendering(cmd);
        leis::submitAndPresent(device, { cmd }, {});
    }
    leis::waitIdle(device);
    leis::destroyGpuHeap(heap);
    leis::destroyPSO(trianglePSO);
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
