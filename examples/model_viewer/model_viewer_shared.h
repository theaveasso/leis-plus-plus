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
typedef float f32;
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
    float4 Color = float4(1.0f, 1.0f, 1.0f, 1.0f);
};

struct material
{
    float4 BaseColorFactor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    u32 BaseColorTexture = 0;
    f32 AlphaCutoff = 0;
    u32 Pad[1];
};

struct draw_args
{
    float4x4 World;
    vertex *Vertices;
    u32 *Indices;
    material *Materials;
    frame_data *FrameData;
};

#if defined(__cplusplus)
static_assert(sizeof(vertex) == 48);
static_assert(sizeof(material) == 28);
static_assert(sizeof(draw_args) == 96);
#endif
