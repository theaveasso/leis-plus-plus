#pragma once

#include <vector>

#include "assets.h"
#include "controls.h"
#include "world.h"

struct build_state
{
    dir Direction = dir::RIGHT;
    u16 Selected = 0;
    bool Dragging = false;
    std::vector<int2> Path;
};

bool UpdateBuild(world &World, const assets &Assets, const controls &Controls, int2 Hover, build_state *State);

dir GetPathDirection(const build_state &State, size_t I);
