#include "draw.h"

constexpr float4 BELT_COLOR = float4(0.25f, 0.27f, 0.3f, 1.0f);
constexpr float4 BELT_ARROW_COLOR = float4(0.8f, 0.8f, 0.85f, 1.0f);
constexpr float4 GHOST_COLOR = float4(1.0f, 1.0f, 1.0f, 0.35f);
constexpr float4 ITEM_COLORS[ITEM_COUNT] = {
    float4(1.0f, 0.0f, 1.0f, 1.0f),
    float4(0.95f, 0.75f, 0.2f, 1.0f),
    float4(0.3f, 0.6f, 0.95f, 1.0f),
};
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
            const float4 Shade = ((Tile.x + Tile.y) & 1) ? float4(0.85f, 0.85f, 0.85f, 1.0f) : float4(1.0f, 1.0f, 1.0f, 1.0f);
            leis2d::DrawSprite(Renderer, GetTileCenter(Tile), TILE_DIM, Ground.Source, Ground.Texture, Shade);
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

void DrawPlacedBelts(leis2d::renderer *Renderer, const world &World)
{
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const tile &T = Chunk.Tiles[I];
            if(T.BeltDir == dir::NONE) continue;

            const int2 Tile = GetChunkTile(Chunk.Position, GetIndexLocal(I));
            DrawBeltTile(Renderer, Tile, T.BeltDir, BELT_COLOR);
        }
    }
}

void DrawBeltLines(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines)
{
    constexpr size_t ColorCount = sizeof(LINE_COLORS) / sizeof(LINE_COLORS[0]);
    for(size_t I = 0; I < Lines.size(); ++I)
    {
        const belt_line &Line = Lines[I];
        for(s32 T = 0; T < Line.Tiles; ++T)
        {
            leis2d::DrawRect(Renderer, GetTileCenter(Line.Start + Line.Direction * T), TILE_DIM * 0.9f, LINE_COLORS[I % ColorCount]);
        }
    }
}

static float2 GetBeltPoint(const belt_line &Line, s32 Side, s32 U)
{
    const float2 Dir = float2(Line.Direction);
    const float2 Left = float2(Dir.y, -Dir.x);
    const float2 Entry = GetTileCenter(Line.Start) - Dir * (TILE_SIZE * 0.5f);
    const f32 Along = (f32)(Line.Lanes[Side].Length - U) / LANE_STRAIGHT * TILE_SIZE;
    const f32 Offset = (Side == LANE_SIDE_LEFT ? 1.0f : -1.0f) * TILE_SIZE * 0.25f;
    return Entry + Dir * Along + Left * Offset;
}

void DrawBeltItems(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines)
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
                leis2d::DrawRect(Renderer, GetBeltPoint(Line, Side, U + ITEM_SPACING / 2), ITEM_DIM, ITEM_COLORS[Lane.Items[I]]);
            }
        }
    }
}

void DrawBuildGhost(leis2d::renderer *Renderer, const build_state &State, int2 Hover)
{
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
