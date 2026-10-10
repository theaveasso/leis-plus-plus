#pragma once

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
#else
typedef uint u32;
typedef float f32;
#endif

#define COMPUTE_GROUP_SIZE_X 64

struct particle
{
    float2 Position;
    float2 Velocity;
};

struct particle_root
{
    particle *ParticlePtr;
    u32 Count;
    f32 Dt;
    f32 Size;
    f32 Aspect;
};
