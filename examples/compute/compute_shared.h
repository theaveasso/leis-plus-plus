#pragma once

#if defined(__cplusplus)
#include <glm/glm.hpp>
#include <leis/types.h>

using float2 = glm::vec2;
#else
typedef uint u32;
typedef float f32;
#endif

#define MAX_PARTICLES 65536
#define COMPUTE_GROUP_SIZE_X 64

struct particle
{
    float2 Position;
    float2 Velocity;
    f32 Age;
    f32 Lifespan;
};

struct dispatch_args
{
    u32 X, Y, Z;
};

struct draw_args
{
    u32 VertexCount;
    u32 InstanceCount;
    u32 FirstVertex;
    u32 FirstInstance;
};

struct particle_root
{
    particle *ParticlePtr;
    u32 *AliveListPtr;
    dispatch_args *DispatchArgs;
    draw_args *DrawArgs;
    u32 Count;
    f32 Dt;
    f32 Aspect;
    f32 Size;
    u32 SpawnHead;
    u32 SpawnCount;
    f32 Time;
};

#if defined(__cplusplus)
static_assert(sizeof(particle) == 24);
static_assert(sizeof(dispatch_args) == 12);
static_assert(sizeof(draw_args) == 16);
static_assert(sizeof(particle_root) == 64);
#endif
