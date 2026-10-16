#include "factory.h"

#include <unordered_map>
#include <unordered_set>

#include <leis/math.h>

using piece_map = std::unordered_map<u64, std::pair<s32, s32>>;

struct link_context
{
    const world &World;
    const assets &Assets;
    const std::vector<belt_line> &Lines;
    piece_map PieceAt;
    std::vector<s32> SplitterOf;
};

static dir GetBeltDir(const world &World, int2 Tile)
{
    const tile *T = FindTile(World, Tile);
    return T ? T->BeltDir : dir::NONE;
}

static dir GetFeedDir(const link_context &Context, int2 Tile)
{
    const tile *T = FindTile(Context.World, Tile);
    if(!T) return dir::NONE;
    if(T->Building == 0) return T->BeltDir;
    const building &Building = Context.World.Buildings[T->Building - 1];
    const building_proto &Proto = Context.Assets.Buildings[Building.Proto];
    return Proto.Kind == building_kind::SPLITTER ? Building.Direction : dir::NONE;
}

static bool FeedsInto(const link_context &Context, int2 From, int2 To)
{
    const dir Direction = GetFeedDir(Context, From);
    return Direction != dir::NONE && From + GetDirectionStep(Direction) == To;
}

static bool FindUpstream(const link_context &Context, int2 Tile, int2 *Upstream)
{
    const dir Out = GetBeltDir(Context.World, Tile);
    if(Out == dir::NONE) return false;
    const int2 Back = Tile - GetDirectionStep(Out);
    if(FeedsInto(Context, Back, Tile))
    {
        *Upstream = Back;
        return true;
    }

    const int2 Side = GetDirectionStep(RotateDirection(Out));
    const bool FromA = FeedsInto(Context, Tile + Side, Tile);
    const bool FromB = FeedsInto(Context, Tile - Side, Tile);
    if(FromA == FromB) return false;
    *Upstream = FromA ? Tile + Side : Tile - Side;
    return true;
}

static bool FindDownstream(const link_context &Context, int2 Tile, int2 *Downstream)
{
    const int2 Next = Tile + GetDirectionStep(GetBeltDir(Context.World, Tile));
    int2 Upstream;
    if(!FindUpstream(Context, Next, &Upstream) || Upstream != Tile) return false;
    *Downstream = Next;
    return true;
}

static belt_piece MakePiece(const link_context &Context, int2 Tile)
{
    const dir Out = GetBeltDir(Context.World, Tile);
    int2 Upstream;
    const dir In = FindUpstream(Context, Tile, &Upstream) ? GetFeedDir(Context, Upstream) : Out;
    return {.Tile = Tile, .In = In, .Out = Out};
}

static void AddLine(const link_context &Context, int2 Start, std::unordered_set<u64> *Visited, std::vector<belt_line> *Lines)
{
    std::vector<belt_piece> Pieces;
    int2 Tile = Start;
    while(Visited->insert(MakeKey(Tile)).second)
    {
        Pieces.push_back(MakePiece(Context, Tile));
        if(!FindDownstream(Context, Tile, &Tile)) break;
    }
    belt_line Line;
    InitBeltLine(std::move(Pieces), &Line);
    Lines->push_back(std::move(Line));
}

