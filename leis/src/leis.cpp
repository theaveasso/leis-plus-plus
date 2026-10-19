#include "leis/leis.h"
#include "leis/math.h"

#include <cassert>
#include <cstdio>
#include <format>
#include <vector>
#include <vulkan/vulkan_core.h>

// clang-format off
#define VK_USE_PLATFORM_WIN32_KHR
#include "config.h"
#include <VkBootstrap.h>
// clang-format on

namespace leis
{
struct command_pool
{
    device *State = nullptr;
    VkCommandPool Handle = VK_NULL_HANDLE;
    command_buffer *First = nullptr;
    command_buffer *Last = nullptr;
    command_buffer *NextBuffer = nullptr;
};

struct command_buffer
{
    device *State = nullptr;
    command_buffer *Next = nullptr;
    VkCommandBuffer Handle = VK_NULL_HANDLE;
    bool Presents = false;
    bool Ended = false;
};

struct timeline_semaphore
{
    device *State = nullptr;
    VkSemaphore Handle = VK_NULL_HANDLE;
};

struct present_context
{
    VkSemaphore Acquired = VK_NULL_HANDLE;
    VkSemaphore Rendered = VK_NULL_HANDLE;
    VkFence Presented = VK_NULL_HANDLE;
    bool PresentPending = false;
};

struct texture
{
    device *State = nullptr;
    u32 Width = 0;
    u32 Height = 0;
    format Format = format::FORMAT_UNDEFINED;
    u32 MipLevels = 1;
    VkImage Image = VK_NULL_HANDLE;
    VkImageView View = VK_NULL_HANDLE;
    VkDeviceMemory Memory = VK_NULL_HANDLE;
};

struct texture_descriptor_heap
{
    device *State = nullptr;
    VkDescriptorPool Pool = VK_NULL_HANDLE;
    VkDescriptorSet Set = VK_NULL_HANDLE;
    u32 Capacity = 0;
};

struct sampler_descriptor_heap
{
    device *State = nullptr;
    VkDescriptorPool Pool = VK_NULL_HANDLE;
    VkDescriptorSet Set = VK_NULL_HANDLE;
    u32 Capacity = 0;
    VkSampler Samplers[MAX_SAMPLER_DESCRIPTORS] = {};
};

struct heap_properties
{
    VkDeviceSize ResourceHeapAlignment = 0;
    VkDeviceSize ResourceHeapMinReservedRange = 0;
    VkDeviceSize SamplerHeapAlignment = 0;
    VkDeviceSize SamplerHeapMinReservedRange = 0;
    VkDeviceSize SampledImageSize = 0;
    VkDeviceSize SamplerSize = 0;
    VkDeviceSize UniformBufferSize = 0;
    VkDeviceSize StorageBufferSize = 0;
    VkDeviceSize ImageDescriptorAlignment = 0;
    VkDeviceSize BufferDescriptorAlignment = 0;
    VkDeviceSize SamplerDescriptorAlignment = 0;
    VkDeviceSize MaxPushDataSize = 0;
    u32 UniformBufferStride = 0;
    u32 SampledImageStride = 0;
};

struct device
{
    vkb::Instance Instance;
    vkb::InstanceDispatchTable InstanceDispatchTable;
    VkSurfaceKHR Surface = VK_NULL_HANDLE;
    vkb::PhysicalDevice PhysicalDevice;
    vkb::Device LogicalDevice;
    vkb::DispatchTable DispatchTable;
    u32 HeapMemoryType = ~0u;
    VkQueue Queue = VK_NULL_HANDLE;
    heap_properties HeapProperties = {};
    u32 QueueFamily = ~0u;
    bool TransparentSwapchain = false;
    format SwapchainFormat = format::FORMAT_UNDEFINED;
    vkb::Swapchain Swapchain;
    bool SwapchainAcquired = false;
    bool SwapchainRecreate = false;
    bool SwapchainImageRendered = false;
    std::vector<VkImage> SwapchainImages;
    std::vector<VkImageView> SwapchainViews;
    u32 ImageIndex = 0;
    present_context PresentContexts[MAX_SWAPCHAIN_IMAGE];
    u32 PresentContextCount = 0;
    u32 NextPresentContext = 0;
    VkDescriptorSetLayout TextureDescriptorSetLayout = VK_NULL_HANDLE;
    VkDescriptorSetLayout SamplerDescriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;

    device() = default;
    device(const device &) = delete;
    device &operator=(const device &) = delete;
    device(device &&) = delete;
    device &operator=(device &&) = delete;
    ~device();
};

struct pso
{
    device *State = nullptr;
    VkShaderEXT Shaders[2] = {};
    VkShaderStageFlagBits Stages[2] = {};
    u32 ShaderCount = 0;

