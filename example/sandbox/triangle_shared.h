#pragma once

#include <leis/shader_types.h>

struct TriangleConstants
{
    float2* positions; // 3 positions in clip space, read by vertexMain.
};

#if !defined(__SLANG__)
static_assert(sizeof(TriangleConstants) == 8);
#endif