static belt_output FindOutput(const link_context &Context, int2 From, dir Out)
{
    const int2 Next = From + GetDirectionStep(Out);
    const tile *T = FindTile(Context.World, Next);
    if(T && T->Building != 0)
    {
        const building &Building = Context.World.Buildings[T->Building - 1];
        switch(Context.Assets.Buildings[Building.Proto].Kind)
        {
            case building_kind::SINK: return {.Kind = output_kind::SINK};
            case building_kind::SPLITTER:
                if(Building.Direction != Out) return {};
                return {.Kind = output_kind::SPLITTER, .Line = Context.SplitterOf[T->Building - 1]};
            default: return {};
        }
    }

    const auto It = Context.PieceAt.find(MakeKey(Next));
    if(It == Context.PieceAt.end()) return {};

    const auto [TargetLine, TargetPiece] = It->second;
    const std::vector<belt_line> &Lines = Context.Lines;
    const belt_piece &Target = Lines[TargetLine].Pieces[TargetPiece];
    if(TargetPiece == 0 && Target.In == Out) return {.Kind = output_kind::ENTRY, .Line = TargetLine};

    const int2 TargetDir = GetDirectionStep(Target.Out);
    const bool Perpendicular = TargetDir.x * GetDirectionStep(Out).x + TargetDir.y * GetDirectionStep(Out).y == 0;
    if(Target.In != Target.Out || !Perpendicular) return {};

    const int2 TargetLeft = int2(TargetDir.y, -TargetDir.x);
    const s32 Side = (From - Next == TargetLeft) ? LANE_SIDE_LEFT : LANE_SIDE_RIGHT;
    s32 After = 0;
    const std::vector<belt_piece> &Pieces = Lines[TargetLine].Pieces;
    for(size_t P = TargetPiece + 1; P < Pieces.size(); ++P) After += GetPieceLaneLength(Pieces[P], Side);

    const int2 OutStep = GetDirectionStep(Out);
    const bool LeftEntersEarly = int2(OutStep.y, -OutStep.x) == -TargetDir;
    const s32 Early = After + LANE_STRAIGHT * 3 / 4;
    const s32 Late = After + LANE_STRAIGHT / 4;

    belt_output Output = {.Kind = output_kind::SIDELOAD, .Line = TargetLine, .Side = Side};
    Output.Pos[LANE_SIDE_LEFT] = LeftEntersEarly ? Early : Late;
    Output.Pos[LANE_SIDE_RIGHT] = LeftEntersEarly ? Late : Early;
    return Output;
}

struct saved_item
{
    int2 Tile;
    s32 Side;
    s32 Along;
    s32 Length;
    u16 Item;
};

static void SaveLaneItems(const belt_line &Line, s32 Side, std::vector<saved_item> *Items)
{
    const lane &Lane = Line.Lanes[Side];
    s32 U = 0;
    for(size_t I = 0; I < Lane.Gaps.size(); ++I)
    {
        U += Lane.Gaps[I];
        s32 Along = Lane.Length - U;
        const belt_piece &Piece = Line.Pieces[FindPieceAt(Line, Side, &Along)];
        Items->push_back({Piece.Tile, Side, Along, GetPieceLaneLength(Piece, Side), Lane.Items[I]});
    }
}

static void SaveItems(const std::vector<belt_line> &Lines, std::vector<saved_item> *Items)
{
    for(const belt_line &Line : Lines)
    {
        for(s32 Side = 0; Side < LANE_SIDE_COUNT; ++Side) SaveLaneItems(Line, Side, Items);
    }
}

static void RestoreItems(std::vector<belt_line> &Lines, const piece_map &PieceAt, const std::vector<saved_item> &Items)
{
    for(const saved_item &Saved : Items)
    {
        const auto It = PieceAt.find(MakeKey(Saved.Tile));
        if(It == PieceAt.end()) continue;

        const auto [L, P] = It->second;
        belt_line &Line = Lines[L];
        const s32 Length = GetPieceLaneLength(Line.Pieces[P], Saved.Side);
        s32 Pos = Line.Extend + Length - Saved.Along * Length / Saved.Length;
        for(size_t Q = P + 1; Q < Line.Pieces.size(); ++Q) Pos += GetPieceLaneLength(Line.Pieces[Q], Saved.Side);
        lane &Lane = Line.Lanes[Saved.Side];
        InsertLaneItemAt(Lane, Min(Pos, Lane.Length - ITEM_SPACING), Saved.Item);
    }
}

static void BuildLines(const link_context &Context, std::vector<belt_line> *Lines)
{
    std::vector<int2> Belts;
    for(const auto &[Key, Chunk] : Context.World.Chunks)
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
        const bool FedByBelt = FindUpstream(Context, Tile, &Upstream) && GetBeltDir(Context.World, Upstream) != dir::NONE;
        if(!FedByBelt) AddLine(Context, Tile, &Visited, Lines);
    }
    for(int2 Tile : Belts)
    {
        if(!Visited.count(MakeKey(Tile))) AddLine(Context, Tile, &Visited, Lines);
    }
}

