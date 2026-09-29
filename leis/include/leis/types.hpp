#pragma once

#include <limits.h>
#include <stddef.h>

typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef long long s64;
typedef unsigned long long u64;
typedef float r32;
typedef double r64;
typedef s32 b32;
typedef unsigned char byte;
typedef u64 uintptr;

static_assert(CHAR_BIT == 8 && sizeof(s8) == 1 && sizeof(u8) == 1);
static_assert(sizeof(s16) == 2 && sizeof(u16) == 2 && sizeof(s32) == 4 && sizeof(u32) == 4);
static_assert(sizeof(s64) == 8 && sizeof(u64) == 8 && sizeof(void*) == 8 && sizeof(size_t) == 8);

namespace leis {
    using ::b32;
    using ::byte;
    using ::r32;
    using ::r64;
    using ::s16;
    using ::s32;
    using ::s64;
    using ::s8;
    using ::size_t;
    using ::u16;
    using ::u32;
    using ::u64;
    using ::u8;
    using ::uintptr;
    inline constexpr size_t MAXIMUM_ALIGNMENT = alignof(long double);
} // namespace leis
