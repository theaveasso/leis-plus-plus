#pragma once

#include <leis/shader_types.h>

struct quad
{
    float2 Min;
    float2 Max;
    uint32 Color;
    uint32 Pad;
};

struct quad_constants
{
    quad* Quads;
    float2 PassSize;
};

#if !defined(__SLANG__)
static_assert(sizeof(quad) == 24);
static_assert(sizeof(quad_constants) == 16);
#endif
