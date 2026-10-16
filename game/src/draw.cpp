#include "draw.h"

#include "building.h"

#include <cmath>

#include <leis/math.h>

constexpr float4 CHECKER_LIGHT = float4(1.0f, 1.0f, 1.0f, 1.0f);
constexpr float4 CHECKER_DARK = float4(0.85f, 0.85f, 0.85f, 1.0f);
constexpr float4 BELT_ARROW_COLOR = float4(0.8f, 0.8f, 0.85f, 1.0f);
constexpr f32 QUARTER_TURN = 1.5707963f;
constexpr float4 GHOST_COLOR = float4(1.0f, 1.0f, 1.0f, 0.35f);
constexpr float4 BLOCKED_COLOR = float4(1.0f, 0.2f, 0.2f, 0.45f);
constexpr float2 ITEM_DIM = TILE_DIM * 0.22f;
constexpr float4 LINE_COLORS[] = {
    float4(0.9f, 0.3f, 0.3f, 0.4f),
    float4(0.3f, 0.8f, 0.3f, 0.4f),
    float4(0.3f, 0.5f, 0.95f, 0.4f),
    float4(0.95f, 0.8f, 0.2f, 0.4f),
    float4(0.8f, 0.4f, 0.9f, 0.4f),
    float4(0.2f, 0.85f, 0.85f, 0.4f),
};

void DrawWorld(leis2d::renderer *Renderer, const world &World, const sprite_asset &Ground)
{
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const tile &T = Chunk.Tiles[I];
            if(!(T.Flags & TILE_OWNED)) continue;

            const int2 Tile = GetChunkTile(Chunk.Position, GetIndexLocal(I));
            const float4 Tint = ((Tile.x + Tile.y) & 1) ? CHECKER_DARK : CHECKER_LIGHT;
            leis2d::DrawSprite(Renderer, GetTileCenter(Tile), TILE_DIM, Ground.Source, Ground.Texture, Tint);
        }
    }
}

static void DrawBeltTile(leis2d::renderer *Renderer, int2 Tile, dir Direction, float4 Tint)
{
    const float2 Center = GetTileCenter(Tile);
    const float2 Step = float2(GetDirectionStep(Direction));
    leis2d::DrawRect(Renderer, Center, TILE_DIM * 0.9f, Tint);
    leis2d::DrawRect(Renderer, Center + Step * (TILE_SIZE * 0.3f), TILE_DIM * 0.2f, BELT_ARROW_COLOR);
}

void DrawPlacedBelts(leis2d::renderer *Renderer, const world &World, float4 BeltColor)
{
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const tile &T = Chunk.Tiles[I];
            if(T.BeltDir == dir::NONE) continue;

            const int2 Tile = GetChunkTile(Chunk.Position, GetIndexLocal(I));
            DrawBeltTile(Renderer, Tile, T.BeltDir, BeltColor);
        }
    }
}

void DrawBeltLines(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines)
{
    constexpr size_t ColorCount = sizeof(LINE_COLORS) / sizeof(LINE_COLORS[0]);
    for(size_t I = 0; I < Lines.size(); ++I)
    {
        for(const belt_piece &Piece : Lines[I].Pieces)
        {
            leis2d::DrawRect(Renderer, GetTileCenter(Piece.Tile), TILE_DIM * 0.9f, LINE_COLORS[I % ColorCount]);
        }
    }
}

static float2 GetPiecePoint(const belt_piece &Piece, s32 Side, f32 T)
{
    const float2 In = float2(GetDirectionStep(Piece.In));
    const float2 Out = float2(GetDirectionStep(Piece.Out));
    const float2 Left = float2(In.y, -In.x);
    const f32 Offset = (Side == LANE_SIDE_LEFT) ? 0.25f : -0.25f;
    const float2 Center = GetTileCenter(Piece.Tile) / TILE_SIZE;

    if(Piece.In == Piece.Out)
    {
        const float2 Entry = Center - In * 0.5f + Left * Offset;
        return (Entry + In * T) * TILE_SIZE;
    }

    const float2 Pivot = Center - In * 0.5f + Out * 0.5f;
    const f32 Radius = 0.5f + Offset * glm::dot(Left, -Out);
    const f32 Angle = T * QUARTER_TURN;
    return (Pivot + (-Out * std::cos(Angle) + In * std::sin(Angle)) * Radius) * TILE_SIZE;
}

