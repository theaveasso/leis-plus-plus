#pragma once

#include <vector>

#include "leis/types.h"

namespace leis
{
[[nodiscard]] std::vector<u32> ReadSpv(const char *Path);
}
