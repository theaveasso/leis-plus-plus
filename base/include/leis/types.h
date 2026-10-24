#pragma once

#include <glm/glm.hpp>
#include <stdint.h>

#if defined(__cplusplus)
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef float f32;
typedef double f64;
typedef uintptr_t umm;
#endif

static_assert(sizeof(f32) == 4);
static_assert(sizeof(f64) == 8);
static_assert(sizeof(void*) == 8);

namespace leis {
using ::f32;
using ::f64;
using ::s16;
using ::s32;
using ::s64;
using ::s8;
using ::size_t;
using ::u16;
using ::u32;
using ::u64;
using ::u8;
using ::umm;

inline constexpr u32 INVALID_HANDLE = ~0u;
} // namespace leis

#if defined(__cplusplus)
using float2 = glm::vec2;
using float3 = glm::vec3;
using float4 = glm::vec4;
using float4x4 = glm::mat4;
#else
typedef uint u32;
typedef float f32;
#endif
