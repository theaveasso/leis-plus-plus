#pragma once

#include <stdint.h>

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

static_assert(sizeof(f32) == 4);
static_assert(sizeof(f64) == 8);
static_assert(sizeof(void *) == 8);

namespace leis
{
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
} // namespace leis
