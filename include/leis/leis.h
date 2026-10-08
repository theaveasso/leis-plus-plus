#pragma once

#include <cassert>
#include <type_traits>
#include <vector>

#include "native_window.h"
#include "types.h"

constexpr u32 MAX_ROOT_SIZE = 128;

namespace leis
{
struct device;
struct pso;
struct command_buffer;
struct gpu_heap_owner;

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
    bool EnableDepthTest = true;
};

struct compute_pso_desc
{
    std::vector<u32> ComputeSpv;
};

template<typename T>
struct gpu_cpu_range
{
    T *Cpu = nullptr;
    T *Gpu = nullptr;
    u64 Count = 0;
};

struct gpu_heap
{
    gpu_cpu_range<u8> Range = {};
    gpu_heap_owner *Owner = nullptr;
};

[[nodiscard]] device *InitDevice(const device_desc *Desc);
void DestroyDevice(device *Device);
void WaitIdle(device *Device);

void GetSwapchainExtent(device *Device, int *Width, int *Height);

[[nodiscard]] pso *CreateGraphicsPSO(device *Device, const graphics_pso_desc *Desc);
[[nodiscard]] pso *CreateComputePSO(device *Device, const compute_pso_desc *Desc);
void DestroyPSO(pso *PSO);

[[nodiscard]] gpu_heap CreateGpuHeap(device *Device, u64 Size);
void DestroyGpuHeap(gpu_heap *Heap);

template<typename T>
[[nodiscard]] gpu_cpu_range<T> Allocate(gpu_heap *Heap, u64 *Offset, u32 Count)
{
    static_assert(std::is_trivially_copyable_v<T>);
    const u64 Start = (*Offset + alignof(T) - 1) & ~u64(alignof(T) - 1);
    *Offset = Start + u64(Count) * sizeof(T);
    return {.Cpu = Heap->Range.Cpu ? (T *)(Heap->Range.Cpu + Start) : nullptr, .Gpu = (T *)(Heap->Range.Gpu + Start), .Count = Count};
}

[[nodiscard]] bool Acquire(device *Device);
void Submit(command_buffer *Commands);
void SubmitAndPresent(command_buffer *Commands);

[[nodiscard]] command_buffer *BeginCommands(device *Device);
void WaitForCommands(command_buffer *Commands);

void BeginRendering(command_buffer *Commands);
void EndRendering(command_buffer *Commands);
void BindPSO(command_buffer *Commands, const pso *PSO);
void Draw(command_buffer *Commands, const void *Root, u32 RootSize, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0);
void Dispatch(command_buffer *Commands, const void *Root, u32 RootSize, u32 GroupCountX, u32 GroupCountY = 1, u32 GroupCountZ = 1);
void Barrier(command_buffer *Commands);

template<typename T>
void Draw(command_buffer *Commands, const T &Root, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0)
{
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    Draw(Commands, &Root, sizeof(T), VertexCount, InstanceCount, FirstVertex, FirstInstance);
}

template<typename T>
void Dispatch(command_buffer *Commands, const T &Root, u32 GroupCountX, u32 GroupCountY = 1, u32 GroupCountZ = 1)
{
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    Dispatch(Commands, &Root, sizeof(T), GroupCountX, GroupCountY, GroupCountZ);
}
} // namespace leis
