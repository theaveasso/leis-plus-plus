#pragma once

#include <leis/shader_types.h>

struct triangle_constants
{
    float2* Positions; // 3 positions in clip space, read by VertexMain.
};

#if !defined(__SLANG__)
static_assert(sizeof(triangle_constants) == 8);
#endif
