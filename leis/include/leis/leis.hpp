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

    enum class BlenOp : uint8
    {
        ADD,
        SUBTRACT,
        REVERSE_SUBTRACT,
        MINIMUM,
        MAXIMUM,
    };

    enum class BlendFactor : uint8
    {
        ZERO,
        ONE,
        SOURCE_COLOR,
        ONE_MINUS_SOURCE_COLOR,
        DESTINATION_COLOR,
        ONE_MINUS_DESTINATION_COLOR,
        SOURCE_ALPHA,
        ONE_MINUS_SOURCE_ALPHA,
        ONE_MINUS_DESTINATION_ALPHA,
        SOURCE_ALPHA_SATURATE,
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
    };

    struct SwapchainFrame
    {
        RenderView* view = nullptr;
        uint32 extentX;
        uint32 extentY;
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
        BlenOp op = BlenOp::ADD;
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
        uint32 writeMask = 0xf;
    };

    struct GraphicsPSODesc
    {
        Span<const uint32> vertexSpirv = {};
        Span<const uint32> fragmentSpirv = {};
        Span<const ColorTargetDesc> colorTargets = {};
    };

    [[nodiscard]] DeviceInit createDevice(const DeviceDesc& desc = {});
    void destroyDevice(Device* device);
    [[nodiscard]] const DeviceCaps& getDeviceCaps(const Device* device);
    [[nodiscard]] bool supportsTextureFormat(const Device* device, Format format, TextureUsage usage);

    [[nodiscard]] PSO* createGraphicsPSO(Device* device, const GraphicsPSODesc& desc);
    void destroyPSO(PSO* pso);

    void waitIdle(Device* device);

    [[nodiscard]] SwapchainFrame acquire(Device* device);
    void submitAndPresent(Device* device, Span<CommandBuffer* const> cmds, TimelinePoint completion);

    [[nodiscard]] CommandBuffer* beginCommands(Device* device);

    void beginRendering(CommandBuffer* cmd, const RenderingDesc& desc);
    void endRendering(CommandBuffer* cmd);
    void bindPSO(CommandBuffer* cmd, const PSO* pso);
    void draw(CommandBuffer* cmd, uint32 vertexCount, uint32 instanceCount, uint32 firstVertex = 0, uint32 firstInstance = 0);

} // namespace leis
