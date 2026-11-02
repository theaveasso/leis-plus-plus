#include <cstdlib>
#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

int main() {
    const leis::window_desc WindowDesc = {.Width = WINDOW_WIDTH, .Height = WINDOW_HEIGHT, .Title = "Leis Triangle"};
    leis::window* Window = leis::OpenWindow(&WindowDesc);
    if (!Window) {
        return EXIT_FAILURE;
    }

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Triangle"};
    leis::device* Device = leis::InitDevice(&DeviceDesc);
    if (!Device) {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    const leis::graphics_pso_desc PipelineDesc = {
        .VertexSpv = leis::ReadSpv("triangle.vert.spv"),
        .FragmentSpv = leis::ReadSpv("triangle.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(Device)},
    };
    leis::pso* Pipeline = leis::CreateGraphicsPSO(Device, &PipelineDesc);
    if (!Pipeline) {
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::timeline_point Completion = {.Semaphore = leis::CreateTimelineSemaphore(Device)};
    leis::command_pool* Pools[2] = {leis::CreateCommandPool(Device), leis::CreateCommandPool(Device)};

    while (!leis::WindowShouldClose(Window)) {
        leis::PumpEvents(Window);

        if (Completion.Value >= 2) {
            leis::WaitTimeline({Completion.Semaphore, Completion.Value - 1});
        }
        leis::command_pool* Pool = Pools[Completion.Value % 2];
        leis::ResetCommandPool(Pool);

        leis::command_buffer* Cmd = leis::BeginCommands(Pool);
        if (!leis::Acquire(Cmd)) {
            continue;
        }

        const leis::rendering_desc RenderingDesc = {.Colors = {{.Clear = {0.1f, 0.1f, 0.12f, 1.0f}}}};
        leis::BeginRendering(Cmd, &RenderingDesc);
        leis::BindPSO(Cmd, Pipeline);
        leis::SetCullMode(Cmd, leis::cull_mode::CULL_MODE_NONE);
        leis::Draw(Cmd, nullptr, 3);
        leis::EndRendering(Cmd);
        leis::EndCommands(Cmd);

        Completion.Value++;
        const leis::submit_desc SubmitDesc = {.Commands = Cmd, .Completion = Completion};
        leis::SubmitAndPresent(&SubmitDesc);
    }

    leis::WaitIdle(Device);
    leis::DestroyCommandPool(Pools[0]);
    leis::DestroyCommandPool(Pools[1]);
    leis::DestroyTimelineSemaphore(Completion.Semaphore);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
