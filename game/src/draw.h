#pragma once

#include <leis/leis2d.h>

#include "build.h"
#include "world.h"

void DrawWorld(leis2d::renderer *Renderer, const world &World, leis2d::texture_handle GridTex);
void DrawPlacedBelts(leis2d::renderer *Renderer, const world &World);

void DrawBuildGhost(leis2d::renderer *Renderer, const build_state &State, int2 Hover);
