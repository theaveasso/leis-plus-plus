#pragma once

#define MAX_QUADS 65536

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
using float4 = glm::vec4;

#else
typedef uint u32;
typedef float f32;
#endif

struct transform2d
{
    float2 X;
    float2 Y;
    float2 Origin;
};

struct quad_instance
{
    transform2d Transform;
    float4 UVRect;
    float4 Tint;
    u32 TextureIndex;
};

struct quad_root
{
    quad_instance *Quads;
    float2 ScreenSize;
    float2 CameraPosition;
    f32 CameraZoom;
    f32 Pad01;
};

#if defined(__cplusplus)
static_assert(sizeof(transform2d) == 24);
static_assert(sizeof(quad_instance) == 60);
static_assert(sizeof(quad_root) == 32);
#endif
