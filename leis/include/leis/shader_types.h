#pragma once

#if defined(__SLANG__)
// Slang already has float2..float4. Only add the scalar names that types.hpp gives C++.
typedef int8_t s8;
typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
typedef uint32_t u32;
typedef int64_t s64;
typedef uint64_t u64;
typedef float r32;
typedef double r64;
typedef int32_t b32;
#else
#include "leis/types.hpp"
struct float2
{
    r32 x, y;
};

struct float3
{
    r32 x, y, z;
};

struct float4
{
    r32 x, y, z, w;
};
#endif