    bool EnableDepthTest = false;
    format DepthFormat = format::FORMAT_UNDEFINED;
    blend_mode BlendMode = blend_mode::BLEND_MODE_OPAQUE;
};

struct backing_buffer
{
    VkBuffer Handle = VK_NULL_HANDLE;
    VkDeviceMemory DeviceMemory = VK_NULL_HANDLE;
    VkDeviceSize Size = 0;
    void *Mapped = nullptr;
    VkDeviceAddress Address = 0;
};

struct gpu_heap_owner
{
    device *State = nullptr;
    backing_buffer Backing;
};

namespace
{
struct image_barrier
{
    VkPipelineStageFlags2 SrcStage;
    VkAccessFlags2 SrcAccess;
    VkPipelineStageFlags2 DstStage;
    VkAccessFlags2 DstAccess;
    VkImageLayout OldLayout;
    VkImageLayout NewLayout;
};

constexpr image_barrier IMAGE_BARRIER_TEXTURE_INIT = {
    .SrcStage = VK_PIPELINE_STAGE_2_NONE,
    .SrcAccess = VK_ACCESS_2_NONE,
    .DstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
    .DstAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
    .OldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    .NewLayout = VK_IMAGE_LAYOUT_GENERAL,
};
constexpr image_barrier IMAGE_BARRIER_SWAPCHAIN_TO_RENDER = {
    .SrcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    .SrcAccess = VK_ACCESS_2_NONE,
    .DstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    .DstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
    .OldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    .NewLayout = VK_IMAGE_LAYOUT_GENERAL,
};
constexpr image_barrier IMAGE_BARRIER_SWAPCHAIN_TO_PRESENT = {
    .SrcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    .SrcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
    .DstStage = VK_PIPELINE_STAGE_2_NONE,
    .DstAccess = VK_ACCESS_2_NONE,
    .OldLayout = VK_IMAGE_LAYOUT_GENERAL,
    .NewLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
};

u64 HeapOffset(const gpu_heap *Heap, const void *Gpu, [[maybe_unused]] u64 ByteCount)
{
    assert((umm)Gpu >= (umm)Heap->Range.Gpu);
    const u64 Offset = (umm)Gpu - (umm)Heap->Range.Gpu;
    assert(Offset % 4 == 0);
    assert(Offset + ByteCount <= Heap->Range.Count);
    return Offset;
}

device *AbortDeviceInit(device *Device)
{
    delete Device;
    return nullptr;
}

template<typename T>
T LoadInstanceProc(const vkb::Instance &Instance, const char *Name)
{
    return reinterpret_cast<T>(Instance.fp_vkGetInstanceProcAddr(Instance.instance, Name));
}

template<typename T>
T LoadDeviceProc(const vkb::Device &Device, const char *Name)
{
    return reinterpret_cast<T>(Device.fp_vkGetDeviceProcAddr(Device.device, Name));
}

VkFormat ToVk(format Format)
{
    switch(Format)
    {
        case format::FORMAT_RGBA8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
        case format::FORMAT_RGBA8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
        case format::FORMAT_BGRA8_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
        case format::FORMAT_BGRA8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
        case format::FORMAT_RGBA16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
        case format::FORMAT_D32_FLOAT: return VK_FORMAT_D32_SFLOAT;
        case format::FORMAT_UNDEFINED: return VK_FORMAT_UNDEFINED;
    }
    assert(!"leis: unsupported pixel format");
    return VK_FORMAT_UNDEFINED;
}

VkImageUsageFlags ToVk(texture_usage Usage)
{
    VkImageUsageFlags Flags = 0;
    if(HasFlag(Usage, texture_usage::TEXTURE_USAGE_SAMPLED)) Flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    if(HasFlag(Usage, texture_usage::TEXTURE_USAGE_TRANSFER_DST)) Flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if(HasFlag(Usage, texture_usage::TEXTURE_USAGE_COLOR_TARGET)) Flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if(HasFlag(Usage, texture_usage::TEXTURE_USAGE_DEPTH_TARGET)) Flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    return Flags;
}

VkFilter ToVk(filter Filter)
{
    switch(Filter)
    {
        case filter::FILTER_NEAREST: return VK_FILTER_NEAREST;
        case filter::FILTER_LINEAR: return VK_FILTER_LINEAR;
    }
    assert(!"leis: unsupported filter");
    return VK_FILTER_MAX_ENUM;
}

VkSamplerMipmapMode ToVkMipmapMode(filter Filter)
{
    switch(Filter)
    {
        case filter::FILTER_NEAREST: return VK_SAMPLER_MIPMAP_MODE_NEAREST;
        case filter::FILTER_LINEAR: return VK_SAMPLER_MIPMAP_MODE_LINEAR;
    }
    assert(!"leis: unsupported filter");
    return VK_SAMPLER_MIPMAP_MODE_MAX_ENUM;
}

VkPipelineColorBlendAttachmentState ToVk(blend_mode Mode)
{
    const VkColorComponentFlags WriteAll = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    switch(Mode)
    {
        case blend_mode::BLEND_MODE_OPAQUE:
            return {
                .blendEnable = VK_FALSE,
                .colorWriteMask = WriteAll,
            };
        case blend_mode::BLEND_MODE_ALPHA:
            return {
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = WriteAll,
            };
        case blend_mode::BLEND_MODE_ADDITIVE:
            return {
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = WriteAll,
            };
    }
    assert(!"leis: unsupported blend_mode");
    return {};
}

VkSamplerAddressMode ToVk(address_mode AddressMode)
{
    switch(AddressMode)
    {
        case address_mode::ADDRESS_MODE_REPEAT: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        case address_mode::ADDRESS_MODE_CLAMP_TO_EDGE: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    }
    assert(!"leis: unsupported address mode");
    return VK_SAMPLER_ADDRESS_MODE_MAX_ENUM;
}

VkAttachmentLoadOp ToVk(load_op Op)
{
    switch(Op)
    {
        case load_op::LOAD_OP_LOAD: return VK_ATTACHMENT_LOAD_OP_LOAD;
        case load_op::LOAD_OP_CLEAR: return VK_ATTACHMENT_LOAD_OP_CLEAR;
        case load_op::LOAD_OP_DONT_CARE: return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    }
    assert(!"leis: unsupported load op");
    return VK_ATTACHMENT_LOAD_OP_MAX_ENUM;
}

VkAttachmentStoreOp ToVk(store_op Op)
{
    switch(Op)
    {
        case store_op::STORE_OP_STORE: return VK_ATTACHMENT_STORE_OP_STORE;
        case store_op::STORE_OP_DONT_CARE: return VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }
    assert(!"leis: unsupported store op");
    return VK_ATTACHMENT_STORE_OP_MAX_ENUM;
}

format FromVk(VkFormat Format)
{
    switch(Format)
    {
        case VK_FORMAT_R8G8B8A8_UNORM: return format::FORMAT_RGBA8_UNORM;
        case VK_FORMAT_R8G8B8A8_SRGB: return format::FORMAT_RGBA8_SRGB;
        case VK_FORMAT_B8G8R8A8_UNORM: return format::FORMAT_BGRA8_UNORM;
        case VK_FORMAT_B8G8R8A8_SRGB: return format::FORMAT_BGRA8_SRGB;
        case VK_FORMAT_R16G16B16A16_SFLOAT: return format::FORMAT_RGBA16_FLOAT;
        case VK_FORMAT_D32_SFLOAT: return format::FORMAT_D32_FLOAT;
        case VK_FORMAT_UNDEFINED: return format::FORMAT_UNDEFINED;
        default: break;
    }
    assert(!"leis: unsupported pixel format");
    return format::FORMAT_UNDEFINED;
}

const char *ToString(VkResult Result)
{
    switch(Result)
    {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
        case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
        case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
        case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
        case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
        case VK_ERROR_INVALID_SHADER_NV: return "VK_ERROR_INVALID_SHADER_NV";
        case VK_PIPELINE_COMPILE_REQUIRED: return "VK_PIPELINE_COMPILE_REQUIRED";
        default: return "unknown VkResult";
    }
}

void AssertVK(VkResult Result)
{
    if(Result != VK_SUCCESS) fprintf(stderr, "leis: unexpected Vulkan failure: %s\n", ToString(Result));
    assert(Result == VK_SUCCESS);
}

#if !defined(NDEBUG)
VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT Severity, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT *CallbackData, void *)
{
    if(Severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT && CallbackData && CallbackData->pMessage)
        fprintf(stderr, "leis Validation: %s\n", CallbackData->pMessage);
    return VK_FALSE;
}
#endif

// VkShaderModule CreateShaderModule(const device *Device, const std::vector<u32> &Code)
// {
//     if(Code.empty()) return VK_NULL_HANDLE;
//     const vkb::DispatchTable &Fn = Device->DispatchTable;
//     const VkShaderModuleCreateInfo Info = {
//         .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
//         .codeSize = Code.size() * sizeof(u32),
//         .pCode = Code.data(),
//     };
//     VkShaderModule Module = VK_NULL_HANDLE;
//     if(const VkResult Ret = Fn.createShaderModule(&Info, nullptr, &Module); Ret != VK_SUCCESS)
//     {
//         fprintf(stderr, "leis: CreateShaderModule: createShaderModule failed: %s\n", ToString(Ret));
//         return VK_NULL_HANDLE;
//     }
//     return Module;
// }

u32 FindMemoryType(const device *Device, u32 TypeBits, VkMemoryPropertyFlags Required, VkMemoryPropertyFlags Preferred)
{
    const VkPhysicalDeviceMemoryProperties &Properties = Device->PhysicalDevice.memory_properties;
    for(u32 Index = 0; Index < Properties.memoryTypeCount; ++Index)
    {
        if((TypeBits & (1u << Index)) == 0) continue;
        const VkMemoryPropertyFlags Flags = Properties.memoryTypes[Index].propertyFlags;
        if((Flags & Required) == Required && ((Flags & Preferred) == Preferred)) return Index;
    }
    return ~0u;
}

// pso *BuildComputePipeline(device *Device, VkShaderModule ComputeModule)
// {
//     const vkb::DispatchTable &Fn = Device->DispatchTable;
//     const VkPipelineShaderStageCreateInfo ShaderStageInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
//         .stage = VK_SHADER_STAGE_COMPUTE_BIT,
//         .module = ComputeModule,
//         .pName = "CompMain",
//     };
//
//     const VkComputePipelineCreateInfo PipelineInfo = {
//         .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
//         .stage = ShaderStageInfo,
//         .layout = Device->PipelineLayout,
//     };
//     VkPipeline Pipeline = VK_NULL_HANDLE;
//     if(const VkResult Ret = Fn.createComputePipelines(VK_NULL_HANDLE, 1, &PipelineInfo, nullptr, &Pipeline); Ret != VK_SUCCESS)
//     {
//         fprintf(stderr, "leis: BuildComputePipeline: createComputePipelines failed: %s\n", ToString(Ret));
//         return nullptr;
//     }
//     return new pso{.State = Device, .Handle = Pipeline, .BindPoint = VK_PIPELINE_BIND_POINT_COMPUTE};
// }

// pso *BuildGraphicsPipeline(device *Device, const graphics_pso_desc *Desc, VkShaderModule VertexModule, VkShaderModule FragmentModule)
// {
//     assert(!Desc->EnableDepthTest || Desc->DepthFormat != format::FORMAT_UNDEFINED);
//     assert(Desc->ColorCount <= MAX_COLOR_ATTACHMENTS);
//     const vkb::DispatchTable &Fn = Device->DispatchTable;
//     const VkPipelineShaderStageCreateInfo ShaderStagesInfo[2] = {
//         {
//             .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
//             .stage = VK_SHADER_STAGE_VERTEX_BIT,
//             .module = VertexModule,
//             .pName = "VertMain",
//         },
//         {
//             .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
//             .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
//             .module = FragmentModule,
//             .pName = "FragMain",
//         },
//     };
//
//     const VkPipelineVertexInputStateCreateInfo VertexInputInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
//     };
//
//     const VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
//         .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
//         .primitiveRestartEnable = VK_FALSE,
//     };
//
//     const VkPipelineViewportStateCreateInfo ViewportInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
//         .viewportCount = 1,
//         .pViewports = nullptr,
//         .scissorCount = 1,
//         .pScissors = nullptr,
//     };
//
//     const VkPipelineRasterizationStateCreateInfo RasterizationInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
//         .rasterizerDiscardEnable = VK_FALSE,
//         .polygonMode = VK_POLYGON_MODE_FILL,
//         .cullMode = VK_CULL_MODE_BACK_BIT,
//         .frontFace = VK_FRONT_FACE_CLOCKWISE,
//         .depthBiasEnable = VK_FALSE,
//         .lineWidth = 1.0f,
//     };
//
//     const VkPipelineDepthStencilStateCreateInfo DepthStencilInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
//         .depthTestEnable = Desc->EnableDepthTest ? VK_TRUE : VK_FALSE,
//         .depthWriteEnable = Desc->EnableDepthTest ? VK_TRUE : VK_FALSE,
//         .depthCompareOp = Desc->EnableDepthTest ? VK_COMPARE_OP_LESS : VK_COMPARE_OP_NEVER,
//     };
//
//     const VkPipelineMultisampleStateCreateInfo MultisamplingInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
//         .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
//         .sampleShadingEnable = VK_FALSE,
//     };
//
//     VkFormat ColorFormats[MAX_COLOR_ATTACHMENTS];
//     VkPipelineColorBlendAttachmentState BlendStates[MAX_COLOR_ATTACHMENTS];
//     for(u32 Index = 0; Index < Desc->ColorCount; ++Index)
//     {
//         assert(Desc->ColorFormats[Index] != format::FORMAT_UNDEFINED);
//         ColorFormats[Index] = ToVk(Desc->ColorFormats[Index]);
//         BlendStates[Index] = ToVk(Desc->BlendMode);
//     }
//
//     const VkPipelineColorBlendStateCreateInfo ColorBlendingInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
//         .logicOpEnable = VK_FALSE,
//         .logicOp = VK_LOGIC_OP_COPY,
//         .attachmentCount = Desc->ColorCount,
//         .pAttachments = BlendStates,
//         .blendConstants = {0.0f, 0.0f, 0.0f, 0.0f},
//     };
//
//     const VkDynamicState DynamicStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
//     const VkPipelineDynamicStateCreateInfo DynamicInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
//         .dynamicStateCount = std::size(DynamicStates),
//         .pDynamicStates = DynamicStates,
//     };
//
//     const VkPipelineRenderingCreateInfo PipelineRenderingInfo = {
//         .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
//         .colorAttachmentCount = Desc->ColorCount,
//         .pColorAttachmentFormats = ColorFormats,
//         .depthAttachmentFormat = ToVk(Desc->DepthFormat),
//     };
//
//     const VkGraphicsPipelineCreateInfo PipelineInfo = {
//         .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
//         .pNext = &PipelineRenderingInfo,
//         .stageCount = 2,
//         .pStages = ShaderStagesInfo,
//         .pVertexInputState = &VertexInputInfo,
//         .pInputAssemblyState = &InputAssemblyInfo,
//         .pViewportState = &ViewportInfo,
//         .pRasterizationState = &RasterizationInfo,
//         .pMultisampleState = &MultisamplingInfo,
//         .pDepthStencilState = &DepthStencilInfo,
//         .pColorBlendState = &ColorBlendingInfo,
//         .pDynamicState = &DynamicInfo,
//         .layout = Device->PipelineLayout,
//         .renderPass = VK_NULL_HANDLE,
//         .subpass = 0,
//     };
//
//     VkPipeline Pipeline = VK_NULL_HANDLE;
//     if(const VkResult Ret = Fn.createGraphicsPipelines(VK_NULL_HANDLE, 1, &PipelineInfo, nullptr, &Pipeline); Ret != VK_SUCCESS)
//     {
//         fprintf(stderr, "leis: BuildGraphicsPipeline: createGraphicsPipelines failed: %s\n", ToString(Ret));
//         return nullptr;
//     }
//     return new pso{.State = Device, .Handle = Pipeline, .BindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS};
// } // namespace

bool AllocateAndBindImage(const device *Device, VkImage Image, VkMemoryPropertyFlags Required, VkDeviceMemory *OutMemory)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    VkMemoryRequirements Requirements = {};
    Fn.getImageMemoryRequirements(Image, &Requirements);
    const u32 MemoryType = FindMemoryType(Device, Requirements.memoryTypeBits, Required, 0);
    if(MemoryType == ~0u)
    {
        fprintf(stderr, "leis: AllocateAndBindImage: FindMemoryType failed: no suitable memory type\n");
        return false;
    }
    const VkMemoryAllocateInfo AllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = Requirements.size,
        .memoryTypeIndex = MemoryType,
    };
    if(const VkResult Ret = Fn.allocateMemory(&AllocateInfo, nullptr, OutMemory); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: AllocateAndBindImage: allocateMemory failed: %s\n", ToString(Ret));
        return false;
    }
    if(const VkResult Ret = Fn.bindImageMemory(Image, *OutMemory, 0); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: AllocateAndBindImage: bindImageMemory failed: %s\n", ToString(Ret));
        return false;
    }
    return true;
}

