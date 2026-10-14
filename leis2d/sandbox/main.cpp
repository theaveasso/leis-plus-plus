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
    leis2d::camera Camera = {.Position = float2((f32)WINDOW_WIDTH / 2, (f32)WINDOW_HEIGHT / 2), .Zoom = 1.0f};
    leis2d::texture_handle Tileset = {};
    leis2d::transform_tree *Tree = nullptr;
    leis2d::node Base = {};
    leis2d::node Head = {};
};

[[nodiscard]] static bool InitApp(app *App);
static void DestroyApp(app *App);

int main()
{
    app App = {};
    bool AppOkay = InitApp(&App);

    const float Tile = 16.f;
    static f32 Angle = 0.0f;
    while(AppOkay && !leis::WindowShouldClose(App.Window))
    {
        leis::PumpEvents(App.Window);
        Angle += 0.01f;
        const f32 S = 0.75f + 0.25f * sinf(Angle * 3.0f);

        if(!leis2d::BeginFrame(App.Renderer, App.Camera))
        {
            leis::WaitEvents(App.Window);
            continue;
        }

        leis2d::GetLocal(App.Tree, App.Base)->Rotation += Angle;
        leis2d::GetLocal(App.Tree, App.Head)->Scale = float2(S);
        leis2d::UpdateWorld(App.Tree);
        leis2d::DrawSprite(App.Renderer,
            {
                .Transform = leis2d::GetWorld(App.Tree, App.Base),
                .Source = {{1 * Tile, 0 * Tile}, {Tile, Tile}},
                .Texture = App.Tileset,
            });
        leis2d::DrawSprite(App.Renderer,
            {
                .Transform = leis2d::GetWorld(App.Tree, App.Head),
                .Source = {{2 * Tile, 0 * Tile}, {Tile, Tile}},
                .Texture = App.Tileset,
            });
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
    App->Tree = leis2d::CreateTransformTree(64);
    App->Base = leis2d::AddNode(App->Tree, {}, {.Position = float2(320.f, 240.f)});
    App->Head = leis2d::AddNode(App->Tree, App->Base, {.Position = float2(0.f, -20.f)});
    return true;
}

static void DestroyApp(app *App)
{
    if(!App) return;
    if(App->Tree) leis2d::DestroyTransformTree(App->Tree);
    if(App->Renderer) leis2d::DestroyRenderer(App->Renderer);
    if(App->Device) leis::DestroyDevice(App->Device);
    if(App->Window) leis::CloseWindow(App->Window);
}
