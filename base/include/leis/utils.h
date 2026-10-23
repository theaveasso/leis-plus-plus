#pragma once

#include "types.h"

namespace detail {
constexpr u64 AlignUp(u64 X, u64 A) {
    return (X + A - 1) / A * A;
}
} // namespace detail
