#pragma once

#include <vector>

#include "native_window.h"
#include "types.h"

constexpr u32 MAX_ROOT_SIZE = 128;

namespace leis
{
struct device;
struct pso;
struct command_buffer;

enum class format : u8
{
    FORMAT_RGBA8_SRGB,
    FORMAT_BGRA8_SRGB,
    FORMAT_D32_FLOAT,
    FORMAT_UNDEFINED,
};

struct device_desc
{
    native_window Window = {};
    const char *ApplicationName = "Leis";
    u32 DesiredSwapchainImageCount = 3;
    format DesiredSwapchainFormat = format::FORMAT_BGRA8_SRGB;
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
void WaitIdle(device *Device);

[[nodiscard]] pso *CreateGraphicsPSO(device *Device, const graphics_pso_desc *Desc);
[[nodiscard]] pso *CreateComputePSO(device *Device, const compute_pso_desc *Desc);
void DestroyPSO(pso *PSO);

[[nodiscard]] command_buffer *BeginCommands(device *Device);
void BeginRendering(command_buffer *Commands);
void EndRendering(command_buffer *Commands);
void BindPSO(command_buffer *Commands, const pso *PSO);
void Draw(command_buffer *Commands, const void *Root, u32 RootSize, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0);

template<typename T>
void Draw(command_buffer *Commands, const T &Root, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0)
{
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    Draw(Commands, &Root, sizeof(T), VertexCount, InstanceCount, FirstVertex, FirstInstance);
}

[[nodiscard]] bool Acquire(device *Device);
void SubmitAndPresent(command_buffer *Commands);
} // namespace leis
