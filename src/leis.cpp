#include "leis/leis.h"

// clang-format off
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>
#include <VkBootstrap.h>
// clang-format on

namespace leis
{
constexpr u32 MAX_SWAPCHAIN_IMAGE = 8;

struct device
{
    vkb::Instance Instance;
    vkb::InstanceDispatchTable InstanceDispatchTable;
    VkSurfaceKHR Surface = VK_NULL_HANDLE;
    vkb::PhysicalDevice PhysicalDevice;
    vkb::Device Device;
    vkb::DispatchTable DispatchTable;
    VkQueue Queue = VK_NULL_HANDLE;
    u32 QueueFamily;
    vkb::Swapchain Swapchain;

    device() = default;
    device(device &device) = delete;
    device &operator=(device &other) = delete;
    device(device &&other) = delete;
    device &operator=(device &&other) = delete;
    ~device();
};

struct pso
{
    device *State;
    VkPipeline Handle;
    VkPipelineLayout Layout;
    VkPipelineBindPoint BindPoint;
};

namespace
{
device *AbortDeviceInit(device *Device)
{
    delete Device;
    return nullptr;
}

template<typename T>
T LoadInstanceProc(vkb::Instance Instance, const char *Name)
{
    return reinterpret_cast<T>(Instance.fp_vkGetInstanceProcAddr(Instance.instance, Name));
}

template<typename T>
T LoadDeviceProc(vkb::Device Device, const char *Name)
{
    return reinterpret_cast<T>(Device.fp_vkGetDeviceProcAddr(Device.device, Name));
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
    };
}

#if !defined(NDEBUG)
VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT Severity, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT *CallbackData, void *)
{
    if(Severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT && CallbackData && CallbackData->pMessage)
        fprintf(stderr, "Leis Validation: %s\n", CallbackData->pMessage);
    return VK_FALSE;
}
#endif

VkShaderModule CreateShaderModule(device *Device, std::vector<char> &code)
{
    const VkShaderModuleCreateInfo Info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = code.size(),
        .pCode = reinterpret_cast<const u32 *>(code.data()),
    };
    VkShaderModule Module = VK_NULL_HANDLE;
    if(const VkResult Ret = Device->DispatchTable.createShaderModule(&Info, nullptr, &Module); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: createShaderModule failed %s\n", ToString(Ret));
        return VK_NULL_HANDLE;
    }
    return Module;
}

} // namespace

device::~device()
{
    vkb::destroy_swapchain(Swapchain);
    vkb::destroy_device(Device);
    vkb::destroy_surface(Instance, Surface);
    vkb::destroy_instance(Instance);
}

