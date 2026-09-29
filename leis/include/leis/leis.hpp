#pragma once

#include "leis/span.hpp"
#include "leis/types.hpp"

namespace leis {

    struct uint32x3
    {
        u32 x = 0;
        u32 y = 0;
        u32 z = 0;
    };

    struct device;
    struct texture;
    struct render_view;
    struct pso;
    struct command_buffer;
    struct timeline_semaphore;
    struct gpu_heap_owner;
    struct texture_heap_owner;

    enum error : u8
    {
        Error_None,
        Error_Unsupported,
        Error_DeviceLost,
        Error_DriverError,
    };

    enum format : u8
    {
        Format_RGBA8_SRGB,
        Format_BGRA8_SRGB,
        Format_D32_FLOAT,
        Format_Undefined,
    };

    enum texture_usage : u32
    {
        TextureUsage_None = 0,
        TextureUsage_Sampled = 1u << 0u,
        TextureUsage_ColorAttachment = 1u << 2u,
        TextureUsage_DepthStencilAttachment = 1u << 3u,
        TextureUsage_TransferDestination = 1u << 5u,
    };

    enum load_op : u8
    {
        LoadOp_Load,
        LoadOp_Clear,
        LoadOp_Discard,
    };

    enum store_op : u8
    {
        StoreOp_Store,
        StoreOp_Discard,
    };

    enum blend_op : u8
    {
        BlendOp_Add,
        BlendOp_Subtract,
        BlendOp_ReverseSubtract,
        BlendOp_Min,
        BlendOp_Max,
    };

    enum blend_factor : u8
    {
        BlendFactor_Zero,
        BlendFactor_One,
        BlendFactor_SrcColor,
        BlendFactor_OneMinusSrcColor,
        BlendFactor_DstColor,
        BlendFactor_OneMinusDstColor,
        BlendFactor_SrcAlpha,
        BlendFactor_OneMinusSrcAlpha,
        BlendFactor_SrcAlphaSaturate,
    };

    enum stage : u64
    {
        Stage_None = 0,
        Stage_Vertex = 1ull << 0,
        Stage_Fragment = 1ull << 1,
        Stage_ColorOutput = 1ull << 2,
        Stage_Compute = 1ull << 3,
        Stage_Transfer = 1ull << 4,
        Stage_AllCommands = 1ull << 5,
    };
    constexpr stage operator|(stage Lhs, stage Rhs)
    {
        return static_cast<stage>(static_cast<u64>(Lhs) | static_cast<u64>(Rhs));
    }

    enum access : u64
    {
        Access_None = 0,
        Access_IndirectCommandRead = 1ull << 0,
        Access_TransferWrite = 1ull << 1,
        Access_ShaderRead = 1ull << 2,
        Access_ShaderWrite = 1ull << 3,
        Access_ColorRead = 1ull << 4,
        Access_ColorWrite = 1ull << 5,
        Access_DepthStencilRead = 1ull << 6,
        Access_DepthStencilWrite = 1ull << 7,
    };
    constexpr access operator|(access Lhs, access Rhs)
    {
        return static_cast<access>(static_cast<u64>(Lhs) | static_cast<u64>(Rhs));
    }

    struct device_init
    {
        device* Device = nullptr;
        error Error = Error_None;
    };

    struct device_desc
    {
        const char* ApplicationName = "Leis";
        void* Window = nullptr;
        format SwapchainFormat = Format_Undefined;
        u32 DesiredSwapchainImageCount = 2;
    };

    struct device_caps
    {
        const char* DeviceName = nullptr;
        u32 MaxPushDataSize = 0;
    };

    struct swapchain_frame
    {
        render_view* View = nullptr;
        u32 ExtentX = 0;
        u32 ExtentY = 0;
    };

    struct timeline_point
    {
        timeline_semaphore* Semaphore = nullptr;
        u64 Value = 0;
    };

    struct clear_color
    {
        r32 r = 0.0f;
        r32 g = 0.0f;
        r32 b = 0.0f;
        r32 a = 1.0f;
    };

    struct color_attachment
    {
        render_view* View = nullptr;
        load_op Load = LoadOp_Load;
        store_op Store = StoreOp_Store;
        clear_color Clear = {};
    };

    struct rendering_desc
    {
        span<const color_attachment> Colors = {};
    };

    struct blend_component_state
    {
        blend_factor Src = BlendFactor_One;
        blend_factor Dst = BlendFactor_Zero;
        blend_op Op = BlendOp_Add;
    };

    struct blend_state
    {
        b32 Enabled = false;
        blend_component_state Color = {};
        blend_component_state Alpha = {};
    };

    struct color_target_desc
    {
        format Format = Format_Undefined;
        blend_state Blend = {};
        u8 WriteMask = 0xf;
    };

    struct graphics_pso_desc
    {
        span<const u32> VertexSpirv = {};
        span<const u32> FragmentSpirv = {};
        span<const color_target_desc> ColorTargets = {};
    };

    struct compute_pso_desc
    {
        span<const u32> ComputeSpirv = {};
    };

    template<typename T> struct gpu_cpu_range
    {
        T* Cpu = nullptr;
        T* Gpu = nullptr;
        u64 Size = 0; // Bytes, independent of T
    };

    struct gpu_heap
    {
        gpu_cpu_range<byte> Range = {};
        const gpu_heap_owner* Owner = nullptr;
    };

    [[nodiscard]] device_init CreateDevice(const device_desc& Desc = {});
    void DestroyDevice(device* Device);
    [[nodiscard]] const device_caps& GetDeviceCaps(const device* Device);

    void WaitIdle(device* Device);

    [[nodiscard]] swapchain_frame Acquire(device* Device);
    void SubmitAndPresent(device* Device, span<command_buffer* const> Cmds, timeline_point Completion);

    [[nodiscard]] timeline_semaphore* CreateTimelineSemaphore(device* Device, u64 InitialValue = 0);
    void DestroyTimelineSemaphore(timeline_semaphore* Semaphore);
    void WaitTimeline(timeline_point Point);

    [[nodiscard]] pso* CreateGraphicsPSO(device* Device, const graphics_pso_desc& Desc);
    [[nodiscard]] pso* CreateComputePSO(device* Device, const compute_pso_desc& Desc);
    void DestroyPSO(pso* PSO);

    [[nodiscard]] gpu_heap CreateGpuHeap(device* Device, u64 ByteCount);
    void DestroyGpuHeap(const gpu_heap& Heap);

    [[nodiscard]] command_buffer* BeginCommands(device* Device);

    void Barrier(command_buffer* Cmd, stage Before, access BeforeAccess, stage After, access AfterAccess);

    void BeginRendering(command_buffer* Cmd, const rendering_desc& Desc);
    void EndRendering(command_buffer* Cmd);
    void BindPSO(command_buffer* Cmd, const pso* PSO);
    void Draw(command_buffer* Cmd, byte_span Constants, u32 VertexCount, u32 InstanceCount = 1, u32 FirstVertex = 0, u32 FirstInstance = 0);
    void Dispatch(command_buffer* Cmd, byte_span Constants, uint32x3 GroupCount);

} // namespace leis
