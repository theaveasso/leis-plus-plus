#pragma once

#include <vector>

#include <leis/platform/input.h>

#include "world.h"

struct build_state
{
    dir Direction = dir::RIGHT;
    bool Dragging = false;
    std::vector<int2> Path;
};

bool UpdateBuild(world &World, const leis::input &Input, int2 Hover, build_state *State);

dir GetPathDirection(const build_state &State, size_t I);