device *InitDevice(const device_desc *Desc)
{
    device *Device = new device{};

    vkb::InstanceBuilder InstanceBuilder;
    auto InstanceRet = InstanceBuilder //
                           .use_default_debug_messenger()
                           .set_app_name(Desc->ApplicationName)
                           .set_app_version(1, 0)
                           .set_engine_name("LeisEngine")
                           .set_engine_version(0, 1)
                           .require_api_version(1, 3, 0)
                           .set_debug_callback(Desc->EnabledDebug ? DebugCallback : nullptr)
                           .enable_extension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
                           .request_validation_layers()
                           .build();
    if(!InstanceRet.has_value())
    {
        fprintf(stderr, "leis: InstanceBuilder failed %s\n", InstanceRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    Device->Instance = InstanceRet.value();
    Device->InstanceDispatchTable = Device->Instance.make_table();

    auto CreateWin32Surface = LoadInstanceProc<PFN_vkCreateWin32SurfaceKHR>(Device->Instance, "vkCreateWin32SurfaceKHR");
    const VkWin32SurfaceCreateInfoKHR SurfaceInfo = {
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = (HINSTANCE)Desc->Window.Instance,
        .hwnd = (HWND)Desc->Window.Handle,
    };
    if(const VkResult Ret = CreateWin32Surface(Device->Instance.instance, &SurfaceInfo, nullptr, &Device->Surface); Ret != VK_SUCCESS)
    {
        fprintf(stderr, "leis: vkCreateWin32SurfaceKHR failed %s\n", ToString(Ret));
        return AbortDeviceInit(Device);
    }

    vkb::PhysicalDeviceSelector PhysicalDeviceSelector(Device->Instance);
    auto PhysicalDeviceRet = PhysicalDeviceSelector //
                                 .set_minimum_version(1, 3)
                                 .prefer_gpu_device_type(vkb::PreferredDeviceType::discrete)
                                 .set_surface(Device->Surface)
                                 .set_required_features_11({
                                     .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
                                     .shaderDrawParameters = VK_TRUE,
                                 })
                                 .set_required_features_12({
                                     .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
                                     .scalarBlockLayout = VK_TRUE,
                                     .timelineSemaphore = VK_TRUE,
                                     .bufferDeviceAddress = VK_TRUE,
                                 })
                                 .set_required_features_13({
                                     .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
                                     .synchronization2 = VK_TRUE,
                                     .dynamicRendering = VK_TRUE,
                                 })
                                 .select();
    if(!PhysicalDeviceRet.has_value())
    {
        fprintf(stderr, "%s\n", PhysicalDeviceRet.error().message().c_str());
        if(PhysicalDeviceRet.error() == vkb::PhysicalDeviceError::no_suitable_device)
        {
            const auto &DetailedReasons = PhysicalDeviceRet.detailed_failure_reasons();
            if(!DetailedReasons.empty())
            {
                fprintf(stderr, "GPU Selection failure reasons:\n");
                for(const std::string &Reasons : DetailedReasons)
                {
                    fprintf(stderr, "%s:\n", Reasons.c_str());
                }
            }
        }
        return AbortDeviceInit(Device);
    }

    Device->PhysicalDevice = PhysicalDeviceRet.value();

    vkb::DeviceBuilder DeviceBuilder(Device->PhysicalDevice);
    auto DeviceRet = DeviceBuilder.build();
    if(!DeviceRet.has_value())
    {
        fprintf(stderr, "leis: DeviceBuilder failed %s\n", DeviceRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    Device->Device = DeviceRet.value();
    Device->DispatchTable = Device->Device.make_table();

    auto QueueRet = Device->Device.get_queue_and_index(vkb::QueueType::graphics);
    if(!QueueRet.has_value())
    {
        fprintf(stderr, "leis: GetQueueAndIndex failed %s\n", QueueRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }
    Device->Queue = QueueRet->first;
    Device->QueueFamily = QueueRet->second;

    vkb::SwapchainBuilder SwapchainBuilder(Device->Device);
    auto SwapchainRet = SwapchainBuilder //
                            .set_old_swapchain(Device->Swapchain)
                            .set_desired_min_image_count(Desc->DesiredSwapchainImageCount)
                            .set_desired_present_mode(VK_PRESENT_MODE_MAILBOX_KHR)
                            .build();
    if(!SwapchainRet.has_value())
    {
        fprintf(stderr, "leis: SwapcchainBuilder failed %s\n", SwapchainRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    vkb::destroy_swapchain(Device->Swapchain);
    Device->Swapchain = SwapchainRet.value();

    return Device;
}

void DestroyDevice(device *Device) { delete Device; }

pso *CreateGraphicsPSO(device *Device, const graphics_pso_desc *Desc)
{
    VkShaderModule VertexModule = CreateShaderModule(Device, Desc->VertexSpvPath);
    VkShaderModule FragmentModule = CreateShaderModule(Device, Desc->FragmentSpvPath);
    if(VertexModule == VK_NULL_HANDLE || FragmentModule == VK_NULL_HANDLE)
    {
        return nullptr;
    }

    const VkPipelineShaderStageCreateInfo ShaderStagesInfo[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = VertexModule,
            .pName = "VertMain",
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = FragmentModule,
            .pName = "FragMain",
        },
    };

    const VkPipelineVertexInputStateCreateInfo VertexInputInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
    };

    const VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
        .primitiveRestartEnable = VK_FALSE,
    };

    const VkPipelineViewportStateCreateInfo ViewportInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .pViewports = nullptr,
        .scissorCount = 1,
        .pScissors = nullptr,
    };

    const VkPipelineRasterizationStateCreateInfo RasterizationInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .lineWidth = 1.0f,
    };

    const VkPipelineDepthStencilStateCreateInfo DepthStencilInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthCompareOp = VK_COMPARE_OP_ALWAYS,
    };

    const VkPipelineMultisampleStateCreateInfo MultisamplingInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE,
    };

    const VkPipelineColorBlendAttachmentState ColorBlendAttachment = {
        .blendEnable = VK_FALSE,
        .colorWriteMask = VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };

    const VkPipelineColorBlendStateCreateInfo ColorBlendingInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &ColorBlendAttachment,
        .blendConstants = {0.0f, 0.0f, 0.0f, 0.0f},
    };

    VkDynamicState DynamicStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    const VkPipelineDynamicStateCreateInfo DynamicInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = sizeof(DynamicStates) / sizeof(DynamicStates[0]),
        .pDynamicStates = DynamicStates,
    };

    const VkPipelineRenderingCreateInfo PipelineRenderingInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &Device->Swapchain.image_format,
    };

    const VkPipelineLayoutCreateInfo PipelineLayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 0,
        .pushConstantRangeCount = 0,
    };

    VkPipelineLayout Layout = VK_NULL_HANDLE;
    if(const VkResult Ret = Device->DispatchTable.createPipelineLayout(&PipelineLayoutInfo, nullptr, &Layout); Ret != VK_SUCCESS)
    {
        Device->DispatchTable.destroyShaderModule(VertexModule, nullptr);
        Device->DispatchTable.destroyShaderModule(FragmentModule, nullptr);
        fprintf(stderr, "leis: createPipelineLayout failed %s\n", ToString(Ret));
        return nullptr;
    }

    const VkGraphicsPipelineCreateInfo PipelineInfo = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &PipelineRenderingInfo,
        .stageCount = 2,
        .pStages = ShaderStagesInfo,
        .pVertexInputState = &VertexInputInfo,
        .pInputAssemblyState = &InputAssemblyInfo,
        .pViewportState = &ViewportInfo,
        .pRasterizationState = &RasterizationInfo,
        .pMultisampleState = &MultisamplingInfo,
        .pDepthStencilState = &DepthStencilInfo,
        .pColorBlendState = &ColorBlendingInfo,
        .pDynamicState = &DynamicInfo,
        .layout = Layout,
        .renderPass = VK_NULL_HANDLE,
        .subpass = 0,
    };

    VkPipeline Pipeline = VK_NULL_HANDLE;
    if(const VkResult Ret = Device->DispatchTable.createGraphicsPipelines(VK_NULL_HANDLE, 1, &PipelineInfo, nullptr, &Pipeline); Ret != VK_SUCCESS)
    {
        Device->DispatchTable.destroyPipelineLayout(Layout, nullptr);
        Device->DispatchTable.destroyShaderModule(VertexModule, nullptr);
        Device->DispatchTable.destroyShaderModule(FragmentModule, nullptr);
        fprintf(stderr, "leis: createGraphicsPipelines failed %s\n", ToString(Ret));
        return nullptr;
    }

    pso *PSO = new pso{.State = Device, .Handle = Pipeline, .Layout = Layout, .BindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS};
    Device->DispatchTable.destroyShaderModule(VertexModule, nullptr);
    Device->DispatchTable.destroyShaderModule(FragmentModule, nullptr);
    return PSO;
}

pso *CreateComputePSO(device *Device, const compute_pso_desc *Desc) {}

void DestroyPSO(pso *PSO)
{
    PSO->State->DispatchTable.destroyPipelineLayout(PSO->Layout, nullptr);
    PSO->State->DispatchTable.destroyPipeline(PSO->Handle, nullptr);
    delete PSO;
}

} // namespace leis
