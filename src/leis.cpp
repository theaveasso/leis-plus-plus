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
                           .set_debug_callback(DebugCallback)
                           .enable_extension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
                           .request_validation_layers()
                           .build();
    if(!InstanceRet.value())
    {
        fprintf(stderr, "jagfx: InstanceBuilder failed %s\n", InstanceRet.error().message().c_str());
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
        fprintf(stderr, "jagfx: vkCreateWin32SurfaceKHR failed %s\n", ToString(Ret));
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
        fprintf(stderr, "jagfx: DeviceBuilder failed %s\n", DeviceRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    Device->Device = DeviceRet.value();
    Device->DispatchTable = Device->Device.make_table();

    auto QueueRet = Device->Device.get_queue_and_index(vkb::QueueType::graphics);
    if(!QueueRet.has_value())
    {
        fprintf(stderr, "jagfx: GetQueueAndIndex failed %s\n", QueueRet.error().message().c_str());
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
        fprintf(stderr, "jagfx: SwapcchainBuilder failed %s\n", SwapchainRet.error().message().c_str());
        return AbortDeviceInit(Device);
    }

    vkb::destroy_swapchain(Device->Swapchain);
    Device->Swapchain = SwapchainRet.value();

    return Device;
}

void DestroyDevice(device *Device) { delete Device; }

} // namespace leis
