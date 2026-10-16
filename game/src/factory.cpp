#include "factory.h"

static bool HasBelt(world &World, int2 Tile, dir Direction)
{
    const tile *T = FindTile(World, Tile);
    return T && T->BeltDir == Direction;
}

void RebuildBeltLines(world &World, std::vector<belt_line> *Lines)
{
    Lines->clear();
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            const dir Direction = Chunk.Tiles[I].BeltDir;
            if(Direction == dir::NONE) continue;

            const int2 Start = GetChunkTile(Chunk.Position, GetIndexLocal(I));
            const int2 Step = GetDirectionStep(Direction);
            if(HasBelt(World, Start - Step, Direction)) continue;

            s32 Tiles = 1;
            while(HasBelt(World, Start + Step * Tiles, Direction)) ++Tiles;

            belt_line Line;
            InitBeltLine(Start, Step, Tiles, &Line);
            Lines->push_back(std::move(Line));
        }
    }
}