VkImageAspectFlags AspectOf(format Format)
{
    switch(Format)
    {
        case format::FORMAT_D32_FLOAT: return VK_IMAGE_ASPECT_DEPTH_BIT;
        default: return VK_IMAGE_ASPECT_COLOR_BIT;
    }
}

u32 BytesPerPixel(format Format)
{
    switch(Format)
    {
        case format::FORMAT_RGBA8_UNORM: return 4;
        case format::FORMAT_RGBA8_SRGB: return 4;
        case format::FORMAT_BGRA8_SRGB: return 4;
        case format::FORMAT_BGRA8_UNORM: return 4;
        case format::FORMAT_RGBA16_FLOAT: return 8;
        case format::FORMAT_D32_FLOAT: return 4;
        case format::FORMAT_UNDEFINED: return 0;
    }
    assert(!"leis: unsupported pixel format");
    return 0;
}

bool RecreateSwapchain(device *Device, const VkSurfaceCapabilitiesKHR &Capabilities)
{
    WaitIdle(Device);
    const bool HasPremul = (Capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR) != 0;
    if(Device->TransparentSwapchain && !HasPremul) fprintf(stderr, "leis: transparent swapchain unsupported, falling back to opaque\n");
    vkb::SwapchainBuilder SwapchainBuilder(Device->LogicalDevice);
    SwapchainBuilder //
        .set_old_swapchain(Device->Swapchain)
        .set_desired_min_image_count(Device->PresentContextCount)
        .set_desired_format({.format = ToVk(Device->SwapchainFormat), .colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR})
        .set_composite_alpha_flags(Device->TransparentSwapchain && HasPremul ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
        .set_image_usage_flags(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
        .set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR);
    auto SwapchainRet = SwapchainBuilder.build();
    if(!SwapchainRet.has_value())
    {
        fprintf(stderr, "leis: RecreateSwapchain: SwapchainBuilder failed: %s\n", SwapchainRet.error().message().c_str());
        return false;
    }

    Device->Swapchain.destroy_image_views(Device->SwapchainViews);
    vkb::destroy_swapchain(Device->Swapchain);

    Device->Swapchain = SwapchainRet.value();
    Device->SwapchainRecreate = false;
    Device->SwapchainFormat = FromVk(Device->Swapchain.image_format);

    auto ImagesRet = Device->Swapchain.get_images();
    if(!ImagesRet.has_value())
    {
        fprintf(stderr, "leis: RecreateSwapchain: get_images failed: %s\n", ImagesRet.error().message().c_str());
        return false;
    }
    Device->SwapchainImages = ImagesRet.value();

    auto ViewsRet = Device->Swapchain.get_image_views();
    if(!ViewsRet.has_value())
    {
        fprintf(stderr, "leis: RecreateSwapchain: get_image_views failed: %s\n", ViewsRet.error().message().c_str());
        return false;
    }
    Device->SwapchainViews = ViewsRet.value();
    return true;
}

void TransitionImage(command_buffer *Commands, VkImage Image, VkImageAspectFlags Aspect, const image_barrier &Desc)
{
    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const VkImageMemoryBarrier2 ImageBarrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = Desc.SrcStage,
        .srcAccessMask = Desc.SrcAccess,
        .dstStageMask = Desc.DstStage,
        .dstAccessMask = Desc.DstAccess,
        .oldLayout = Desc.OldLayout,
        .newLayout = Desc.NewLayout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = Image,
        .subresourceRange =
            {
                .aspectMask = Aspect,
                .levelCount = VK_REMAINING_MIP_LEVELS,
                .layerCount = VK_REMAINING_ARRAY_LAYERS,
            },
    };
    const VkDependencyInfo DependencyInfo = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &ImageBarrier,
    };
    Fn.cmdPipelineBarrier2(Commands->Handle, &DependencyInfo);
}

bool CreateBackingBuffer(const device *Device, VkDeviceSize Size, VkBufferUsageFlags Usage, backing_buffer &Out)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    Out = {};
    const VkBufferCreateInfo BufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = Size,
        .usage = Usage,
    };
    if(const VkResult Ret = Fn.createBuffer(&BufferInfo, nullptr, &Out.Handle); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBackingBuffer: createBuffer failed: %s\n", ToString(Ret));
        return false;
    }
    VkMemoryRequirements Requirements = {};
    Fn.getBufferMemoryRequirements(Out.Handle, &Requirements);

    const VkMemoryAllocateFlagsInfo FlagsInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,
        .flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT,
    };
    const VkMemoryAllocateInfo AllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = &FlagsInfo,
        .allocationSize = Requirements.size,
        .memoryTypeIndex = Device->HeapMemoryType,
    };
    if(const VkResult Ret = Fn.allocateMemory(&AllocateInfo, nullptr, &Out.DeviceMemory); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBackingBuffer: allocateMemory failed: %s\n", ToString(Ret));
        return false;
    }
    if(const VkResult Ret = Fn.bindBufferMemory(Out.Handle, Out.DeviceMemory, 0); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBackingBuffer: bindBufferMemory failed: %s\n", ToString(Ret));
        return false;
    }
    if(const VkResult Ret = Fn.mapMemory(Out.DeviceMemory, 0, VK_WHOLE_SIZE, 0, &Out.Mapped); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBackingBuffer: mapMemory failed: %s\n", ToString(Ret));
        return false;
    }

    const VkBufferDeviceAddressInfo AddressInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = Out.Handle,
    };
    Out.Address = Fn.getBufferDeviceAddress(&AddressInfo);
    return true;
}

