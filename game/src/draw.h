#pragma once

#include <leis/leis2d.h>

#include "assets.h"
#include "belt.h"
#include "build.h"
#include "factory.h"
#include "world.h"

void DrawWorld(leis2d::renderer *Renderer, const world &World, const sprite_asset &Ground);
void DrawPlacedBelts(leis2d::renderer *Renderer, const world &World, float4 BeltColor);
void DrawBeltLines(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines);
void DrawBeltItems(leis2d::renderer *Renderer, const std::vector<belt_line> &Lines, const std::vector<float4> &ItemColors);

void DrawBuildings(leis2d::renderer *Renderer, const world &World, const assets &Assets);

void DrawBuildGhost(leis2d::renderer *Renderer, const world &World, const assets &Assets, const build_state &State, int2 Hover);
