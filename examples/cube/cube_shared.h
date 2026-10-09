#pragma once

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
using float3 = glm::vec3;
using float4 = glm::vec4;
using float4x4 = glm::mat4;
using mat4 = glm::mat4x4;

#else
typedef uint u32;
#endif

struct vertex
{
    float3 Position;
    float3 Color;
    float2 UV;
};

struct cube_root
{
    float4x4 MVP;
    vertex *VerticesPtr;
    u32 *IndicesPtr;
    u32 TextureIndex;
    u32 SamplerIndex;
};