VkDescriptorSetLayout CreateBindlessSetLayout(const device *Device, VkDescriptorType Type, u32 Count)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const VkDescriptorBindingFlags Flags = VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    const VkDescriptorSetLayoutBinding Binding = {
        .binding = 0,
        .descriptorType = Type,
        .descriptorCount = Count,
        .stageFlags = VK_SHADER_STAGE_ALL,
    };
    const VkDescriptorSetLayoutBindingFlagsCreateInfo BindingInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
        .bindingCount = 1,
        .pBindingFlags = &Flags,
    };
    const VkDescriptorSetLayoutCreateInfo SetInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = &BindingInfo,
        .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
        .bindingCount = 1,
        .pBindings = &Binding,
    };
    VkDescriptorSetLayout SetLayout = VK_NULL_HANDLE;
    if(const VkResult Ret = Fn.createDescriptorSetLayout(&SetInfo, nullptr, &SetLayout); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBindlessSetLayout: createDescriptorSetLayout failed: %s\n", ToString(Ret));
        return VK_NULL_HANDLE;
    }
    return SetLayout;
}

bool CreateBindlessPoolAndSet(
    const device *Device, VkDescriptorType Type, u32 Count, VkDescriptorSetLayout Layout, VkDescriptorPool *OutPool, VkDescriptorSet *OutSet)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const VkDescriptorPoolSize PoolSize = {.type = Type, .descriptorCount = Count};
    const VkDescriptorPoolCreateInfo PoolInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &PoolSize,
    };
    if(const VkResult Ret = Fn.createDescriptorPool(&PoolInfo, nullptr, OutPool); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBindlessPoolAndSet: createDescriptorPool failed: %s\n", ToString(Ret));
        return false;
    }
    const VkDescriptorSetAllocateInfo AllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = *OutPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &Layout,
    };
    if(const VkResult Ret = Fn.allocateDescriptorSets(&AllocateInfo, OutSet); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateBindlessPoolAndSet: allocateDescriptorSets failed: %s\n", ToString(Ret));
        return false;
    }
    return true;
}

void SubmitCommands(const submit_desc *Desc, VkSemaphore Wait, VkSemaphore Signal)
{
    command_buffer *Commands = Desc->Commands;
    assert(Commands && Commands->Ended && "call EndCommands before Submit");
    assert(Desc->Completion.Semaphore);

    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const timeline_point Completion = Desc->Completion;

    const VkCommandBufferSubmitInfo CmdInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = Commands->Handle,
    };
    VkSemaphoreSubmitInfo WaitInfo = {};
    if(Wait != VK_NULL_HANDLE)
    {
        WaitInfo = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO, .semaphore = Wait, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT};
    }

    u32 SignalCount = 0;
    VkSemaphoreSubmitInfo SignalInfo[2];
    SignalInfo[SignalCount++] = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = Completion.Semaphore->Handle,
        .value = Completion.Value,
        .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
    };
    if(Signal != VK_NULL_HANDLE)
    {
        SignalInfo[SignalCount++] = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = Signal,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        };
    }
    const VkSubmitInfo2 SubmitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .waitSemaphoreInfoCount = Wait == VK_NULL_HANDLE ? 0u : 1u,
        .pWaitSemaphoreInfos = Wait == VK_NULL_HANDLE ? nullptr : &WaitInfo,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &CmdInfo,
        .signalSemaphoreInfoCount = SignalCount,
        .pSignalSemaphoreInfos = SignalInfo,
    };
    AssertVK(Fn.queueSubmit2(Device->Queue, 1, &SubmitInfo, VK_NULL_HANDLE));
}

void PushRoot(const command_buffer *Commands, const void *Root, u32 RootSize)
{
    if(RootSize == 0) return;
    assert(Root && RootSize % 4 == 0 && RootSize <= MAX_ROOT_SIZE);
    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    Fn.cmdPushConstants(Commands->Handle, Device->PipelineLayout, VK_SHADER_STAGE_ALL, 0, RootSize, Root);
}

} // namespace

device::~device()
{
    if(LogicalDevice.device != VK_NULL_HANDLE)
    {
        WaitIdle(this);
        const vkb::DispatchTable &Fn = DispatchTable;
        Fn.destroyPipelineLayout(PipelineLayout, nullptr);
        Fn.destroyDescriptorSetLayout(TextureDescriptorSetLayout, nullptr);
        Fn.destroyDescriptorSetLayout(SamplerDescriptorSetLayout, nullptr);
        for(u32 Index = 0; Index < PresentContextCount; ++Index)
        {
            const present_context &Ctx = PresentContexts[Index];
            Fn.destroySemaphore(Ctx.Acquired, nullptr);
            Fn.destroySemaphore(Ctx.Rendered, nullptr);
            Fn.destroyFence(Ctx.Presented, nullptr);
        }
        Swapchain.destroy_image_views(SwapchainViews);
        vkb::destroy_swapchain(Swapchain);
        vkb::destroy_device(LogicalDevice);
    }
    if(Instance.instance != VK_NULL_HANDLE)
    {
        if(Surface != VK_NULL_HANDLE) vkb::destroy_surface(Instance, Surface);
        vkb::destroy_instance(Instance);
    }
}

