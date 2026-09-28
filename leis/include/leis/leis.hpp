#pragma once

#include "leis/span.hpp"
#include "leis/types.hpp"

namespace leis {

    struct Device;
    struct Texture;
    struct RenderView;
    struct PSO;
    struct CommandBuffer;
    struct TimelineSemaphore;
    struct GpuHeapOwner;
    struct TextureHeapOwner;

    enum class Error : uint8
    {
        NONE,
        UNSUPPORTED,
        DEVICE_LOST,
        DRIVER_ERROR,
    };

    enum class Format : uint8
    {
        RGBA8_SRGB,
        BGRA8_SRGB,
        D32_FLOAT,
        UNDEFINED,
    };

    enum class TextureUsage : uint32
    {
        NONE = 0,
        SAMPLED = 1u << 0u,
        COLOR_ATTACHMENT = 1u << 2u,
        DEPTH_STENCIL_ATTACHMENT = 1u << 3u,
        TRANSFER_DESTINATION = 1u << 5u,
    };

    enum class LoadOp : uint8
    {
        LOAD,
        CLEAR,
        DISCARD,
    };

    enum class StoreOp : uint8
    {
        STORE,
        DISCARD,
    };

    enum class BlendOp : uint8
    {
        ADD,
        SUBTRACT,
        REVERSE_SUBTRACT,
        MIN,
        MAX,
    };

    enum class BlendFactor : uint8
    {
        ZERO,
        ONE,
        SRC_COLOR,
        ONE_MINUS_SRC_COLOR,
        DST_COLOR,
        ONE_MINUS_DST_COLOR,
        SRC_ALPHA,
        ONE_MINUS_SRC_ALPHA,
        SRC_ALPHA_SATURATE,
    };

    struct DeviceInit
    {
        Device* device = nullptr;
        Error error = Error::NONE;
    };

    struct DeviceDesc
    {
        const char* applicationName = "Leis";
        void* window = nullptr;
        Format swapchainFormat = Format::UNDEFINED;
        uint32 desiredSwapchainImageCount = 2;
    };

    struct DeviceCaps
    {
        const char* deviceName = nullptr;
        uint32 maxPushDataSize = 0;
    };

    struct SwapchainFrame
    {
        RenderView* view = nullptr;
        uint32 extentX = 0;
        uint32 extentY = 0;
    };

    struct TimelinePoint
    {
        TimelineSemaphore* semaphore = nullptr;
        uint64 value = 0;
    };

    struct ClearColor
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 1.0f;
    };

    struct ColorAttachment
    {
        RenderView* view = nullptr;
        LoadOp load = LoadOp::LOAD;
        StoreOp store = StoreOp::STORE;
        ClearColor clear = {};
    };

    struct RenderingDesc
    {
        Span<const ColorAttachment> colors = {};
    };

    struct BlendComponentState
    {
        BlendFactor src = BlendFactor::ONE;
        BlendFactor dst = BlendFactor::ZERO;
        BlendOp op = BlendOp::ADD;
    };

    struct BlendState
    {
        bool enabled = false;
        BlendComponentState color = {};
        BlendComponentState alpha = {};
    };

    struct ColorTargetDesc
    {
        Format format = Format::UNDEFINED;
        BlendState blend = {};
        uint8 writeMask = 0xf;
    };

    struct GraphicsPSODesc
    {
        Span<const uint32> vertexSpirv = {};
        Span<const uint32> fragmentSpirv = {};
        Span<const ColorTargetDesc> colorTargets = {};
    };

    template<typename T> struct GpuCpuRange
    {
        T* cpu = nullptr;
        T* gpu = nullptr;
        uint64 size = 0; // Bytes, independent of T
    };

    struct GpuHeap
    {
        GpuCpuRange<byte> range = {};
        const GpuHeapOwner* owner = nullptr;
    };

    [[nodiscard]] DeviceInit createDevice(const DeviceDesc& desc = {});
    void destroyDevice(Device* device);
    [[nodiscard]] const DeviceCaps& getDeviceCaps(const Device* device);

    void waitIdle(Device* device);

    [[nodiscard]] SwapchainFrame acquire(Device* device);
    void submitAndPresent(Device* device, Span<CommandBuffer* const> cmds, TimelinePoint completion);

    [[nodiscard]] TimelineSemaphore* createTimelineSemaphore(Device* device, uint64 initialValue = 0);
    void destroyTimelineSemaphore(TimelineSemaphore* semaphore);
    void waitTimeline(TimelinePoint point);

    [[nodiscard]] PSO* createGraphicsPSO(Device* device, const GraphicsPSODesc& desc);
    void destroyPSO(PSO* pso);

    [[nodiscard]] GpuHeap createGpuHeap(Device* device, uint64 byteCount);
    void destroyGpuHeap(const GpuHeap& heap);

    [[nodiscard]] CommandBuffer* beginCommands(Device* device);
    void beginRendering(CommandBuffer* cmd, const RenderingDesc& desc);
    void endRendering(CommandBuffer* cmd);
    void bindPSO(CommandBuffer* cmd, const PSO* pso);
    void draw(CommandBuffer* cmd, ByteSpan constants, uint32 vertexCount, uint32 instanceCount = 1, uint32 firstVertex = 0, uint32 firstInstance = 0);

} // namespace leis
