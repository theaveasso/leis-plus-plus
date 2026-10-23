#pragma once

#include "leis/native_window.h"
#include "leis/types.h"

#include <cassert>
#include <type_traits>
#include <vector>

constexpr u32 MAX_ROOT_SIZE = 128;
constexpr u32 MAX_COLOR_ATTACHMENTS = 8;

namespace leis {
struct device;
struct pso;
struct command_pool;
struct command_buffer;
struct timeline_semaphore;
struct gpu_heap_owner;
struct texture;
struct resource_descriptor_heap;
struct sampler_descriptor_heap;

enum class cull_mode : u8 {
    CULL_MODE_NONE,
    CULL_MODE_FRONT,
    CULL_MODE_BACK,
    CULL_MODE_FRONT_ANN_BACK,
};

enum class format : u8 {
    FORMAT_UNDEFINED,

    FORMAT_RGBA8_UNORM,
    FORMAT_RGBA8_SRGB,

    FORMAT_RGBA16_FLOAT,

    FORMAT_BGRA8_UNORM,
    FORMAT_BGRA8_SRGB,

    FORMAT_D32_FLOAT,
};

enum texture_usage : u32 {
    TEXTURE_USAGE_NONE = 0,
    TEXTURE_USAGE_SAMPLED = 1u << 0,
    TEXTURE_USAGE_TRANSFER_SRC = 1u << 1u,
    TEXTURE_USAGE_TRANSFER_DST = 1u << 2u,
    TEXTURE_USAGE_COLOR_TARGET = 1u << 3u,
    TEXTURE_USAGE_DEPTH_TARGET = 1u << 4u,
};

constexpr texture_usage operator|(texture_usage Lhs, texture_usage Rhs) {
    return static_cast<texture_usage>(static_cast<u32>(Lhs) | static_cast<u32>(Rhs));
}

template <typename T> constexpr bool HasFlag(T Value, T Flag) {
    static_assert(std::is_enum_v<T>);
    using U = std::underlying_type_t<T>;
    return (static_cast<U>(Value) & static_cast<U>(Flag)) == static_cast<U>(Flag);
}

enum class filter : u8 {
    FILTER_NEAREST,
    FILTER_LINEAR,
};

enum class blend_mode : u8 {
    BLEND_MODE_OPAQUE,
    BLEND_MODE_ALPHA,
    BLEND_MODE_ADDITIVE,
};

enum class address_mode : u8 {
    ADDRESS_MODE_REPEAT,
    ADDRESS_MODE_CLAMP_TO_EDGE,
};

enum class load_op : u8 {
    LOAD_OP_LOAD,
    LOAD_OP_CLEAR,
    LOAD_OP_DONT_CARE,
};

enum class store_op : u8 {
    STORE_OP_STORE,
    STORE_OP_DONT_CARE,
};

using native_proc = void (*)();

struct native_device {
    u32 ApiVersion = ~0u;
    void* Instance = nullptr;
    native_proc GetInstanceProcAddr = nullptr;
    void* PhysicalDevice = nullptr;
    void* Device = nullptr;
    void* Queue = nullptr;
    u32 QueueFamily = ~0u;
    u32 ImageCount = 0;
    u32 Format = ~0u;
};

struct device_desc {
    native_window Window = {};
    const char* ApplicationName = "Leis";
    bool TransparentSwapchain = false;
    u32 DesiredSwapchainImageCount = 3;
    format DesiredSwapchainFormat = format::FORMAT_BGRA8_UNORM;
#if defined(NDEBUG)
    bool EnableValidation = false;
#else
    bool EnableValidation = true;
#endif
};

struct timeline_point {
    timeline_semaphore* Semaphore = nullptr;
    u64 Value = 0;
};

struct submit_desc {
    command_buffer* Commands = nullptr;
    timeline_point Completion = {};
};

struct graphics_pso_desc {
    std::vector<u32> VertexSpv;
    std::vector<u32> FragmentSpv;
    format ColorFormats[MAX_COLOR_ATTACHMENTS] = {};
    u32 ColorCount = 1;
    bool EnableDepthTest = false;
    format DepthFormat = format::FORMAT_UNDEFINED;
    blend_mode BlendMode = blend_mode::BLEND_MODE_OPAQUE;
    const char* DebugName = nullptr;
};

struct compute_pso_desc {
    std::vector<u32> ComputeSpv;
    const char* DebugName = nullptr;
};

struct texture_desc {
    u32 Width = 0;
    u32 Height = 0;
    format Format = format::FORMAT_UNDEFINED;
    texture_usage Usage = texture_usage::TEXTURE_USAGE_NONE;
    u32 MipLevels = 1;
    const char* DebugName = nullptr;
};

struct sampler_desc {
    filter MinFilter = filter::FILTER_LINEAR;
    filter MagFilter = filter::FILTER_LINEAR;
    filter MipFilter = filter::FILTER_LINEAR;
    address_mode AddressU = address_mode::ADDRESS_MODE_REPEAT;
    address_mode AddressV = address_mode::ADDRESS_MODE_REPEAT;
    address_mode AddressW = address_mode::ADDRESS_MODE_REPEAT;
};

template <typename T> struct gpu_cpu_range {
    T* Cpu = nullptr;
    T* Gpu = nullptr;
    u64 Count = 0;
};

struct gpu_heap {
    gpu_cpu_range<u8> Range = {};
    gpu_heap_owner* Owner = nullptr;
};

struct color_attachment {
    texture* Target = nullptr;
    load_op Load = load_op::LOAD_OP_CLEAR;
    store_op Store = store_op::STORE_OP_STORE;
    f32 Clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
};

struct depth_attachment {
    texture* Target = nullptr;
    load_op Load = load_op::LOAD_OP_CLEAR;
    store_op Store = store_op::STORE_OP_STORE;
    f32 Clear = 1.0f;
};

struct rendering_desc {
    color_attachment Colors[MAX_COLOR_ATTACHMENTS] = {};
    u32 ColorCount = 1;
    depth_attachment Depth = {};
};

[[nodiscard]] device* InitDevice(const device_desc* Desc);
void DestroyDevice(device* Device);
void WaitIdle(device* Device);

[[nodiscard]] native_device GetNativeDevice(const device* Device);
[[nodiscard]] void* GetNativeCommandBuffer(const command_buffer* Command);
void GetSwapchainExtent(const device* Device, int* Width, int* Height);
format GetSwapchainFormat(const device* Device);

[[nodiscard]] command_pool* CreateCommandPool(device* Device);
void DestroyCommandPool(command_pool* Pool);
void ResetCommandPool(command_pool* Pool);

[[nodiscard]] timeline_semaphore* CreateTimelineSemaphore(device* Device, u64 InitValue = 0);
void DestroyTimelineSemaphore(timeline_semaphore* Semaphore);
[[nodiscard]] u64 TimelineCompletedValue(const timeline_semaphore* Semaphore);
void WaitTimeline(timeline_point Point);

[[nodiscard]] pso* CreateGraphicsPSO(device* Device, const graphics_pso_desc* Desc);
[[nodiscard]] pso* CreateComputePSO(device* Device, const compute_pso_desc* Desc);
void DestroyPSO(pso* PSO);

[[nodiscard]] gpu_heap CreateGpuHeap(device* Device, u64 Size, const char* DebugName = nullptr);
void DestroyGpuHeap(gpu_heap* Heap);

[[nodiscard]] texture* CreateTexture(command_buffer* Commands, const texture_desc* Desc);
void DestroyTexture(texture* Texture);

[[nodiscard]] resource_descriptor_heap* CreateResourceDescriptorHeap(device* Device, u32 Capacity);
[[nodiscard]] sampler_descriptor_heap* CreateSamplerDescriptorHeap(device* Device, u32 Capacity);
void DestroyResourceDescriptorHeap(resource_descriptor_heap* Heap);
void DestroySamplerDescriptorHeap(sampler_descriptor_heap* Heap);

void WriteResourceDescriptor(resource_descriptor_heap* Heap, u32 Index, const texture* Texture);
void WriteSamplerDescriptor(sampler_descriptor_heap* Heap, u32 Index, const sampler_desc* Desc);

template <typename T> [[nodiscard]] gpu_cpu_range<T> Allocate(gpu_cpu_range<u8> Range, u64* Offset, u32 Count) {
    static_assert(std::is_trivially_copyable_v<T>);
    const u64 Start = (*Offset + alignof(T) - 1) & ~u64(alignof(T) - 1);
    *Offset = Start + u64(Count) * sizeof(T);
    assert(*Offset <= Range.Count);
    return {.Cpu = Range.Cpu ? (T*)(Range.Cpu + Start) : nullptr, .Gpu = (T*)(Range.Gpu + Start), .Count = Count};
}

template <typename T> [[nodiscard]] gpu_cpu_range<T> Allocate(gpu_heap* Heap, u64* Offset, u32 Count) {
    return Allocate<T>(Heap->Range, Offset, Count);
}

[[nodiscard]] bool Acquire(command_buffer* Commands);
void Submit(const submit_desc* Desc);
void SubmitAndPresent(const submit_desc* Desc);

[[nodiscard]] command_buffer* BeginCommands(command_pool* Pool);
void EndCommands(command_buffer* Commands);

void PushMarker(command_buffer* Commands, const char* Name);
void PopMarker(command_buffer* Commands);

void BeginRendering(command_buffer* Commands, const rendering_desc* Desc);
void EndRendering(command_buffer* Commands);
void BindPSO(command_buffer* Commands, const pso* PSO);
void SetCullMode(command_buffer* Commands, cull_mode CullMode);
void Draw(command_buffer* Commands, const void* Root, u32 RootSize, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0);
void DrawIndirect(command_buffer* Commands, const void* Root, u32 RootSize, const gpu_heap* Heap, const void* ArgsGpu);
void Dispatch(command_buffer* Commands, const void* Root, u32 RootSize, u32 GroupCountX, u32 GroupCountY = 1, u32 GroupCountZ = 1);
void DispatchIndirect(command_buffer* Commands, const void* Root, u32 RootSize, const gpu_heap* Heap, const void* ArgsGpu);
void Barrier(command_buffer* Commands);
void BindResourceDescriptorHeap(command_buffer* Commands, const resource_descriptor_heap* Heap);
void BindSamplerDescriptorHeap(command_buffer* Commands, const sampler_descriptor_heap* Heap);
void CopyMemoryToTexture(command_buffer* Commands, const gpu_heap* Heap, const void* SrcGpu, texture* Dst, u32 MipLevel = 0);
void GenerateMips(command_buffer* Commands, texture* Texture);

template <typename T> void Draw(command_buffer* Commands, const T& Root, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0) {
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    Draw(Commands, &Root, sizeof(T), VertexCount, InstanceCount, FirstVertex, FirstInstance);
}

template <typename T> void DrawIndirect(command_buffer* Commands, const T& Root, const gpu_heap* Heap, const void* ArgsGpu) {
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    DrawIndirect(Commands, &Root, sizeof(T), Heap, ArgsGpu);
}

template <typename T> void Dispatch(command_buffer* Commands, const T& Root, u32 GroupCountX, u32 GroupCountY = 1, u32 GroupCountZ = 1) {
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    Dispatch(Commands, &Root, sizeof(T), GroupCountX, GroupCountY, GroupCountZ);
}

template <typename T> void DispatchIndirect(command_buffer* Commands, const T& Root, const gpu_heap* Heap, const void* ArgsGpu) {
    static_assert(sizeof(T) % 4 == 0 && sizeof(T) <= MAX_ROOT_SIZE);
    DispatchIndirect(Commands, &Root, sizeof(T), Heap, ArgsGpu);
}
} // namespace leis
