#pragma once

#include "quad_shared.h"
#include <leis/shader_types.h>

struct unit
{
    float2 Position;
    float2 Velocity;
    uint32 Color;
    uint32 Pad;
};

struct move_constants
{
    unit* Units;
    quad* Quads;
    float2 PassSize;
    uint32 Count;
    float Dt;
};

#if !defined(__SLANG__)
static_assert(sizeof(unit) == 24);
static_assert(sizeof(move_constants) == 32);
#endif
