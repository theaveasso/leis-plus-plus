#include <cstdlib>

#include <leis/leis.h>
#include <leis/leis2d.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char *APP_TITLE = "Leis2d Sandbox";
constexpr u32 FRAMES_IN_FLIGHT = 2;

struct app
{
    leis::window *Window = nullptr;
    leis::device *Device = nullptr;
    leis::command_pool *Pools[FRAMES_IN_FLIGHT] = {};
    leis::timeline_point Completion = {};
    leis2d::renderer *Renderer = nullptr;
    leis2d::texture_handle Tileset = {};
};

[[nodiscard]] static bool InitApp(app *App);
static void DestroyApp(app *App);

int main()
{
    app App = {};
    bool AppOkay = InitApp(&App);

    const float TILE = 16.f;
    while(AppOkay && !leis::WindowShouldClose(App.Window))
    {
        leis::PumpEvents(App.Window);

        if(App.Completion.Value >= FRAMES_IN_FLIGHT) leis::WaitTimeline({.Semaphore = App.Completion.Semaphore, .Value = App.Completion.Value - 1});
        leis::command_pool *Pool = App.Pools[App.Completion.Value % FRAMES_IN_FLIGHT];
        leis::ResetCommandPool(Pool);

        leis::command_buffer *Command = leis::BeginCommands(Pool);
        if(!leis::Acquire(Command)) continue;

        int Width = 0, Height = 0;
        leis::GetSwapchainExtent(App.Device, &Width, &Height);

        const leis::rendering_desc BatchPass = {.Colors = {{.Clear = {0.1f, 0.1f, 0.1f, 1.0f}}}};
        leis::BeginRendering(Command, &BatchPass);
        leis2d::BeginFrame(App.Renderer, App.Completion.Value % FRAMES_IN_FLIGHT, float2(Width, Height));
        leis2d::DrawSprite(App.Renderer, App.Tileset, {{1 * TILE, 0 * TILE}, {TILE, TILE}}, {320.f, 240.f}, {16.f, 16.f});
        leis2d::Flush(App.Renderer, Command);
        leis::EndRendering(Command);
        leis::EndCommands(Command);

        App.Completion.Value++;
        const leis::submit_desc SubmitDesc = {.Commands = Command, .Completion = App.Completion};
        leis::SubmitAndPresent(&SubmitDesc);
    }

    DestroyApp(&App);
    return EXIT_SUCCESS;
}

static bool InitApp(app *App)
{
    if(App->Window = leis::OpenWindow(WINDOW_WIDTH, WINDOW_HEIGHT, APP_TITLE); !App->Window) return false;

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(App->Window)};
    if(App->Device = leis::InitDevice(&DeviceDesc); !App->Device) return false;

    for(u32 I = 0; I < FRAMES_IN_FLIGHT; ++I)
    {
        if(App->Pools[I] = leis::CreateCommandPool(App->Device); !App->Pools[I]) return false;
    }

    if(App->Completion.Semaphore = leis::CreateTimelineSemaphore(App->Device); !App->Completion.Semaphore) return false;

    const leis2d::renderer_desc RendererDesc = {
        .Device = App->Device,
        .ColorFormat = leis::GetSwapchainFormat(App->Device),
        .FramesInFlight = FRAMES_IN_FLIGHT,
    };
    if(App->Renderer = leis2d::CreateRenderer(&RendererDesc); !App->Renderer) return false;

    App->Tileset = leis2d::LoadTexture(App->Renderer, ASSETS_DIR "tilesets/Dungeon_Tiles.png");
    return true;
}

static void DestroyApp(app *App)
{
    if(!App) return;
    if(App->Device) leis::WaitIdle(App->Device);
    if(App->Renderer) leis2d::DestroyRenderer(App->Renderer);
    if(App->Completion.Semaphore) leis::DestroyTimelineSemaphore(App->Completion.Semaphore);
    for(u32 I = 0; I < FRAMES_IN_FLIGHT; ++I)
    {
        if(App->Pools[I]) leis::DestroyCommandPool(App->Pools[I]);
    }
    if(App->Device) leis::DestroyDevice(App->Device);
    if(App->Window) leis::CloseWindow(App->Window);
}
