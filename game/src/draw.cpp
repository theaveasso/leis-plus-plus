#include "draw.h"

constexpr float4 BELT_COLOR = float4(0.25f, 0.27f, 0.3f, 1.0f);
constexpr float4 BELT_ARROW_COLOR = float4(0.8f, 0.8f, 0.85f, 1.0f);
constexpr float4 GHOST_COLOR = float4(1.0f, 1.0f, 1.0f, 0.35f);

constexpr f32 GRID_CELL = 128.0f;
constexpr leis2d::rect GRID_SRC_LINES_2X2 = {{0.0f, 0.0f}, {GRID_CELL, GRID_CELL}};

void DrawWorld(leis2d::renderer *Renderer, const world &World, leis2d::texture_handle GridTex)
{
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const tile &T = Chunk.Tiles[I];
            if(!(T.Flags & TILE_OWNED)) continue;

            const int2 Tile = GetChunkTile(Chunk.Position, GetIndexLocal(I));
            const float4 Shade = ((Tile.x + Tile.y) & 1) ? float4(0.85f, 0.85f, 0.85f, 1.0f) : float4(1.0f, 1.0f, 1.0f, 1.0f);
            leis2d::DrawSprite(Renderer, GetTileCenter(Tile), TILE_DIM, GRID_SRC_LINES_2X2, GridTex, Shade);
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
