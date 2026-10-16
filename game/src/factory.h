#pragma once

#include <vector>

#include "assets.h"
#include "belt.h"
#include "world.h"

constexpr f64 SIM_TICK = 1.0 / 60.0;

struct spawner
{
    u16 Item;
    s32 Interval;
    belt_output Output;
    s32 NextSide = LANE_SIDE_LEFT;
};

struct splitter
{
    belt_output Outputs[2];
    s32 Next[LANE_SIDE_COUNT] = {};
};

struct factory
{
    std::vector<belt_line> Lines;
    std::vector<spawner> Spawners;
    std::vector<splitter> Splitters;
    f64 Accumulator = 0.0;
    u64 Tick = 0;
    s32 BeltSpeed = 0;
};

void RebuildFactory(const world &World, const assets &Assets, factory *Factory);
void UpdateFactory(factory *Factory, f32 Dt);
