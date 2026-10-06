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

struct graphics_pso_desc
{
    const char *VertexSpvPath;
    const char *FragmentSpvPath;
};

struct compute_pso_desc
{
    const char *ComputeSpvPath;
};

[[nodiscard]] device *InitDevice(const device_desc *Desc);
void DestroyDevice(device *Device);

[[nodiscard]] pso *CreateGraphicsPSO(device *Device, const graphics_pso_desc *Desc);
[[nodiscard]] pso *CreateComputePSO(device *Device, const compute_pso_desc *Desc);
void DestroyPSO(pso *PSO);
} // namespace leis
