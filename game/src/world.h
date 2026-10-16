#pragma once

#include <leis/leis.h>
#include <unordered_map>

#include "shared.h"

constexpr s32 CHUNK_SHIFT = 5;
constexpr s32 CHUNK_SIZE = 1 << CHUNK_SHIFT;
constexpr s32 CHUNK_MASK = CHUNK_SIZE - 1;

constexpr u8 TILE_OWNED = 1 << 0;

enum class dir : u8
{
    NONE,
    RIGHT,
    DOWN,
    LEFT,
    UP,
};

struct tile
{
    u32 Building;
    u8 Terrain;
    u8 Flags;
    dir BeltDir;
    u8 Pad;
};

struct chunk
{
    int2 Position;
    tile Tiles[CHUNK_SIZE * CHUNK_SIZE] = {};
};

struct world
{
    std::unordered_map<u64, chunk> Chunks;
};

static_assert(sizeof(tile) == 8);

inline int2 ChunkOf(int2 Tile) { return {Tile.x >> CHUNK_SHIFT, Tile.y >> CHUNK_SHIFT}; }

inline int2 LocalOf(int2 Tile) { return {Tile.x & CHUNK_MASK, Tile.y & CHUNK_MASK}; }

inline s32 LocalToIndex(int2 Local) { return Local.y * CHUNK_SIZE + Local.x; }

inline int2 GetIndexLocal(s32 Index) { return {Index & CHUNK_MASK, Index >> CHUNK_SHIFT}; }

inline int2 GetChunkTile(int2 Chunk, int2 Local) { return {(Chunk.x << CHUNK_SHIFT) + Local.x, (Chunk.y << CHUNK_SHIFT) + Local.y}; }

inline u64 ChunkKey(int2 Chunk) { return (u64)(u32)Chunk.x << 32 | (u32)Chunk.y; }

inline tile *FindTile(world &World, int2 Tile)
{
    const auto It = World.Chunks.find(ChunkKey(ChunkOf(Tile)));
    if(It == World.Chunks.end()) return nullptr;
    return &It->second.Tiles[LocalToIndex(LocalOf(Tile))];
}

inline tile &GetOrCreateTile(world &World, int2 Tile)
{
    int2 C = ChunkOf(Tile);
    chunk &Chunk = World.Chunks[ChunkKey(C)];
    Chunk.Position = C;
    return Chunk.Tiles[LocalToIndex(LocalOf(Tile))];
}

inline float2 GetTileCenter(int2 Tile) { return {float2(Tile) * TILE_SIZE + TILE_DIM * 0.5f}; }

inline float2 ScreenToWorld(float2 CameraPosition, f32 Zoom, float2 ScreenSize, float2 Screen) { return (Screen - ScreenSize * 0.5f) / Zoom + CameraPosition; }

inline int2 WorldToTile(float2 World) { return int2(glm::floor(World / TILE_SIZE)); }

inline int2 GetDirectionStep(dir Direction)
{
    switch(Direction)
    {
        case dir::RIGHT: return {1, 0};
        case dir::DOWN: return {0, 1};
        case dir::LEFT: return {-1, 0};
        case dir::UP: return {0, -1};
        default: return {0, 0};
    }
}

inline dir GetStepDirection(int2 Step)
{
    if(Step.x > 0) return dir::RIGHT;
    if(Step.x < 0) return dir::LEFT;
    if(Step.y > 0) return dir::DOWN;
    if(Step.y < 0) return dir::UP;
    return dir::NONE;
}

inline dir RotateDirection(dir Direction) { return (dir)((u8)Direction % 4 + 1); }
