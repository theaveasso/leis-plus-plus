#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <leis/leis.hpp>
#include <leis/window.hpp>

namespace lw = leis::window;

int main()
{
    void* window = lw::openWindow("Leis::Sandbox", 1280, 720);
    if (!window)
    {
        fprintf(stderr, "lw::openWindow failed\n");
        return -1;
    }

    leis::DeviceInit init = leis::createDevice({ .window = window, .swapchainFormat = leis::Format::BGRA8_SRGB });
    if (init.error != leis::Error::NONE)
    {
        fprintf(stderr, "leis::createDevice failed\n");
        lw::closeWindow(window);
        return -1;
    }

    leis::ClearColor clear = { 0.1f, 0.4f, 0.4f, 1.0f };

    leis::Device* device = init.device;
    leis::Events events;
    while (lw::pumpWindow(window, events))
    {
        leis::SwapchainFrame frame = leis::acquire(device);
        if (!frame.view)
            continue;

        leis::CommandBuffer* cmd = leis::beginCommands(device);
        leis::beginRendering(cmd, { .colors = { { .view = frame.view, .load = leis::LoadOp::CLEAR, .clear = clear } } });
        leis::endRendering(cmd);
        leis::submitAndPresent(device, { cmd }, {});
    }
    leis::destroyDevice(init.device);
    lw::closeWindow(window);
    return 0;
}
