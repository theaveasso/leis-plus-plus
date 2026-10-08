#include <cstdlib>

#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

int main()
{
    leis::window *Window = leis::OpenWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Leis Triangle");
    if(!Window) return EXIT_FAILURE;

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Triangle"};
    leis::device *Device = leis::InitDevice(&DeviceDesc);
    if(!Device)
    {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    const leis::graphics_pso_desc PipelineDesc = {.VertexSpv = leis::ReadSpv("triangle.vert.spv"), .FragmentSpv = leis::ReadSpv("triangle.frag.spv")};
    leis::pso *Pipeline = leis::CreateGraphicsPSO(Device, &PipelineDesc);
    if(!Pipeline)
    {
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    while(!leis::WindowShouldClose(Window))
    {
        if(!leis::Acquire(Device)) continue;
        leis::command_buffer *Cmd = leis::BeginCommands(Device);
        leis::BeginRendering(Cmd);
        leis::BindPSO(Cmd, Pipeline);
        leis::Draw(Cmd, nullptr, 3);
        leis::EndRendering(Cmd);
        leis::SubmitAndPresent(Cmd);
        leis::PumpEvents();
    }

    leis::WaitIdle(Device);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
