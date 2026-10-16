#include "building.h"

int2 GetBuildingSize(const building_proto &Proto, dir Direction)
{
    const bool Turned = Direction == dir::UP || Direction == dir::DOWN;
    return Turned ? int2(Proto.Size.y, Proto.Size.x) : Proto.Size;
}

bool CanPlaceBuilding(const world &World, const building_proto &Proto, int2 Origin, int2 Size)
{
    const bool ReplacesBelts = Proto.Kind == building_kind::SPLITTER;
    for(s32 Y = 0; Y < Size.y; ++Y)
    {
        for(s32 X = 0; X < Size.x; ++X)
        {
            const tile *T = FindTile(World, Origin + int2(X, Y));
            if(!T || !(T->Flags & TILE_OWNED) || T->Building != 0) return false;
            if(T->BeltDir != dir::NONE && !ReplacesBelts) return false;
        }
    }
    return true;
}

static void SetFootprint(world &World, const building &Building, u32 Value)
{
    for(s32 Y = 0; Y < Building.Size.y; ++Y)
    {
        for(s32 X = 0; X < Building.Size.x; ++X)
        {
            tile *T = FindTile(World, Building.Origin + int2(X, Y));
            T->Building = Value;
            T->BeltDir = dir::NONE;
        }
    }
}

void PlaceBuilding(world &World, u16 Proto, int2 Origin, int2 Size, dir Direction)
{
    const building Building = {.Proto = Proto, .Origin = Origin, .Size = Size, .Direction = Direction, .Alive = true};

    size_t Slot = 0;
    while(Slot < World.Buildings.size() && World.Buildings[Slot].Alive) ++Slot;
    if(Slot == World.Buildings.size()) World.Buildings.push_back(Building);
    else World.Buildings[Slot] = Building;

    SetFootprint(World, Building, (u32)Slot + 1);
}

bool RemoveBuildingAt(world &World, int2 Tile)
{
    const tile *T = FindTile(World, Tile);
    if(!T || T->Building == 0) return false;

    building &Building = World.Buildings[T->Building - 1];
    SetFootprint(World, Building, 0);
    Building.Alive = false;
    return true;
}
