#pragma once

#define MAX_QUADS 65536

#if defined(__cplusplus)
#include <glm/glm.hpp>

using float2 = glm::vec2;
using float4 = glm::vec4;

#endif

struct quad_instance
{
    float2 Position;
    float2 Size;
    float4 Tint;
};

struct quad_root
{
    quad_instance *Quads;
    float2 ScreenSize;
};

#if defined(__cplusplus)
static_assert(sizeof(quad_instance) == 32);
static_assert(sizeof(quad_root) == 16);
#endif
