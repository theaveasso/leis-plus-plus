#include <cstdlib>

#include <leis/leis2d.h>
#include <leis/math.h>
#include <leis/platform/window.h>

#include "assets.h"
#include "belt.h"
#include "build.h"
#include "draw.h"
#include "world.h"

constexpr u32 FRAMES_IN_FLIGHT = 2;
constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

constexpr f64 SIM_TICK = 1.0 / 60.0;

constexpr f32 CAMERA_PAN_SPEED = 600.0f;
constexpr f32 CAMERA_ZOOM_STEP = 1.1f;
constexpr f32 CAMERA_ZOOM_MIN = 0.25f;
constexpr f32 CAMERA_ZOOM_MAX = 4.0f;

constexpr s32 BELTH_SPEED = 8;

constexpr s32 START_ISLAND_HALF = 32;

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

    build_state BuildState;

    assets Assets;
    const sprite_asset *Ground = nullptr;
};

bool static InitApp(app *App);
void DestroyApp(app *App);

void UpdateCamera(leis2d::camera &Camera, camera_controller &CameraController, const leis::input &Input, float2 ScreenSize, f32 Dt);

void MakeStartIsland(world &World)
{
    for(s32 Y = -START_ISLAND_HALF; Y < START_ISLAND_HALF; ++Y)
    {
        for(s32 X = -START_ISLAND_HALF; X < START_ISLAND_HALF; ++X)
        {
            tile &Tile = GetOrCreateTile(World, {X, Y});
            Tile.Flags |= TILE_OWNED;
        }
    }
}

void Tick(belt_line &Belt, u32 *Delivered)
{
    for(lane &Lane : Belt.Lanes)
    {
        if(IsLaneFrontReady(Lane)) ++Delivered[PopLaneFront(Lane)];
    }
    UpdateBeltLine(Belt, BELTH_SPEED);
    InsertLaneItem(Belt.Lanes[LANE_SIDE_LEFT], item_type::ITEM_TYPE_A);
    InsertLaneItem(Belt.Lanes[LANE_SIDE_RIGHT], item_type::ITEM_TYPE_B);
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

    belt_line Belt;
    InitBeltLine({-5, 0}, {1, 0}, 10, &Belt);
    u32 Delivered[item_type::ITEM_TYPE_COUNT] = {};

    f64 LastTime = leis::GetTime();
    f64 Accumulator = 0.0;
    while(!leis::WindowShouldClose(App.Window))
    {
        f64 Now = leis::GetTime();
        f32 Dt = (f32)(Now - LastTime);
        LastTime = Now;

        if(Dt > 0.1) Dt = 0.1;
        Accumulator += Dt;
        while(Accumulator >= SIM_TICK)
        {
            Tick(Belt, &Delivered[0]);
            Accumulator -= SIM_TICK;
        }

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
        UpdateBuild(World, App.Input, Hover, &App.BuildState);
        DrawWorld(App.Renderer, World, *App.Ground);
        DrawPlacedBelts(App.Renderer, World);
        DrawBuildGhost(App.Renderer, App.BuildState, Hover);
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

    if(!LoadAssets(App->Renderer, ASSET_DIR, "data.lua", &App->Assets)) return false;
    if(App->Ground = FindSprite(App->Assets, "ground"); !App->Ground) return false;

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
        Camera.Zoom = Clamp(CAMERA_ZOOM_MIN, CAMERA_ZOOM_MAX, Camera.Zoom);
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
