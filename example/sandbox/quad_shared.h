#pragma once

#include <leis/shader_types.h>

struct Quad
{
    float2 min;
    float2 max;
    uint32 color;
    uint32 pad;
};

struct QuadConstants
{
    Quad* quads;
    float2 passSize;
};

#if !defined(__SLANG__)
static_assert(sizeof(Quad) == 24);
static_assert(sizeof(QuadConstants) == 16);
#endif