static float2 GetLinePoint(const belt_line &Line, s32 Side, s32 Along)
{
    const s32 Body = Line.Lanes[Side].Length - Line.Extend;
    if(Along > Body)
    {
        const belt_piece &Last = Line.Pieces.back();
        const float2 Out = float2(GetDirectionStep(Last.Out));
        return GetPiecePoint(Last, Side, 1.0f) + Out * ((f32)(Along - Body) / LANE_STRAIGHT * TILE_SIZE);
    }
    const belt_piece &Piece = Line.Pieces[FindPieceAt(Line, Side, &Along)];
    return GetPiecePoint(Piece, Side, (f32)Along / (f32)GetPieceLaneLength(Piece, Side));
}

void DrawBeltItems(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines, const std::vector<float4> &ItemColors)
{
    for(const belt_line &Line : Lines)
    {
        for(s32 Side = 0; Side < LANE_SIDE_COUNT; ++Side)
        {
            const lane &Lane = Line.Lanes[Side];
            s32 U = 0;
            for(size_t I = 0; I < Lane.Gaps.size(); ++I)
            {
                U += Lane.Gaps[I];
                const s32 Along = Max(Lane.Length - U - ITEM_SPACING / 2, 0);
                leis2d::DrawRect(Renderer, GetLinePoint(Line, Side, Along), ITEM_DIM, ItemColors[Lane.Items[I]]);
            }
        }
    }
}

static bool HasDirection(building_kind Kind) { return Kind == building_kind::SPAWNER || Kind == building_kind::SPLITTER; }

static void DrawBuildingRect(leis2d::renderer *Renderer, int2 Origin, int2 Size, dir Direction, bool ShowDirection, float4 Tint)
{
    const float2 Center = (float2(Origin) + float2(Size) * 0.5f) * TILE_SIZE;
    const float2 Step = float2(GetDirectionStep(Direction));
    leis2d::DrawRect(Renderer, Center, float2(Size) * TILE_SIZE - TILE_SIZE * 0.1f, Tint);
    if(ShowDirection) leis2d::DrawRect(Renderer, Center + Step * (float2(Size) * TILE_SIZE * 0.5f - TILE_SIZE * 0.2f), TILE_DIM * 0.2f, BELT_ARROW_COLOR);
}

void DrawBuildings(leis2d::renderer *Renderer, const world &World, const assets &Assets)
{
    for(const building &Building : World.Buildings)
    {
        if(!Building.Alive) continue;
        const building_proto &Proto = Assets.Buildings[Building.Proto];
        DrawBuildingRect(Renderer, Building.Origin, Building.Size, Building.Direction, HasDirection(Proto.Kind), Proto.Color);
    }
}

void DrawBuildGhost(leis2d::renderer *Renderer, const world &World, const assets &Assets, const build_state &State, int2 Hover)
{
    const building_proto &Proto = Assets.Buildings[State.Selected];
    if(Proto.Kind != building_kind::BELT)
    {
        const int2 Size = GetBuildingSize(Proto, State.Direction);
        const float4 Tint = CanPlaceBuilding(World, Proto, Hover, Size) ? GHOST_COLOR : BLOCKED_COLOR;
        DrawBuildingRect(Renderer, Hover, Size, State.Direction, HasDirection(Proto.Kind), Tint);
        return;
    }
    if(!State.Dragging)
    {
        DrawBeltTile(Renderer, Hover, State.Direction, GHOST_COLOR);
        return;
    }
    for(size_t I = 0; I < State.Path.size(); ++I)
    {
        DrawBeltTile(Renderer, State.Path[I], GetPathDirection(State, I), GHOST_COLOR);
    }
}
