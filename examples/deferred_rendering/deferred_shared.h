#pragma once

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
using float3 = glm::vec3;
using float4 = glm::vec4;
using float4x4 = glm::mat4x4;

#else
typedef uint u32;
#endif

struct vertex
{
    float3 Position;
    float3 Color;
    float3 Normal;
    float2 UV;
};

struct object_data
{
    float4x4 MVP;
    float4x4 Model;
};

struct cube_root
{
    object_data *ObjectDatasPtr = nullptr;
    vertex *VerticesPtr = nullptr;
    u32 *IndicesPtr = nullptr;
    u32 TextureIndex;
    u32 SamplerIndex;
};

struct lighting_root
{
    float3 ToLight;
    u32 AlbedoIndex;
    u32 NormalIndex;
    u32 DepthIndex;
};
