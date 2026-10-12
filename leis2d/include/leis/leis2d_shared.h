#pragma once

#define MAX_QUADS 65536

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
using float4 = glm::vec4;

#else
typedef uint u32;
#endif

struct quad_instance
{
    float2 Position;
    float2 Size;
    float4 UVRect;
    float4 Tint;
    u32 TextureIndex;
};

struct quad_root
{
    quad_instance *Quads;
    float2 ScreenSize;
};

#if defined(__cplusplus)
static_assert(sizeof(quad_instance) == 52);
static_assert(sizeof(quad_root) == 16);
#endif