device *InitDevice(const device_desc *Desc)
{
    assert(Desc->DesiredSwapchainImageCount > 0 && Desc->DesiredSwapchainImageCount <= MAX_SWAPCHAIN_IMAGE);

    device *Device = new device{};
    Device->SwapchainFormat = Desc->DesiredSwapchainFormat;
    Device->PresentContextCount = Desc->DesiredSwapchainImageCount;
    Device->TransparentSwapchain = Desc->TransparentSwapchain;

    auto SystemInfo = vkb::SystemInfo::get_system_info();
    if(!SystemInfo.has_value())
    {
        fprintf(stderr, "leis: InitDevice: get_system_info failed: %s\n", SystemInfo.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    vkb::InstanceBuilder InstanceBuilder;
    InstanceBuilder //
        .set_app_name(Desc->ApplicationName)
        .set_app_version(1, 0)
        .set_engine_name("LeisEngine")
        .set_engine_version(0, 1, 2)
        .enable_extension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
        .enable_extension(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME)
        .enable_extension(VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME)
        .require_api_version(1, 4, 0);
#if !defined(NDEBUG)
    if(Desc->EnableValidation) InstanceBuilder.request_validation_layers().set_debug_callback(DebugCallback);
#else
    if(Desc->EnableValidation) InstanceBuilder.request_validation_layers();
#endif
    auto InstanceRet = InstanceBuilder.build();
    if(!InstanceRet.has_value())
    {
        fprintf(stderr, "leis: InitDevice: InstanceBuilder failed: %s\n", InstanceRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }
    Device->Instance = InstanceRet.value();
    Device->InstanceDispatchTable = Device->Instance.make_table();

    const auto CreateWin32Surface = LoadInstanceProc<PFN_vkCreateWin32SurfaceKHR>(Device->Instance, "vkCreateWin32SurfaceKHR");
    if(!CreateWin32Surface)
    {
        fprintf(stderr, "leis: InitDevice: vkCreateWin32SurfaceKHR not found\n");
        return AbortDeviceInit(Device);
    }
    const VkWin32SurfaceCreateInfoKHR SurfaceInfo = {
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = (HINSTANCE)Desc->Window.Instance,
        .hwnd = (HWND)Desc->Window.Handle,
    };
    if(const VkResult Ret = CreateWin32Surface(Device->Instance.instance, &SurfaceInfo, nullptr, &Device->Surface); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: InitDevice: vkCreateWin32SurfaceKHR failed: %s\n", ToString(Ret));
        return AbortDeviceInit(Device);
    }

    vkb::PhysicalDeviceSelector PhysicalDeviceSelector(Device->Instance);
    PhysicalDeviceSelector //
        .set_minimum_version(1, 3)
        .prefer_gpu_device_type(vkb::PreferredDeviceType::discrete)
        .set_surface(Device->Surface)
        .add_required_extensions(std::size(REQUIRED_DEVICE_EXTENSIONS), REQUIRED_DEVICE_EXTENSIONS)
        .add_required_extension_features(REQUIRED_SWAPCHAIN_MAINTENANCE_1)
        .add_required_extension_features(REQUIRED_SHADER_OBJECT)
        .add_required_extension_features(REQUIRED_EXTENDED_DYNAMIC_STATE3)
        .add_required_extension_features(REQUIRED_VERTEX_INPUT_DYNAMIC_STATE)
        .add_required_extension_features(REQUIRED_DESCRIPTOR_HEAPS)
        .set_required_features_11(REQUIRED_FEATURES_11)
        .set_required_features_12(REQUIRED_FEATURES_12)
        .set_required_features_13(REQUIRED_FEATURES_13);
    auto PhysicalDeviceRet = PhysicalDeviceSelector.select();
    if(!PhysicalDeviceRet.has_value())
    {
        fprintf(stderr, "leis: InitDevice: PhysicalDeviceSelector failed: %s\n", PhysicalDeviceRet.error().message().c_str());
        if(PhysicalDeviceRet.error() == vkb::PhysicalDeviceError::no_suitable_device)
        {
            const auto &DetailedReasons = PhysicalDeviceRet.detailed_failure_reasons();
            for(const std::string &Reason : DetailedReasons)
            {
                fprintf(stderr, "leis:   %s\n", Reason.c_str());
            }
        }
        return AbortDeviceInit(Device);
    }
    Device->PhysicalDevice = PhysicalDeviceRet.value();

    const bool UnifiedLayouts = Device->PhysicalDevice.enable_extension_if_present(VK_KHR_UNIFIED_IMAGE_LAYOUTS_EXTENSION_NAME) &&
        Device->PhysicalDevice.enable_extension_features_if_present(DESIRED_UNIFIED_IMAGE_LAYOUTS);
    fprintf(stderr, "leis: unified image layouts %s\n", UnifiedLayouts ? "on" : "off");

    VkPhysicalDeviceDescriptorHeapPropertiesEXT HeapProperties = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT,
    };
    VkPhysicalDeviceShaderObjectPropertiesEXT ShaderObjectProperties = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
        .pNext = &HeapProperties,
    };
    VkPhysicalDeviceProperties2 Properties = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &ShaderObjectProperties,
    };
    const vkb::InstanceDispatchTable &InstFn = Device->InstanceDispatchTable;
    VkPhysicalDevice PhysicalDevice = Device->PhysicalDevice.physical_device;
    InstFn.getPhysicalDeviceProperties2(PhysicalDevice, &Properties);
    Device->HeapProperties = {
        .ResourceHeapAlignment = HeapProperties.resourceHeapAlignment,
        .ResourceHeapMinReservedRange = HeapProperties.minResourceHeapReservedRange,
        .SamplerHeapAlignment = HeapProperties.samplerHeapAlignment,
        .SamplerHeapMinReservedRange = HeapProperties.minSamplerHeapReservedRange,
        .SampledImageSize = InstFn.getPhysicalDeviceDescriptorSizeEXT(PhysicalDevice, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
        .SamplerSize = InstFn.getPhysicalDeviceDescriptorSizeEXT(PhysicalDevice, VK_DESCRIPTOR_TYPE_SAMPLER),
        .UniformBufferSize = InstFn.getPhysicalDeviceDescriptorSizeEXT(PhysicalDevice, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
        .StorageBufferSize = InstFn.getPhysicalDeviceDescriptorSizeEXT(PhysicalDevice, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
        .ImageDescriptorAlignment = HeapProperties.imageDescriptorAlignment,
        .BufferDescriptorAlignment = HeapProperties.bufferDescriptorAlignment,
        .SamplerDescriptorAlignment = HeapProperties.samplerDescriptorAlignment,
        .MaxPushDataSize = HeapProperties.maxPushDataSize,
    };

    vkb::DeviceBuilder DeviceBuilder(Device->PhysicalDevice);
    auto DeviceRet = DeviceBuilder.build();
    if(!DeviceRet.has_value())
    {
        fprintf(stderr, "leis: InitDevice: DeviceBuilder failed: %s\n", DeviceRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }
    Device->LogicalDevice = DeviceRet.value();
    Device->DispatchTable = Device->LogicalDevice.make_table();
    const vkb::DispatchTable &Fn = Device->DispatchTable;

    auto QueueRet = Device->LogicalDevice.get_queue_and_index(vkb::QueueType::graphics);
    if(!QueueRet.has_value())
    {
        fprintf(stderr, "leis: InitDevice: get_queue_and_index failed: %s\n", QueueRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }
    Device->Queue = QueueRet->first;
    Device->QueueFamily = QueueRet->second;

    const VkBufferCreateInfo BufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = 1,
        .usage = UNIVERSAL_BUFFER_USAGE,
    };
    const VkDeviceBufferMemoryRequirements RequirementsInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_BUFFER_MEMORY_REQUIREMENTS,
        .pCreateInfo = &BufferInfo,
    };
    VkMemoryRequirements2 Requirements = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
    Fn.getDeviceBufferMemoryRequirements(&RequirementsInfo, &Requirements);

    const VkMemoryRequirements &Ordinary = Requirements.memoryRequirements;
    u32 MemoryType = FindMemoryType(Device, Ordinary.memoryTypeBits, CPU_VISIBLE_REQUIRED, CPU_VISIBLE_PREFERRED);
    if(MemoryType == ~0u)
    {
        MemoryType = FindMemoryType(Device, Ordinary.memoryTypeBits, CPU_VISIBLE_REQUIRED, 0);
        if(MemoryType == ~0u)
        {
            fprintf(stderr, "leis: InitDevice: FindMemoryType failed: no CPU-visible memory type\n");
            return AbortDeviceInit(Device);
        }
    }
    Device->HeapMemoryType = MemoryType;

    VkSurfaceCapabilitiesKHR Capabilities = {};
    if(const VkResult Ret =
            Device->InstanceDispatchTable.getPhysicalDeviceSurfaceCapabilitiesKHR(Device->PhysicalDevice.physical_device, Device->Surface, &Capabilities);
        Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: InitDevice: getPhysicalDeviceSurfaceCapabilitiesKHR failed: %s\n", ToString(Ret));
        return AbortDeviceInit(Device);
    }
    if(!RecreateSwapchain(Device, Capabilities)) return AbortDeviceInit(Device);

    const VkSemaphoreCreateInfo SemaphoreInfo = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    const VkFenceCreateInfo FenceInfo = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    for(u32 Index = 0; Index < Device->PresentContextCount; ++Index)
    {
        present_context &Ctx = Device->PresentContexts[Index];
        if(const VkResult Ret = Fn.createSemaphore(&SemaphoreInfo, nullptr, &Ctx.Acquired); Ret != VK_SUCCESS)
        {
            fprintf(stderr, "leis: InitDevice: createSemaphore failed: %s\n", ToString(Ret));
            return AbortDeviceInit(Device);
        }
        if(const VkResult Ret = Fn.createSemaphore(&SemaphoreInfo, nullptr, &Ctx.Rendered); Ret != VK_SUCCESS)
        {
            fprintf(stderr, "leis: InitDevice: createSemaphore failed: %s\n", ToString(Ret));
            return AbortDeviceInit(Device);
        }
        if(const VkResult Ret = Fn.createFence(&FenceInfo, nullptr, &Ctx.Presented); Ret != VK_SUCCESS)
        {
            fprintf(stderr, "leis: InitDevice: createFence failed: %s\n", ToString(Ret));
            return AbortDeviceInit(Device);
        }
    }

    Device->TextureDescriptorSetLayout = CreateBindlessSetLayout(Device, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, MAX_TEXTURE_DESCRIPTORS);
    Device->SamplerDescriptorSetLayout = CreateBindlessSetLayout(Device, VK_DESCRIPTOR_TYPE_SAMPLER, MAX_SAMPLER_DESCRIPTORS);
    if(Device->TextureDescriptorSetLayout == VK_NULL_HANDLE || Device->SamplerDescriptorSetLayout == VK_NULL_HANDLE) return AbortDeviceInit(Device);

    const VkPushConstantRange RootRange = {.stageFlags = VK_SHADER_STAGE_ALL, .offset = 0, .size = MAX_ROOT_SIZE};
    VkDescriptorSetLayout SetLayouts[2] = {};
    SetLayouts[TEXTURE_SET] = Device->TextureDescriptorSetLayout;
    SetLayouts[SAMPLER_SET] = Device->SamplerDescriptorSetLayout;
    const VkPipelineLayoutCreateInfo LayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = std::size(SetLayouts),
        .pSetLayouts = SetLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &RootRange,
    };
    if(const VkResult Ret = Fn.createPipelineLayout(&LayoutInfo, nullptr, &Device->PipelineLayout); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: InitDevice: createPipelineLayout failed: %s\n", ToString(Ret));
        return AbortDeviceInit(Device);
    }

    return Device;
}

void DestroyDevice(device *Device) { delete Device; }

void WaitIdle(device *Device)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    AssertVK(Fn.deviceWaitIdle());
    for(u32 Index = 0; Index < Device->PresentContextCount; ++Index)
    {
        present_context &Ctx = Device->PresentContexts[Index];
        if(Ctx.PresentPending)
        {
            AssertVK(Fn.waitForFences(1, &Ctx.Presented, VK_TRUE, ~0ull));
            Ctx.PresentPending = false;
        }
    }
}

void GetSwapchainExtent(const device *Device, int *Width, int *Height)
{
    *Width = (int)Device->Swapchain.extent.width;
    *Height = (int)Device->Swapchain.extent.height;
}

format GetSwapchainFormat(const device *Device) { return Device->SwapchainFormat; }

command_pool *CreateCommandPool(device *Device)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    command_pool *Pool = new command_pool{.State = Device};
    const VkCommandPoolCreateInfo PoolInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        .queueFamilyIndex = Device->QueueFamily,
    };
    if(const VkResult Ret = Fn.createCommandPool(&PoolInfo, nullptr, &Pool->Handle); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateCommandPool: createCommandPool failed: %s\n", ToString(Ret));
        DestroyCommandPool(Pool);
        return nullptr;
    }
    return Pool;
}