void RebuildFactory(const world &World, const assets &Assets, factory *Factory)
{
    std::vector<belt_line> &Lines = Factory->Lines;
    std::vector<saved_item> Saved;
    SaveItems(Lines, &Saved);
    Lines.clear();
    link_context Context = {.World = World, .Assets = Assets, .Lines = Lines, .PieceAt = {}, .SplitterOf = {}};
    BuildLines(Context, &Lines);

    for(s32 L = 0; L < (s32)Lines.size(); ++L)
    {
        for(s32 P = 0; P < (s32)Lines[L].Pieces.size(); ++P) Context.PieceAt[MakeKey(Lines[L].Pieces[P].Tile)] = {L, P};
    }

    Factory->Splitters.clear();
    Context.SplitterOf.assign(World.Buildings.size(), -1);
    for(size_t B = 0; B < World.Buildings.size(); ++B)
    {
        const building &Building = World.Buildings[B];
        if(!Building.Alive || Assets.Buildings[Building.Proto].Kind != building_kind::SPLITTER) continue;
        Context.SplitterOf[B] = (s32)Factory->Splitters.size();
        Factory->Splitters.push_back({});
    }

    for(belt_line &Line : Lines)
    {
        const belt_piece &Last = Line.Pieces.back();
        Line.Output = FindOutput(Context, Last.Tile, Last.Out);
        if(Line.Output.Kind == output_kind::SIDELOAD)
        {
            Line.Extend = SIDELOAD_REACH;
            for(lane &Lane : Line.Lanes) Lane.Length += Line.Extend;
        }
    }
    RestoreItems(Lines, Context.PieceAt, Saved);

    Factory->Spawners.clear();
    for(size_t B = 0; B < World.Buildings.size(); ++B)
    {
        const building &Building = World.Buildings[B];
        const building_proto &Proto = Assets.Buildings[Building.Proto];
        if(!Building.Alive) continue;
        if(Proto.Kind == building_kind::SPAWNER)
        {
            const belt_output Output = FindOutput(Context, Building.Origin, Building.Direction);
            Factory->Spawners.push_back({.Item = Proto.Item, .Interval = Proto.Interval, .Output = Output});
        }
        if(Proto.Kind == building_kind::SPLITTER)
        {
            splitter &Splitter = Factory->Splitters[Context.SplitterOf[B]];
            const int2 Across = (Building.Size.x > 1) ? int2(1, 0) : int2(0, 1);
            for(s32 Slot = 0; Slot < 2; ++Slot) Splitter.Outputs[Slot] = FindOutput(Context, Building.Origin + Across * Slot, Building.Direction);
        }
    }
}

static bool Deliver(factory *Factory, const belt_output &Output, s32 Side, u16 Item)
{
    switch(Output.Kind)
    {
        case output_kind::BLOCKED: return false;
        case output_kind::SINK: return true;
        case output_kind::ENTRY: return InsertLaneItem(Factory->Lines[Output.Line].Lanes[Side], Item);
        case output_kind::SIDELOAD: return InsertLaneItemAt(Factory->Lines[Output.Line].Lanes[Output.Side], Output.Pos[Side], Item);
        case output_kind::SPLITTER:
        {
            splitter &Splitter = Factory->Splitters[Output.Line];
            for(s32 Try = 0; Try < 2; ++Try)
            {
                const s32 Slot = Splitter.Next[Side] ^ Try;
                if(Deliver(Factory, Splitter.Outputs[Slot], Side, Item))
                {
                    Splitter.Next[Side] = Slot ^ 1;
                    return true;
                }
            }
            return false;
        }
    }
    return false;
}

static void TickFactory(factory *Factory)
{
    for(belt_line &Line : Factory->Lines)
    {
        for(s32 Side = 0; Side < LANE_SIDE_COUNT; ++Side)
        {
            lane &Lane = Line.Lanes[Side];
            if(IsLaneFrontReady(Lane) && Deliver(Factory, Line.Output, Side, Lane.Items[0])) PopLaneFront(Lane);
        }
        UpdateBeltLine(Line, Factory->BeltSpeed);
    }

    for(spawner &Spawner : Factory->Spawners)
    {
        if(Factory->Tick % Spawner.Interval != 0) continue;
        if(Deliver(Factory, Spawner.Output, Spawner.NextSide, Spawner.Item)) Spawner.NextSide ^= 1;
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
