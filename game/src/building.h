#pragma once

#include "assets.h"
#include "world.h"

int2 GetBuildingSize(const building_proto &Proto, dir Direction);
bool CanPlaceBuilding(const world &World, const building_proto &Proto, int2 Origin, int2 Size);
void PlaceBuilding(world &World, u16 Proto, int2 Origin, int2 Size, dir Direction);
bool RemoveBuildingAt(world &World, int2 Tile);