void DestroyCommandPool(command_pool *Pool)
{
    if(!Pool) return;
    const vkb::DispatchTable &Fn = Pool->State->DispatchTable;
    while(Pool->First)
    {
        command_buffer *Commands = Pool->First;
        assert(!Commands->Presents && "present acquired image before destroying its pool");
        Pool->First = Commands->Next;
        delete Commands;
    }
    Fn.destroyCommandPool(Pool->Handle, nullptr);
    delete Pool;
}

void ResetCommandPool(command_pool *Pool)
{
    assert(Pool && Pool->State && Pool->Handle);
    const vkb::DispatchTable &Fn = Pool->State->DispatchTable;
    for(const command_buffer *Commands = Pool->First; Commands; Commands = Commands->Next)
    {
        assert(!Commands->Presents && "present acquired image before resetting its pool");
    }
    AssertVK(Fn.resetCommandPool(Pool->Handle, 0));
    Pool->NextBuffer = Pool->First;
}

timeline_semaphore *CreateTimelineSemaphore(device *Device, u64 InitialValue)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    timeline_semaphore *Semaphore = new timeline_semaphore{.State = Device};
    const VkSemaphoreTypeCreateInfo TypeInfo = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO_KHR,
        .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
        .initialValue = InitialValue,
    };
    const VkSemaphoreCreateInfo Info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = &TypeInfo,
    };
    if(const VkResult Ret = Fn.createSemaphore(&Info, nullptr, &Semaphore->Handle); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateTimelineSemaphore: createSemaphore failed: %s\n", ToString(Ret));
        DestroyTimelineSemaphore(Semaphore);
        return nullptr;
    }
    return Semaphore;
}

void DestroyTimelineSemaphore(timeline_semaphore *Semaphore)
{
    if(!Semaphore) return;
    const vkb::DispatchTable &Fn = Semaphore->State->DispatchTable;
    Fn.destroySemaphore(Semaphore->Handle, nullptr);
    delete Semaphore;
}

u64 TimelineCompletedValue(const timeline_semaphore *Semaphore)
{
    assert(Semaphore && Semaphore->State && Semaphore->Handle);
    const vkb::DispatchTable &Fn = Semaphore->State->DispatchTable;
    u64 Value = 0;
    AssertVK(Fn.getSemaphoreCounterValue(Semaphore->Handle, &Value));
    return Value;
}

void WaitTimeline(timeline_point Point)
{
    const timeline_semaphore *Semaphore = Point.Semaphore;
    assert(Semaphore && Semaphore->State && Semaphore->Handle);
    const vkb::DispatchTable &Fn = Semaphore->State->DispatchTable;

    const VkSemaphoreWaitInfo WaitInfo = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
        .semaphoreCount = 1,
        .pSemaphores = &Semaphore->Handle,
        .pValues = &Point.Value,
    };
    AssertVK(Fn.waitSemaphores(&WaitInfo, ~0ull));
}

pso *CreateGraphicsPSO(device *Device, const graphics_pso_desc *Desc)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;

    const VkPushConstantRange RootRange = {.stageFlags = VK_SHADER_STAGE_ALL, .offset = 0, .size = MAX_ROOT_SIZE};
    VkDescriptorSetLayout SetLayouts[2] = {};
    SetLayouts[TEXTURE_SET] = Device->TextureDescriptorSetLayout;
    SetLayouts[SAMPLER_SET] = Device->SamplerDescriptorSetLayout;

    const VkShaderCreateInfoEXT Infos[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT,
            .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .nextStage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT,
            .codeSize = Desc->VertexSpv.size() * sizeof(u32),
            .pCode = Desc->VertexSpv.data(),
            .pName = "VertMain",
            .setLayoutCount = std::size(SetLayouts),
            .pSetLayouts = SetLayouts,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &RootRange,
        },
        {
            .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT,
            .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT,
            .codeSize = Desc->FragmentSpv.size() * sizeof(u32),
            .pCode = Desc->FragmentSpv.data(),
            .pName = "FragMain",
            .setLayoutCount = std::size(SetLayouts),
            .pSetLayouts = SetLayouts,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &RootRange,
        },
    };

    pso *PSO = new pso{
        .State = Device,
        .Stages = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT},
        .ShaderCount = 2,
        .EnableDepthTest = Desc->EnableDepthTest,
        .DepthFormat = Desc->DepthFormat,
        .BlendMode = Desc->BlendMode,
    };
    if(const VkResult Ret = Fn.createShadersEXT(PSO->ShaderCount, Infos, nullptr, PSO->Shaders); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateGraphicsPSO: createShadersEXT failed: %s\n", ToString(Ret));
        delete PSO;
        return nullptr;
    }
    return PSO;
}

pso *CreateComputePSO(device *Device, const compute_pso_desc *Desc)
{
    const vkb::DispatchTable &Fn = Device->DispatchTable;

    const VkPushConstantRange RootRange = {.stageFlags = VK_SHADER_STAGE_ALL, .offset = 0, .size = MAX_ROOT_SIZE};
    VkDescriptorSetLayout SetLayouts[2] = {};
    SetLayouts[TEXTURE_SET] = Device->TextureDescriptorSetLayout;
    SetLayouts[SAMPLER_SET] = Device->SamplerDescriptorSetLayout;

    const VkShaderCreateInfoEXT Infos[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT,
            .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT,
            .stage = VK_SHADER_STAGE_COMPUTE_BIT,
            .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT,
            .codeSize = Desc->ComputeSpv.size() * sizeof(u32),
            .pCode = Desc->ComputeSpv.data(),
            .pName = "CompMain",
            .setLayoutCount = std::size(SetLayouts),
            .pSetLayouts = SetLayouts,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &RootRange,
        },
    };

    pso *PSO = new pso{.State = Device, .Stages = {VK_SHADER_STAGE_COMPUTE_BIT}, .ShaderCount = 1};
    if(const VkResult Ret = Fn.createShadersEXT(PSO->ShaderCount, Infos, nullptr, PSO->Shaders); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateComputePSO: createShadersEXT failed: %s\n", ToString(Ret));
        delete PSO;
        return nullptr;
    }
    return PSO;
}

void DestroyPSO(pso *PSO)
{
    if(!PSO) return;
    const vkb::DispatchTable &Fn = PSO->State->DispatchTable;
    for(u32 I = 0; I < PSO->ShaderCount; ++I) Fn.destroyShaderEXT(PSO->Shaders[I], nullptr);
    delete PSO;
}

gpu_heap CreateGpuHeap(device *Device, u64 Size)
{
    if(Size == 0) return {};
    gpu_heap Heap = {.Owner = new gpu_heap_owner{.State = Device, .Backing = {}}};
    if(!CreateBackingBuffer(Device, Size, UNIVERSAL_BUFFER_USAGE, Heap.Owner->Backing))
    {
        DestroyGpuHeap(&Heap);
        return {};
    }
    const backing_buffer &BackingBuffer = Heap.Owner->Backing;
    Heap.Range = {.Cpu = (u8 *)BackingBuffer.Mapped, .Gpu = (u8 *)(umm)BackingBuffer.Address, .Count = Size};
    return Heap;
}

void DestroyGpuHeap(gpu_heap *Heap)
{
    if(!Heap->Owner) return;
    const vkb::DispatchTable &Fn = Heap->Owner->State->DispatchTable;
    const backing_buffer &Backing = Heap->Owner->Backing;
    if(Backing.Mapped) Fn.unmapMemory(Backing.DeviceMemory);
    Fn.destroyBuffer(Backing.Handle, nullptr);
    Fn.freeMemory(Backing.DeviceMemory, nullptr);
    delete Heap->Owner;
    *Heap = {};
}

texture *CreateTexture(command_buffer *Commands, const texture_desc *Desc)
{
    assert(Desc->Width > 0 && Desc->Height > 0 && Desc->MipLevels > 0);
    assert(Desc->Format != format::FORMAT_UNDEFINED && Desc->Usage != texture_usage::TEXTURE_USAGE_NONE);

    device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    texture *Texture = new texture{
        .State = Device,
        .Width = Desc->Width,
        .Height = Desc->Height,
        .Format = Desc->Format,
        .MipLevels = Desc->MipLevels,
    };
    const VkImageCreateInfo ImageInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = ToVk(Desc->Format),
        .extent = {.width = Desc->Width, .height = Desc->Height, .depth = 1},
        .mipLevels = Desc->MipLevels,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = ToVk(Desc->Usage),
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    if(const VkResult Ret = Fn.createImage(&ImageInfo, nullptr, &Texture->Image); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateTexture: createImage failed: %s\n", ToString(Ret));
        DestroyTexture(Texture);
        return nullptr;
    }
    if(!AllocateAndBindImage(Device, Texture->Image, GPU_VISIBLE_ONLY, &Texture->Memory))
    {
        DestroyTexture(Texture);
        return nullptr;
    }
    TransitionImage(Commands, Texture->Image, AspectOf(Desc->Format), IMAGE_BARRIER_TEXTURE_INIT);
    const VkImageViewCreateInfo ViewInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = Texture->Image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = ImageInfo.format,
        .subresourceRange = {.aspectMask = AspectOf(Desc->Format), .levelCount = VK_REMAINING_MIP_LEVELS, .layerCount = VK_REMAINING_ARRAY_LAYERS},
    };
    if(const VkResult Ret = Fn.createImageView(&ViewInfo, nullptr, &Texture->View); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: CreateTexture: createImageView failed: %s\n", ToString(Ret));
        DestroyTexture(Texture);
        return nullptr;
    }
    return Texture;
}

