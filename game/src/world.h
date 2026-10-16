#pragma once

#include <unordered_map>
#include <utility>
#include <vector>

#include "shared.h"

constexpr s32 CHUNK_SHIFT = 5;
constexpr s32 CHUNK_SIZE = 1 << CHUNK_SHIFT;
constexpr s32 CHUNK_MASK = CHUNK_SIZE - 1;

constexpr u8 TILE_OWNED = 1 << 0;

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

struct building
{
    u16 Proto;
    int2 Origin;
    int2 Size;
    dir Direction;
    bool Alive;
};

struct world
{
    std::unordered_map<u64, chunk> Chunks;
    std::vector<building> Buildings;
};

static_assert(sizeof(tile) == 8);

inline int2 GetTileChunk(int2 Tile) { return {Tile.x >> CHUNK_SHIFT, Tile.y >> CHUNK_SHIFT}; }

inline int2 GetTileLocal(int2 Tile) { return {Tile.x & CHUNK_MASK, Tile.y & CHUNK_MASK}; }

inline s32 GetLocalIndex(int2 Local) { return Local.y * CHUNK_SIZE + Local.x; }

inline int2 GetIndexLocal(s32 Index) { return {Index & CHUNK_MASK, Index >> CHUNK_SHIFT}; }

inline int2 GetChunkTile(int2 Chunk, int2 Local) { return {(Chunk.x << CHUNK_SHIFT) + Local.x, (Chunk.y << CHUNK_SHIFT) + Local.y}; }

inline u64 MakeKey(int2 Value) { return (u64)(u32)Value.x << 32 | (u32)Value.y; }

inline const tile *FindTile(const world &World, int2 Tile)
{
    const auto It = World.Chunks.find(MakeKey(GetTileChunk(Tile)));
    if(It == World.Chunks.end()) return nullptr;
    return &It->second.Tiles[GetLocalIndex(GetTileLocal(Tile))];
}

inline tile *FindTile(world &World, int2 Tile) { return const_cast<tile *>(FindTile(std::as_const(World), Tile)); }

inline tile &GetOrCreateTile(world &World, int2 Tile)
{
    int2 C = GetTileChunk(Tile);
    chunk &Chunk = World.Chunks[MakeKey(C)];
    Chunk.Position = C;
    return Chunk.Tiles[GetLocalIndex(GetTileLocal(Tile))];
}

inline float2 GetTileCenter(int2 Tile) { return {float2(Tile) * TILE_SIZE + TILE_DIM * 0.5f}; }

inline float2 ScreenToWorld(float2 CameraPosition, f32 Zoom, float2 ScreenSize, float2 Screen) { return (Screen - ScreenSize * 0.5f) / Zoom + CameraPosition; }

inline int2 WorldToTile(float2 World) { return int2(glm::floor(World / TILE_SIZE)); }
