#pragma once

#include "leis/types.h"

#include <vector>

namespace leis {
[[nodiscard]] std::vector<u32> ReadSpv(const char* Path);
}