void DestroyTexture(texture *Texture)
{
    if(!Texture) return;
    const vkb::DispatchTable &Fn = Texture->State->DispatchTable;
    Fn.destroyImageView(Texture->View, nullptr);
    Fn.destroyImage(Texture->Image, nullptr);
    Fn.freeMemory(Texture->Memory, nullptr);
    delete Texture;
}

texture_descriptor_heap *CreateTextureDescriptorHeap(device *Device, u32 Capacity)
{
    assert(Capacity > 0 && Capacity <= MAX_TEXTURE_DESCRIPTORS);
    texture_descriptor_heap *Heap = new texture_descriptor_heap{.State = Device, .Capacity = Capacity};
    if(!CreateBindlessPoolAndSet(
           Device, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, MAX_TEXTURE_DESCRIPTORS, Device->TextureDescriptorSetLayout, &Heap->Pool, &Heap->Set))
    {
        DestroyTextureDescriptorHeap(Heap);
        return nullptr;
    }
    return Heap;
}

void DestroyTextureDescriptorHeap(texture_descriptor_heap *Heap)
{
    if(!Heap) return;
    const vkb::DispatchTable &Fn = Heap->State->DispatchTable;
    Fn.destroyDescriptorPool(Heap->Pool, nullptr);
    delete Heap;
}

void WriteTextureDescriptor(texture_descriptor_heap *Heap, u32 Index, const texture *Texture)
{
    assert(Index < Heap->Capacity);
    assert(Texture && Texture->View);
    const vkb::DispatchTable &Fn = Heap->State->DispatchTable;
    const VkDescriptorImageInfo ImageInfo = {.imageView = Texture->View, .imageLayout = VK_IMAGE_LAYOUT_GENERAL};
    const VkWriteDescriptorSet Write = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = Heap->Set,
        .dstArrayElement = Index,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
        .pImageInfo = &ImageInfo,
    };
    Fn.updateDescriptorSets(1, &Write, 0, nullptr);
}

sampler_descriptor_heap *CreateSamplerDescriptorHeap(device *Device, u32 Capacity)
{
    assert(Capacity > 0 && Capacity <= MAX_SAMPLER_DESCRIPTORS);
    sampler_descriptor_heap *Heap = new sampler_descriptor_heap{.State = Device, .Capacity = Capacity};
    if(!CreateBindlessPoolAndSet(Device, VK_DESCRIPTOR_TYPE_SAMPLER, MAX_SAMPLER_DESCRIPTORS, Device->SamplerDescriptorSetLayout, &Heap->Pool, &Heap->Set))
    {
        DestroySamplerDescriptorHeap(Heap);
        return nullptr;
    }
    return Heap;
}

void DestroySamplerDescriptorHeap(sampler_descriptor_heap *Heap)
{
    if(!Heap) return;
    const vkb::DispatchTable &Fn = Heap->State->DispatchTable;
    Fn.destroyDescriptorPool(Heap->Pool, nullptr);
    for(u32 Index = 0; Index < MAX_SAMPLER_DESCRIPTORS; ++Index)
    {
        Fn.destroySampler(Heap->Samplers[Index], nullptr);
    }
    delete Heap;
}

void WriteSamplerDescriptor(sampler_descriptor_heap *Heap, u32 Index, const sampler_desc *Desc)
{
    assert(Index < Heap->Capacity);
    const vkb::DispatchTable &Fn = Heap->State->DispatchTable;
    Fn.destroySampler(Heap->Samplers[Index], nullptr);
    Heap->Samplers[Index] = VK_NULL_HANDLE;
    const VkSamplerCreateInfo SamplerInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = ToVk(Desc->MagFilter),
        .minFilter = ToVk(Desc->MinFilter),
        .mipmapMode = ToVkMipmapMode(Desc->MipFilter),
        .addressModeU = ToVk(Desc->AddressU),
        .addressModeV = ToVk(Desc->AddressV),
        .addressModeW = ToVk(Desc->AddressW),
        .maxLod = VK_LOD_CLAMP_NONE,
    };
    if(const VkResult Ret = Fn.createSampler(&SamplerInfo, nullptr, &Heap->Samplers[Index]); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: WriteSamplerDescriptor: createSampler failed: %s\n", ToString(Ret));
        Heap->Samplers[Index] = VK_NULL_HANDLE;
        return;
    }
    const VkDescriptorImageInfo ImageInfo = {.sampler = Heap->Samplers[Index]};
    const VkWriteDescriptorSet Write = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = Heap->Set,
        .dstArrayElement = Index,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
        .pImageInfo = &ImageInfo,
    };
    Fn.updateDescriptorSets(1, &Write, 0, nullptr);
}

command_buffer *BeginCommands(command_pool *Pool)
{
    assert(Pool && Pool->State && Pool->Handle);
    device *Device = Pool->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;

    command_buffer *Commands = Pool->NextBuffer;
    if(Commands)
    {
        Pool->NextBuffer = Commands->Next;
    }
    else
    {
        Commands = new command_buffer{.State = Device};
        const VkCommandBufferAllocateInfo AllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = Pool->Handle,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1,
        };
        AssertVK(Fn.allocateCommandBuffers(&AllocateInfo, &Commands->Handle));
        if(Pool->Last)
        {
            Pool->Last->Next = Commands;
        }
        else
        {
            Pool->First = Commands;
        }
        Pool->Last = Commands;
    }

    Commands->Presents = false;
    Commands->Ended = false;
    const VkCommandBufferBeginInfo BeginInfo = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    AssertVK(Fn.beginCommandBuffer(Commands->Handle, &BeginInfo));
    return Commands;
}

void EndCommands(command_buffer *Commands)
{
    assert(Commands && !Commands->Ended);
    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;

    if(Commands->Presents)
    {
        assert(Device->SwapchainImageRendered && "acquired swapchain image was never rendered to");
        const VkImage Image = Device->SwapchainImages[Device->ImageIndex];
        TransitionImage(Commands, Image, AspectOf(Device->SwapchainFormat), IMAGE_BARRIER_SWAPCHAIN_TO_PRESENT);
    }
    AssertVK(Fn.endCommandBuffer(Commands->Handle));
    Commands->Ended = true;
}

void BeginRendering(command_buffer *Commands, const rendering_desc *Desc)
{
    assert(Desc->ColorCount <= MAX_COLOR_ATTACHMENTS);
    device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const u32 ImageIndex = Device->ImageIndex;

    VkRenderingAttachmentInfo ColorAttachments[MAX_COLOR_ATTACHMENTS];
    for(u32 Index = 0; Index < Desc->ColorCount; ++Index)
    {
        const color_attachment &Color = Desc->Colors[Index];
        assert((Color.Target || Commands->Presents) && "rendering to the swapchain needs Acquire first");
        const VkImageView ColorView = Color.Target ? Color.Target->View : Device->SwapchainViews[ImageIndex];
        if(!Color.Target && !Device->SwapchainImageRendered)
        {
            TransitionImage(Commands, Device->SwapchainImages[ImageIndex], AspectOf(Device->SwapchainFormat), IMAGE_BARRIER_SWAPCHAIN_TO_RENDER);
            Device->SwapchainImageRendered = true;
        }
        ColorAttachments[Index] = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = ColorView,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
            .loadOp = ToVk(Color.Load),
            .storeOp = ToVk(Color.Store),
            .clearValue = {.color = {.float32 = {Color.Clear[0], Color.Clear[1], Color.Clear[2], Color.Clear[3]}}},
        };
    }

    const depth_attachment &Depth = Desc->Depth;
    VkRenderingAttachmentInfo DepthAttachment = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    if(Depth.Target)
    {
        DepthAttachment = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = Depth.Target->View,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
            .loadOp = ToVk(Depth.Load),
            .storeOp = ToVk(Depth.Store),
            .clearValue = {.depthStencil = {.depth = Depth.Clear, .stencil = 0}},
        };
    }

    VkExtent2D Extent = Device->Swapchain.extent;
    if(Desc->ColorCount > 0 && Desc->Colors[0].Target)
    {
        Extent = {.width = Desc->Colors[0].Target->Width, .height = Desc->Colors[0].Target->Height};
    }
    else if(Desc->ColorCount == 0 && Depth.Target)
    {
        Extent = {.width = Depth.Target->Width, .height = Depth.Target->Height};
    }

    const VkRenderingInfo RenderingInfo = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea = {.offset = {0, 0}, .extent = Extent},
        .layerCount = 1,
        .colorAttachmentCount = Desc->ColorCount,
        .pColorAttachments = ColorAttachments,
        .pDepthAttachment = &DepthAttachment,
    };
    Fn.cmdBeginRendering(Commands->Handle, &RenderingInfo);

    const VkViewport Viewport = {.width = (f32)Extent.width, .height = (f32)Extent.height, .maxDepth = 1};
    const VkRect2D Scissor = {.offset = {0, 0}, .extent = Extent};
    Fn.cmdSetViewport(Commands->Handle, 0, 1, &Viewport);
    Fn.cmdSetScissor(Commands->Handle, 0, 1, &Scissor);
}

