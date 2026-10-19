#pragma once

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
using float3 = glm::vec3;
using float4 = glm::vec4;

using float4x4 = glm::mat4;
#else
typedef uint u32;
#endif

struct frame_data
{
    float4x4 ViewProj;
    float4 LightDir;
};

struct vertex
{
    float3 Position;
    float3 Normal;
    float2 TexCoord;
};

struct material
{
    float4 BaseColorFactor;
    u32 BaseColorTexture;
    u32 Pad[3];
};

struct draw_args
{
    float4x4 World;
    vertex *Vertices;
    u32 *Indices;
    frame_data *FrameData;
    material *Materials;
};

#if defined(__cplusplus)
static_assert(sizeof(vertex) == 32);
static_assert(sizeof(draw_args) == 96);
#endif
