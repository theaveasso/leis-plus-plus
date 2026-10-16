#include <cstdlib>

#include <leis/leis2d.h>
#include <leis/math.h>
#include <leis/platform/window.h>

#include "belt.h"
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
constexpr float4 BELT_COLOR = float4(0.25f, 0.27f, 0.3f, 1.0f);
constexpr float2 ITEM_DIM = float2(TILE_SIZE * 0.22f, TILE_SIZE * 0.22f);

constexpr f32 GRID_CELL = 128.0f;
constexpr leis2d::rect GRID_SRC_LINES_2X2 = {{0.0f, 0.0f}, {GRID_CELL, GRID_CELL}}; // 2x2 sub-lines
constexpr leis2d::rect GRID_SRC_LINES_4X4 = {{256.0f, 0.0f}, {GRID_CELL, GRID_CELL}}; // 4x4 sub-lines
constexpr leis2d::rect GRID_SRC_CHECKER_2X2 = {{0.0f, 256.0f}, {GRID_CELL, GRID_CELL}}; // 2x2 checker
constexpr leis2d::rect GRID_SRC_CHECKER_4X4 = {{256.0f, 256.0f}, {GRID_CELL, GRID_CELL}}; // 4x4 checker

enum item_type : u8
{
    ITEM_TYPE_NONE,
    ITEM_TYPE_A,
    ITEM_TYPE_B,
    ITEM_TYPE_C,
    ITEM_TYPE_COUNT,
};

constexpr float4 ITEM_COLORS[item_type::ITEM_TYPE_COUNT] = {
    float4(1.0f, 1.0f, 1.0f, 1.0f),
    float4(1.0f, 0.0f, 0.0f, 1.0f),
    float4(0.0f, 1.0f, 0.0f, 1.0f),
    float4(0.0f, 0.0f, 1.0f, 1.0f),
};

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
            leis2d::DrawSprite(Renderer, GetTileCenter(Tile), TILE_DIM, GRID_SRC_LINES_2X2, GridTex, Shade);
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

float2 GetBeltPoint(const belt_line &Belt, s32 Side, s32 U)
{
    const float2 Dir = float2(Belt.Direction);
    const float2 Left = float2(Dir.y, -Dir.x);
    const float2 Entry = GetTileCenter(Belt.Start) - Dir * (TILE_SIZE * 0.5f);
    const f32 Along = (f32)(Belt.Lanes[Side].Length - U) / LANE_STRAIGHT * TILE_SIZE;
    const f32 Offset = (Side == LANE_SIDE_LEFT ? 1.0f : -1.0f) * TILE_SIZE * 0.25f;
    return Entry + Dir * Along + Left * Offset;
}

void DrawBelt(leis2d::renderer *Renderer, const belt_line &Belt)
{
    for(s32 T = 0; T < Belt.Tiles; ++T)
    {
        const int2 Tile = Belt.Start + Belt.Direction * T;
        leis2d::DrawRect(Renderer, GetTileCenter(Tile), TILE_DIM * 0.9f, BELT_COLOR);
    }
    for(s32 Side = 0; Side < LANE_SIDE_COUNT; ++Side)
    {
        const lane &Lane = Belt.Lanes[Side];
        s32 U = 0;
        for(size_t I = 0; I < Lane.Gaps.size(); ++I)
        {
            U += Lane.Gaps[I];
            const float2 P = GetBeltPoint(Belt, Side, U + ITEM_SPACING / 2);
            leis2d::DrawRect(Renderer, P, ITEM_DIM, ITEM_COLORS[Lane.Items[I]]);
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
        DrawWorld(App.Renderer, World, App.GridTex);
        DrawBelt(App.Renderer, Belt);
        leis2d::DrawRect(App.Renderer, GetTileCenter(Hover), TILE_DIM, {1.0f, 0.0f, 0.0f, 1.0f});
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
