#include "factory.h"

#include <unordered_set>

constexpr u64 SOURCE_INTERVAL = 30;

static bool FeedsInto(world &World, int2 From, int2 To)
{
    const tile *T = FindTile(World, From);
    return T && T->BeltDir != dir::NONE && From + GetDirectionStep(T->BeltDir) == To;
}

static dir GetBeltDir(world &World, int2 Tile)
{
    const tile *T = FindTile(World, Tile);
    return T ? T->BeltDir : dir::NONE;
}

static bool FindUpstream(world &World, int2 Tile, int2 *Upstream)
{
    const dir Out = GetBeltDir(World, Tile);
    if(Out == dir::NONE) return false;
    const int2 Back = Tile - GetDirectionStep(Out);
    if(FeedsInto(World, Back, Tile))
    {
        *Upstream = Back;
        return true;
    }

    const int2 Side = GetDirectionStep(RotateDirection(Out));
    const bool FromA = FeedsInto(World, Tile + Side, Tile);
    const bool FromB = FeedsInto(World, Tile - Side, Tile);
    if(FromA == FromB) return false;
    *Upstream = FromA ? Tile + Side : Tile - Side;
    return true;
}

static bool FindDownstream(world &World, int2 Tile, int2 *Downstream)
{
    const int2 Next = Tile + GetDirectionStep(GetBeltDir(World, Tile));
    int2 Upstream;
    if(!FindUpstream(World, Next, &Upstream) || Upstream != Tile) return false;
    *Downstream = Next;
    return true;
}

static belt_piece MakePiece(world &World, int2 Tile)
{
    const dir Out = GetBeltDir(World, Tile);
    int2 Upstream;
    const dir In = FindUpstream(World, Tile, &Upstream) ? GetBeltDir(World, Upstream) : Out;
    return {.Tile = Tile, .In = In, .Out = Out};
}

static void AddLine(world &World, int2 Start, std::unordered_set<u64> *Visited, std::vector<belt_line> *Lines)
{
    std::vector<belt_piece> Pieces;
    int2 Tile = Start;
    while(Visited->insert(ChunkKey(Tile)).second)
    {
        Pieces.push_back(MakePiece(World, Tile));
        if(!FindDownstream(World, Tile, &Tile)) break;
    }
    belt_line Line;
    InitBeltLine(std::move(Pieces), &Line);
    Lines->push_back(std::move(Line));
}

void RebuildBeltLines(world &World, std::vector<belt_line> *Lines)
{
    Lines->clear();
    std::vector<int2> Belts;
    for(const auto &[Key, Chunk] : World.Chunks)
    {
        for(s32 I = 0; I < CHUNK_SIZE * CHUNK_SIZE; ++I)
        {
            if(Chunk.Tiles[I].BeltDir != dir::NONE) Belts.push_back(GetChunkTile(Chunk.Position, GetIndexLocal(I)));
        }
    }

    std::unordered_set<u64> Visited;
    for(int2 Tile : Belts)
    {
        int2 Upstream;
        if(!FindUpstream(World, Tile, &Upstream)) AddLine(World, Tile, &Visited, Lines);
    }
    for(int2 Tile : Belts)
    {
        if(!Visited.count(ChunkKey(Tile))) AddLine(World, Tile, &Visited, Lines);
    }
}

static void TickFactory(factory *Factory)
{
    for(belt_line &Line : Factory->Lines)
    {
        for(lane &Lane : Line.Lanes)
        {
            if(IsLaneFrontReady(Lane)) PopLaneFront(Lane);
        }
        UpdateBeltLine(Line, BELT_SPEED);
        if(Factory->Tick % SOURCE_INTERVAL == 0)
        {
            InsertLaneItem(Line.Lanes[LANE_SIDE_LEFT], ITEM_A);
            InsertLaneItem(Line.Lanes[LANE_SIDE_RIGHT], ITEM_B);
        }
    }
    ++Factory->Tick;
}

void UpdateFactory(factory *Factory, f32 Dt)
{
    Factory->Accumulator += Dt;
    while(Factory->Accumulator >= SIM_TICK)
    {
        TickFactory(Factory);
        Factory->Accumulator -= SIM_TICK;
    }
}
