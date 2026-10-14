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

        if(!leis2d::BeginFrame(App.Renderer))
        {
            leis::WaitEvents(App.Window);
            continue;
        }
        leis2d::DrawSprite(App.Renderer, App.Tileset, {{1 * TILE, 0 * TILE}, {TILE, TILE}}, {320.f, 240.f}, {16.f, 16.f});
        leis2d::EndFrame(App.Renderer);
    }

    DestroyApp(&App);
    return EXIT_SUCCESS;
}

static bool InitApp(app *App)
{
    if(App->Window = leis::OpenWindow(WINDOW_WIDTH, WINDOW_HEIGHT, APP_TITLE); !App->Window) return false;

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(App->Window)};
    if(App->Device = leis::InitDevice(&DeviceDesc); !App->Device) return false;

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
    if(App->Renderer) leis2d::DestroyRenderer(App->Renderer);
    if(App->Device) leis::DestroyDevice(App->Device);
    if(App->Window) leis::CloseWindow(App->Window);
}
