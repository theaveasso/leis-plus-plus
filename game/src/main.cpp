#include <cstdlib>

#include <leis/leis2d.h>
#include <leis/platform/window.h>

#include "world.h"

constexpr u32 FRAMES_IN_FLIGHT = 2;
constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

constexpr f32 CAMERA_PAN_SPEED = 600.0f;
constexpr f32 CAMERA_ZOOM_STEP = 1.1f;
constexpr f32 CAMERA_ZOOM_MIN = 0.25f;
constexpr f32 CAMERA_ZOOM_MAX = 4.0f;

constexpr f32 GRID_CELL = 128.0f;
constexpr leis2d::rect GRID_SRC_LINES_2X2 = {{0.0f, 0.0f}, {GRID_CELL, GRID_CELL}}; // 2x2 sub-lines
constexpr leis2d::rect GRID_SRC_LINES_4X4 = {{256.0f, 0.0f}, {GRID_CELL, GRID_CELL}}; // 4x4 sub-lines
constexpr leis2d::rect GRID_SRC_CHECKER_2X2 = {{0.0f, 256.0f}, {GRID_CELL, GRID_CELL}}; // 2x2 checker
constexpr leis2d::rect GRID_SRC_CHECKER_4X4 = {{256.0f, 256.0f}, {GRID_CELL, GRID_CELL}}; // 4x4 checker

struct camera_controller
{
    bool Active = false;
    float2 Grab = float2(0);
};

struct app
{
    leis::window *Window;
    leis::device *Device;
    leis2d::renderer *Renderer;
    leis2d::camera Camera = {.Position = {0.0f, 0.0f}, .Zoom = 2.0f};
    camera_controller CameraController = {};
    leis::input Input;

    leis2d::texture_handle GridTex = {leis2d::INVALID_INDEX};
};

bool static InitApp(app *App);
void DestroyApp(app *App);

void UpdateCamera(leis2d::camera &Camera, camera_controller &CameraController, const leis::input &Input, float2 ScreenSize, f32 Dt);

void MakeStartIsland(world &World)
{
    for(s32 Y = -6; Y < 6; ++Y)
    {
        for(s32 X = -6; X < 6; ++X)
        {
            tile &Tile = GetOrCreateTile(World, {X, Y});
            Tile.Flags |= TILE_OWNED;
        }
    }
}

void DrawWorld(leis2d::renderer *Renderer, const world &World, leis2d::texture_handle GridTex)
{
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const tile &T = Chunk.Tiles[I];
            if(!(T.Flags & TILE_OWNED)) continue;

            int2 Tile = TileFrom(Chunk.Position, IndexToLocal(I));
            float4 Shade = ((Tile.x + Tile.y) & 1) ? float4(0.85f, 0.85f, 0.85f, 1.0f) : float4(1.0f, 1.0f, 1.0f, 1.0f);
            leis2d::DrawSprite(Renderer, TileCenter(Tile), TILE_DIM, GRID_SRC_LINES_2X2, GridTex, Shade);
        }
    }
}

int main()
{
    app App = {};
    if(!InitApp(&App))
    {
        DestroyApp(&App);
        return EXIT_FAILURE;
    };

    world World = {};
    MakeStartIsland(World);

    f64 LastTime = leis::GetTime();
    while(!leis::WindowShouldClose(App.Window))
    {
        f64 Now = leis::GetTime();
        f32 Dt = (f32)(Now - LastTime);
        LastTime = Now;

        if(Dt > 0.1) Dt = 0.1;

        leis::PumpEvents(App.Window, &App.Input);

        int Width, Height;
        leis::GetSwapchainExtent(App.Device, &Width, &Height);

        UpdateCamera(App.Camera, App.CameraController, App.Input, float2(Width, Height), Dt);

        float2 Mouse = {App.Input.MouseX, App.Input.MouseY};
        float2 MouseWorld = ScreenToWorld(App.Camera.Position, App.Camera.Zoom, float2(Width, Height), Mouse);
        int2 Hover = WorldToTile(MouseWorld);

        if(!leis2d::BeginFrame(App.Renderer, App.Camera))
        {
            leis::WaitEvents(App.Window, &App.Input);
            continue;
        }
        DrawWorld(App.Renderer, World, App.GridTex);
        leis2d::DrawRect(App.Renderer, TileCenter(Hover), TILE_DIM, {1.0f, 0.0f, 0.0f, 1.0f});
        leis2d::EndFrame(App.Renderer);
    }

    DestroyApp(&App);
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

    App->GridTex = leis2d::LoadTexture(App->Renderer, ASSET_DIR "grid.png");
    assert(leis2d::IsValid(App->GridTex));

    return true;
}

void DestroyApp(app *App)
{
    if(!App) return;
    leis2d::DestroyRenderer(App->Renderer);
    leis::DestroyDevice(App->Device);
    leis::CloseWindow(App->Window);
}

void UpdateCamera(leis2d::camera &Camera, camera_controller &CameraController, const leis::input &Input, float2 ScreenSize, f32 Dt)
{
    float2 Dir = {0.0f, 0.0f};
    if(leis::IsDown(Input.Keys[leis::key::KEY_W])) Dir.y -= 1;
    if(leis::IsDown(Input.Keys[leis::key::KEY_S])) Dir.y += 1;
    if(leis::IsDown(Input.Keys[leis::key::KEY_A])) Dir.x -= 1;
    if(leis::IsDown(Input.Keys[leis::key::KEY_D])) Dir.x += 1;
    if(glm::dot(Dir, Dir) > 1e-6f) Dir = glm::normalize(Dir);

    Camera.Position += Dir * CAMERA_PAN_SPEED * Dt / Camera.Zoom;

    if(Input.WheelY != 0.0f)
    {
        float2 Mouse = {Input.MouseX, Input.MouseY};
        float2 Before = ScreenToWorld(Camera.Position, Camera.Zoom, ScreenSize, Mouse);
        Camera.Zoom *= pow(CAMERA_ZOOM_STEP, Input.WheelY);
        if(Camera.Zoom > CAMERA_ZOOM_MAX) Camera.Zoom = CAMERA_ZOOM_MAX;
        if(Camera.Zoom < CAMERA_ZOOM_MIN) Camera.Zoom = CAMERA_ZOOM_MIN;
        float2 After = ScreenToWorld(Camera.Position, Camera.Zoom, ScreenSize, Mouse);
        Camera.Position += Before - After;
    }

    leis::button Middle = Input.Mouse[leis::mouse_button::MOUSE_BUTTON_MIDDLE];
    float2 Mouse = float2(Input.MouseX, Input.MouseY);
    if(leis::WasPressed(Middle))
    {
        CameraController.Active = true;
        CameraController.Grab = ScreenToWorld(Camera.Position, Camera.Zoom, ScreenSize, Mouse);
    }
    if(!leis::IsDown(Middle))
    {
        CameraController.Active = false;
    }
    if(CameraController.Active) Camera.Position += CameraController.Grab - ScreenToWorld(Camera.Position, Camera.Zoom, ScreenSize, Mouse);
}
