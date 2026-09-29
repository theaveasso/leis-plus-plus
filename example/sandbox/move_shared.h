#pragma once

#include "quad_shared.h"
#include <leis/shader_types.h>

struct unit
{
    float2 Position;
    float2 Velocity;
    u32 Color;
    u32 Pad;
};

struct move_constants
{
    unit* Units;
    quad* Quads;
    float2 PassSize;
    u32 Count;
    r32 Dt;
};

#if !defined(__SLANG__)
static_assert(sizeof(unit) == 24);
static_assert(sizeof(move_constants) == 32);
#endif
