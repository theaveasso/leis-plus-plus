#pragma once

#include <vector>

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
#if defined(NDEBUG)
    bool EnableValidation = false;
#else
    bool EnableValidation = true;
#endif
};

struct graphics_pso_desc
{
    std::vector<u32> VertexSpv;
    std::vector<u32> FragmentSpv;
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
