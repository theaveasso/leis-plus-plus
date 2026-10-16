#pragma once

#include <vector>

#include "belt.h"
#include "world.h"

constexpr f64 SIM_TICK = 1.0 / 60.0;

struct factory
{
    std::vector<belt_line> Lines;
    f64 Accumulator = 0.0;
    u64 Tick = 0;
    s32 BeltSpeed = 0;
    u16 SourceItems[LANE_SIDE_COUNT] = {};
};

void RebuildBeltLines(const world &World, std::vector<belt_line> *Lines);
void UpdateFactory(factory *Factory, f32 Dt);
