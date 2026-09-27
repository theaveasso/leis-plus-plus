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

    [[nodiscard]] DeviceInit createDevice(const DeviceDesc& desc = {});
    void destroyDevice(Device* device);
    [[nodiscard]] const DeviceCaps& getDeviceCaps(const Device* device);
    [[nodiscard]] bool supportsTextureFormat(const Device* device, Format format, TextureUsage usage);

    void waitIdle(Device* device);

    [[nodiscard]] SwapchainFrame acquire(Device* device);
    void submitAndPresent(Device* device, Span<CommandBuffer* const> cmds, TimelinePoint completion);

    [[nodiscard]] CommandBuffer* beginCommands(Device* device);

    void beginRendering(CommandBuffer* cmd, const RenderingDesc& desc);
    void endRendering(CommandBuffer* cmd);

} // namespace leis
