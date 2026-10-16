#include <cstdlib>

#include <leis/leis2d.h>
#include <leis/platform/window.h>

constexpr u32 FRAMES_IN_FLIGHT = 2;
constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

struct app
{
    leis::window *Window;
    leis::device *Device;
    leis2d::renderer *Renderer;
    leis2d::camera Camera = {.Position = float2((f32)WINDOW_WIDTH / 2, (f32)WINDOW_HEIGHT / 2), .Zoom = 1.0f};
    leis::input Input;
};

bool static InitApp(app *App);
void DestroyApp(app *App);

int main()
{
    app App = {};
    bool AppOkay = InitApp(&App);
    while(AppOkay && !leis::WindowShouldClose(App.Window))
    {
        leis::PumpEvents(App.Window, &App.Input);
        if(!leis2d::BeginFrame(App.Renderer, App.Camera))
        {
            leis::WaitEvents(App.Window, &App.Input);
            continue;
        }
        leis2d::EndFrame(App.Renderer);
    }

    return EXIT_SUCCESS;
}

bool static InitApp(app *App)
{
    const leis::window_desc WindowDesc = {
        .Width = WINDOW_WIDTH,
        .Height = WINDOW_HEIGHT,
        .Title = "Factory",
    };
    if(App->Window = leis::OpenWindow(&WindowDesc); !App->Window) return false;

    const leis::device_desc DeviceDesc = {
        .Window = leis::GetNativeWindow(App->Window),
    };
    if(App->Device = leis::InitDevice(&DeviceDesc); !App->Device) return false;

    const leis2d::renderer_desc RendererDesc = {
        .Device = App->Device,
        .ColorFormat = leis::GetSwapchainFormat(App->Device),
        .FramesInFlight = FRAMES_IN_FLIGHT,
    };
    if(App->Renderer = leis2d::CreateRenderer(&RendererDesc); !App->Renderer) return false;

    return true;
}

void DestroyApp(app *App)
{
    if(!App) return;
    leis2d::DestroyRenderer(App->Renderer);
    leis::DestroyDevice(App->Device);
    leis::CloseWindow(App->Window);
}
