#pragma once

#include "native_window.h"
#include "types.h"

namespace leis
{
struct device;
struct pso;

struct device_desc
{
    native_window Window = {};
    const char *ApplicationName = "Leis";
    u32 DesiredSwapchainImageCount = 3;
    bool EnabledDebug = true;
};

[[nodiscard]] device *InitDevice(const device_desc *Desc);
void DestroyDevice(device *Device);

} // namespace leis
