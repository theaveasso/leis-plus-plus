#pragma once

#if defined(__cplusplus)
#include <leis/types.h>
#else
typedef uint u32;
#endif

#define COMPUTE_GROUP_SIZE_X 64

struct compute_root
{
    u32 Count;
    u32 *NumbersPtr;
};