void EndRendering(command_buffer *Commands)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    Fn.cmdEndRendering(Commands->Handle);
}

void BindPSO(command_buffer *Command, const pso *PSO)
{
    const vkb::DispatchTable &Fn = Command->State->DispatchTable;
    Fn.cmdBindShadersEXT(Command->Handle, PSO->ShaderCount, PSO->Stages, PSO->Shaders);
}

void Draw(command_buffer *Commands, const void *Root, u32 RootSize, u32 VertexCount, u32 InstanceCount, u32 FirstVertex, u32 FirstInstance)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    PushRoot(Commands, Root, RootSize);
    Fn.cmdDraw(Commands->Handle, VertexCount, InstanceCount, FirstVertex, FirstInstance);
}

void DrawIndirect(command_buffer *Commands, const void *Root, u32 RootSize, const gpu_heap *Heap, const void *ArgsGpu)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    PushRoot(Commands, Root, RootSize);
    const u64 Offset = HeapOffset(Heap, ArgsGpu, sizeof(VkDrawIndirectCommand));
    Fn.cmdDrawIndirect(Commands->Handle, Heap->Owner->Backing.Handle, Offset, 1, sizeof(VkDrawIndirectCommand));
}

void Dispatch(command_buffer *Commands, const void *Root, u32 RootSize, u32 GroupCountX, u32 GroupCountY, u32 GroupCountZ)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    PushRoot(Commands, Root, RootSize);
    Fn.cmdDispatch(Commands->Handle, GroupCountX, GroupCountY, GroupCountZ);
}

void DispatchIndirect(command_buffer *Commands, const void *Root, u32 RootSize, const gpu_heap *Heap, const void *ArgsGpu)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    PushRoot(Commands, Root, RootSize);
    const u64 Offset = HeapOffset(Heap, ArgsGpu, sizeof(VkDispatchIndirectCommand));
    Fn.cmdDispatchIndirect(Commands->Handle, Heap->Owner->Backing.Handle, Offset);
}

void Barrier(command_buffer *Commands)
{
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    const VkMemoryBarrier2 MemoryBarrier = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
        .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_HOST_READ_BIT,
    };
    const VkDependencyInfo DependencyInfo = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .memoryBarrierCount = 1,
        .pMemoryBarriers = &MemoryBarrier,
    };
    Fn.cmdPipelineBarrier2(Commands->Handle, &DependencyInfo);
}

void CopyMemoryToTexture(command_buffer *Commands, const gpu_heap *Heap, const void *SrcGpu, texture *Dst, u32 MipLevel)
{
    assert(MipLevel < Dst->MipLevels);
    const vkb::DispatchTable &Fn = Commands->State->DispatchTable;
    const u32 Width = Max(Dst->Width >> MipLevel, 1u);
    const u32 Height = Max(Dst->Height >> MipLevel, 1u);
    const u64 ByteCount = (u64)Width * Height * BytesPerPixel(Dst->Format);
    const u64 Offset = HeapOffset(Heap, SrcGpu, ByteCount);

    const VkBufferImageCopy2 Region = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2,
        .bufferOffset = (VkDeviceSize)Offset,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = {.aspectMask = AspectOf(Dst->Format), .mipLevel = MipLevel, .layerCount = 1},
        .imageExtent = {.width = Width, .height = Height, .depth = 1},
    };
    const VkCopyBufferToImageInfo2 Info = {
        .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2,
        .srcBuffer = Heap->Owner->Backing.Handle,
        .dstImage = Dst->Image,
        .dstImageLayout = VK_IMAGE_LAYOUT_GENERAL,
        .regionCount = 1,
        .pRegions = &Region,
    };
    Fn.cmdCopyBufferToImage2(Commands->Handle, &Info);
}

void SetTextureDescriptorHeap(command_buffer *Commands, const texture_descriptor_heap *Heap)
{
    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    Fn.cmdBindDescriptorSets(Commands->Handle, VK_PIPELINE_BIND_POINT_GRAPHICS, Device->PipelineLayout, TEXTURE_SET, 1, &Heap->Set, 0, nullptr);
    Fn.cmdBindDescriptorSets(Commands->Handle, VK_PIPELINE_BIND_POINT_COMPUTE, Device->PipelineLayout, TEXTURE_SET, 1, &Heap->Set, 0, nullptr);
}

void SetSamplerDescriptorHeap(command_buffer *Commands, const sampler_descriptor_heap *Heap)
{
    const device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    Fn.cmdBindDescriptorSets(Commands->Handle, VK_PIPELINE_BIND_POINT_GRAPHICS, Device->PipelineLayout, SAMPLER_SET, 1, &Heap->Set, 0, nullptr);
    Fn.cmdBindDescriptorSets(Commands->Handle, VK_PIPELINE_BIND_POINT_COMPUTE, Device->PipelineLayout, SAMPLER_SET, 1, &Heap->Set, 0, nullptr);
}

bool Acquire(command_buffer *Commands)
{
    assert(Commands && !Commands->Ended && !Commands->Presents);

    device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const vkb::Swapchain &Swapchain = Device->Swapchain;
    present_context &Ctx = Device->PresentContexts[Device->NextPresentContext];

    VkSurfaceCapabilitiesKHR Capabilities = {};
    if(const VkResult Ret =
            Device->InstanceDispatchTable.getPhysicalDeviceSurfaceCapabilitiesKHR(Device->PhysicalDevice.physical_device, Device->Surface, &Capabilities);
        Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: Acquire: getPhysicalDeviceSurfaceCapabilitiesKHR failed: %s\n", ToString(Ret));
        return false;
    }
    const VkExtent2D CurrentExtent = Capabilities.currentExtent;
    if(CurrentExtent.width == 0 || CurrentExtent.height == 0) return false;

    const VkExtent2D Extent = Swapchain.extent;
    if(!Swapchain.swapchain || Device->SwapchainRecreate || CurrentExtent.width != Extent.width || CurrentExtent.height != Extent.height)
    {
        if(!RecreateSwapchain(Device, Capabilities)) return false;
    }

    if(Ctx.PresentPending)
    {
        AssertVK(Fn.waitForFences(1, &Ctx.Presented, VK_TRUE, ~0ull));
        Ctx.PresentPending = false;
    }
    const VkResult Ret = Fn.acquireNextImageKHR(Swapchain.swapchain, ~0ull, Ctx.Acquired, VK_NULL_HANDLE, &Device->ImageIndex);
    if(Ret == VK_ERROR_OUT_OF_DATE_KHR)
    {
        Device->SwapchainRecreate = true;
        return false;
    }
    if(Ret != VK_SUCCESS && Ret != VK_SUBOPTIMAL_KHR)
    {
        fprintf(stderr, "leis: Acquire: acquireNextImageKHR failed: %s\n", ToString(Ret));
        return false;
    }
    if(Ret == VK_SUBOPTIMAL_KHR) Device->SwapchainRecreate = true;

    Device->SwapchainAcquired = true;
    Device->SwapchainImageRendered = false;
    Commands->Presents = true;
    return true;
}

void Submit(const submit_desc *Desc)
{
    assert(Desc && Desc->Commands);
    assert(!Desc->Commands->Presents && "swapchain commands must use SubmitAndPresent");
    SubmitCommands(Desc, VK_NULL_HANDLE, VK_NULL_HANDLE);
}

void SubmitAndPresent(const submit_desc *Desc)
{
    assert(Desc && Desc->Commands);
    command_buffer *Commands = Desc->Commands;
    assert(Commands->Presents && "SubmitAndPresent needs the buffer passed to Acquire");

    device *Device = Commands->State;
    const vkb::DispatchTable &Fn = Device->DispatchTable;
    const vkb::Swapchain &Swapchain = Device->Swapchain;
    present_context &Ctx = Device->PresentContexts[Device->NextPresentContext];

    AssertVK(Fn.resetFences(1, &Ctx.Presented));
    SubmitCommands(Desc, Ctx.Acquired, Ctx.Rendered);
    Commands->Presents = false;

    const VkSwapchainPresentFenceInfoKHR PresentFenceInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_KHR,
        .swapchainCount = 1,
        .pFences = &Ctx.Presented,
    };
    const VkPresentInfoKHR PresentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = &PresentFenceInfo,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &Ctx.Rendered,
        .swapchainCount = 1,
        .pSwapchains = &Swapchain.swapchain,
        .pImageIndices = &Device->ImageIndex,
    };
    const VkResult Ret = Fn.queuePresentKHR(Device->Queue, &PresentInfo);
    if(Ret == VK_ERROR_OUT_OF_DATE_KHR || Ret == VK_SUBOPTIMAL_KHR)
    {
        Device->SwapchainRecreate = true;
    }
    else if(Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: SubmitAndPresent: queuePresentKHR failed: %s\n", ToString(Ret));
    }
    Ctx.PresentPending = true;
    Device->SwapchainAcquired = false;
    Device->NextPresentContext = (Device->NextPresentContext + 1) % Device->PresentContextCount;
}

} // namespace leis
