#pragma once

#include <leis/leis2d.h>

#include "assets.h"
#include "build.h"
#include "world.h"

void DrawWorld(leis2d::renderer *Renderer, const world &World, const sprite_asset &Ground);
void DrawPlacedBelts(leis2d::renderer *Renderer, const world &World);

void DrawBuildGhost(leis2d::renderer *Renderer, const build_state &State, int2 Hover);
