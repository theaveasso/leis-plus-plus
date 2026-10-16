#pragma once

#include <glm/glm.hpp>
#include <unordered_map>

#include <leis/leis.h>

using int2 = glm::ivec2;

constexpr s32 CHUNK_SHIFT = 5;
constexpr s32 CHUNK_SIZE = 1 << CHUNK_SHIFT;
constexpr s32 CHUNK_MASK = CHUNK_SIZE - 1;

constexpr u8 TILE_OWNED = 1 << 0;

struct tile
{
    u32 Building;
    u8 Terrain;
    u8 Flags;
    u16 Pad;
};

struct chunk
{
    tile Tiles[CHUNK_SIZE * CHUNK_SIZE] = {};
};

struct world
{
    std::unordered_map<u64, chunk> Chunks;
};

static_assert(sizeof(tile) == 8);

/*
 * Which chunk holds this tile.         {70, 5} -> {2, 0}
 * */
inline int2 ChunkOf(int2 Tile) { return {Tile.x >> CHUNK_SHIFT, Tile.y >> CHUNK_SHIFT}; }

/*
 * Where inside its chunk.              {70, 5} -> {6, 5}
 * */
inline int2 LocalOf(int2 Tile) { return {Tile.x & CHUNK_MASK, Tile.y & CHUNK_MASK}; }

/*
 * Local -> slot in chunk's tile array. {6, 5}  -> 166
 * */
inline s32 LocalToIndex(int2 Local) { return Local.y * CHUNK_SIZE + Local.x; }

/*
 * Rebuild world tile (used when drawing a chunk). {2,0} + {6,5} -> {70, 5}
 * */
inline int2 TileFrom(int2 Chunk, int2 Local) { return {(Chunk.x << CHUNK_SHIFT) + Local.x, (Chunk.y << CHUNK_SHIFT) + Local.y}; }

/*
 * Pack chunk {x, y} into one u64 map key.
 * */
inline u64 ChunkKey(int2 Chunk) { return (u64)(u32)Chunk.x << 32 | (u32)Chunk.y; }

/*
 * Tile at this world position, or nullptr if its chunk doesn't exist.
 * */
inline tile *FindTile(world &World, int2 Tile)
{
    const auto It = World.Chunks.find(ChunkKey(ChunkOf(Tile)));
    if(It == World.Chunks.end()) return nullptr;
    return &It->second.Tiles[LocalToIndex(LocalOf(Tile))];
}

/*
 * Tile at this world position, create if its chunks doesn't exist
 * */
inline tile &GetOrCreateTile(world &World, int2 Tile)
{
    chunk &Chunk = World.Chunks[ChunkKey(ChunkOf(Tile))];
    return Chunk.Tiles[LocalToIndex(LocalOf(Tile))];
}
