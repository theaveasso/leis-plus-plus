#pragma once

#include <vector>

#include "belt.h"
#include "world.h"

constexpr f64 SIM_TICK = 1.0 / 60.0;
constexpr s32 BELT_SPEED = 8;

enum item_type : u16
{
    ITEM_NONE,
    ITEM_A,
    ITEM_B,
    ITEM_COUNT,
};

struct factory
{
    std::vector<belt_line> Lines;
    f64 Accumulator = 0.0;
    u64 Tick = 0;
};

void RebuildBeltLines(world &World, std::vector<belt_line> *Lines);
void UpdateFactory(factory *Factory, f32 Dt);
