#include "leis/leis.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>
#include <windows.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leis/traits.hpp"

namespace leis {
    namespace {
        constexpr uint32 kMaxExtensions = 512;
        constexpr uint32 kMaxLayers = 64;
        constexpr uint32 kMaxPhysicalDevices = 16;
        constexpr uint32 kMaxQueueFamilies = 64;
        constexpr uint32 kMaxSwapchainImages = 8;
        constexpr uint32 kMaxColorAttachment = 8;
        constexpr uint32 kTimestampQueryCount = 16;
        constexpr uint32 kCommandBufferCount = 4;
        constexpr uint32 kFormatCount = static_cast<uint32>(Format::UNDEFINED);

        constexpr const char* kRequiredDeviceExtensions[3] = {
            VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME,
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME,
        };

        constexpr VkMemoryPropertyFlags kHeapMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

        constexpr VkBufferUsageFlags kHeapBufferUsage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

        struct DeviceFunctions
        {
            PFN_vkCmdPushDataEXT cmdPushData;
            // PFN_vkWriteResourceDescriptorsEXT writeResourceDescriptors;
            // PFN_vkWriteSamplerDescriptorsEXT writeSamplerDescriptors;
            // PFN_vkCmdBindResourceHeapEXT cmdBindResourceHeap;
            // PFN_vkCmdBindSamplerHeapEXT cmdBindSamplerHeap;
            // PFN_vkCmdCopyMemoryToImageKHR cmdCopyMemoryToImage;
            // PFN_vkCmdCopyQueryPoolResultsToMemoryKHR cmdCopyQueryPoolResultsToMemory;
            // PFN_vkCmdDrawIndirect2KHR cmdDrawIndirect;
            // PFN_vkCmdDispatchIndirect2KHR cmdDispatchIndirect;
        };

        struct FeatureChain
        {
            VkPhysicalDeviceFeatures2 core = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
            VkPhysicalDeviceVulkan11Features vulkan11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES };
            VkPhysicalDeviceVulkan12Features vulkan12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
            VkPhysicalDeviceVulkan13Features vulkan13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
            VkPhysicalDeviceVulkan14Features vulkan14 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES };
            VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR swapchainMaintenance1 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR };
            VkPhysicalDeviceDescriptorHeapFeaturesEXT descriptorHeap = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT };

            void link()
            {
                core.pNext = &vulkan11;
                vulkan11.pNext = &vulkan12;
                vulkan12.pNext = &vulkan13;
                vulkan13.pNext = &vulkan14;
                vulkan14.pNext = &swapchainMaintenance1;
                swapchainMaintenance1.pNext = &descriptorHeap;
                descriptorHeap.pNext = nullptr;
            }

            FeatureChain() = default;
            FeatureChain(const FeatureChain&) = delete;
            FeatureChain& operator=(const FeatureChain&) = delete;
            FeatureChain(FeatureChain&&) = delete;
            FeatureChain& operator=(FeatureChain&&) = delete;
        };

        const char* toString(VkResult result)
        {
            switch (result)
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

        void requireVk(VkResult result)
        {
            if (result != VK_SUCCESS)
            {
                fprintf(stderr, "Vulkan call failed with %s (%d)\n", toString(result), static_cast<int32>(result));
                abort();
            }
        }

        void assertVk(VkResult result)
        {
            assert(result == VK_SUCCESS);
            (void)result;
        }

        template<typename T>
        T loadInstanceProc(VkInstance instance, const char* name)
            requires(detail::is_pointer_v<T>)
        {
            return reinterpret_cast<T>(vkGetInstanceProcAddr(instance, name));
        }

        template<typename T>
        T loadDeviceProc(VkDevice device, const char* name)
            requires(detail::is_pointer_v<T>)
        {
            return reinterpret_cast<T>(vkGetDeviceProcAddr(device, name));
        }

        bool hasExtension(const VkExtensionProperties* extensions, uint32 count, const char* name)
        {
            for (uint32 i = 0; i < count; ++i)
                if (strcmp(extensions[i].extensionName, name) == 0)
                    return true;
            return false;
        }

        bool hasLayer(const VkLayerProperties* layers, uint32 count, const char* name)
        {
            for (uint32 i = 0; i < count; ++i)
                if (strcmp(layers[i].layerName, name) == 0)
                    return true;
            return false;
        }

#if !defined(NDEBUG)
        VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* callbackData, void*)
        {
            if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT && callbackData && callbackData->pMessage)
                fprintf(stderr, "Leis Validation: %s\n", callbackData->pMessage);
            return VK_FALSE;
        }
#endif

        const char* checkPhysicalDevice(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceProperties& properties, VkSurfaceKHR surface, VkFormat swapchainFormat, uint32& queueFamily)
        {
            if (properties.apiVersion < VK_API_VERSION_1_4)
                return "Vulkan 1.4";

            VkExtensionProperties availableExtensions[kMaxExtensions];
            uint32 availableExtensionCount = kMaxExtensions;
            vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &availableExtensionCount, availableExtensions);
            for (const char* name : kRequiredDeviceExtensions)
                if (!hasExtension(availableExtensions, availableExtensionCount, name))
                    return name;

            FeatureChain features{};
            features.link();
            vkGetPhysicalDeviceFeatures2(physicalDevice, &features.core);
            struct RequiredFeature
            {
                VkBool32 supported;
                const char* name;
            };
            const RequiredFeature requiredFeatures[] = {
                { .supported = features.vulkan11.shaderDrawParameters, .name = "shaderDrawParameters" },
                { .supported = features.vulkan12.timelineSemaphore, .name = "timelineSemaphore" },
                { .supported = features.vulkan12.bufferDeviceAddress, .name = "bufferDeviceAddress" },
                { .supported = features.vulkan12.scalarBlockLayout, .name = "scalarBlockLayout" },
                { .supported = features.vulkan13.synchronization2, .name = "synchronization2" },
                { .supported = features.vulkan13.dynamicRendering, .name = "dynamicRendering" },
                { .supported = features.vulkan14.maintenance5, .name = "maintenance5" },
                { .supported = features.swapchainMaintenance1.swapchainMaintenance1, .name = "swapchainMaintenance1" },
                { .supported = features.descriptorHeap.descriptorHeap, .name = "descriptorHeap" },
            };
            for (const RequiredFeature& feature : requiredFeatures)
                if (!feature.supported)
                    return feature.name;

            VkSurfaceFormatKHR availableSurfaceFormats[kFormatCount];
            uint32 availableSurfaceFormatCount = kFormatCount;
            vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &availableSurfaceFormatCount, availableSurfaceFormats);
            bool formatSupported = false;
            for (uint32 i = 0; i < availableSurfaceFormatCount; ++i)
                if (availableSurfaceFormats[i].format == swapchainFormat && availableSurfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                    formatSupported = true;

            if (!formatSupported)
                return "Request Swapchain format";

            VkQueueFamilyProperties availableFamilies[kMaxQueueFamilies];
            uint32 availableFamilyCount = kMaxQueueFamilies;
            vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &availableFamilyCount, availableFamilies);
            for (uint32 i = 0; i < availableFamilyCount; ++i)
            {
                VkBool32 presentSupported = VK_FALSE;
                assertVk(vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupported));
                if ((availableFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 && presentSupported)
                {
                    queueFamily = i;
                    return nullptr;
                }
            }

            return "Graphics queue that can present";
        }

        bool findMemoryType(const VkPhysicalDeviceMemoryProperties& properties, VkMemoryPropertyFlags required, uint32& memoryType)
        {
            for (uint32 i = 0; i < properties.memoryTypeCount; ++i)
            {
                const VkMemoryPropertyFlags flags = properties.memoryTypes[i].propertyFlags;
                if ((flags & required) == required)
                {

                    memoryType = i;
                    return true;
                }
            }
            return false;
        }

        constexpr VkFormat toVk(Format format)
        {
            switch (format)
            {
            case Format::RGBA8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
            case Format::BGRA8_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
            case Format::D32_FLOAT: return VK_FORMAT_D32_SFLOAT;
            case Format::UNDEFINED: return VK_FORMAT_UNDEFINED;
            }
            return VK_FORMAT_UNDEFINED;
        }

        static_assert(static_cast<int32>(LoadOp::LOAD) == VK_ATTACHMENT_LOAD_OP_LOAD && static_cast<int32>(LoadOp::CLEAR) == VK_ATTACHMENT_LOAD_OP_CLEAR && static_cast<int32>(LoadOp::DISCARD) == VK_ATTACHMENT_LOAD_OP_DONT_CARE);
        static_assert(static_cast<int32>(StoreOp::STORE) == VK_ATTACHMENT_STORE_OP_STORE && static_cast<int32>(StoreOp::DISCARD) == VK_ATTACHMENT_STORE_OP_DONT_CARE);
        static_assert(static_cast<int32>(BlendOp::ADD) == VK_BLEND_OP_ADD && static_cast<int32>(BlendOp::SUBTRACT) == VK_BLEND_OP_SUBTRACT && static_cast<int32>(BlendOp::REVERSE_SUBTRACT) == VK_BLEND_OP_REVERSE_SUBTRACT);
        static_assert(static_cast<int32>(BlendOp::MIN) == VK_BLEND_OP_MIN && static_cast<int32>(BlendOp::MAX) == VK_BLEND_OP_MAX);
        static_assert(static_cast<int32>(BlendFactor::ZERO) == VK_BLEND_FACTOR_ZERO && static_cast<int32>(BlendFactor::ONE) == VK_BLEND_FACTOR_ONE);
        static_assert(static_cast<int32>(BlendFactor::SRC_COLOR) == VK_BLEND_FACTOR_SRC_COLOR && static_cast<int32>(BlendFactor::ONE_MINUS_SRC_COLOR) == VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR);
        static_assert(static_cast<int32>(BlendFactor::DST_COLOR) == VK_BLEND_FACTOR_DST_COLOR && static_cast<int32>(BlendFactor::ONE_MINUS_DST_COLOR) == VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR);
        static_assert(static_cast<int32>(BlendFactor::SRC_ALPHA) == VK_BLEND_FACTOR_SRC_ALPHA && static_cast<int32>(BlendFactor::ONE_MINUS_SRC_ALPHA) == VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);

        constexpr VkBlendFactor toVk(BlendFactor factor)
        {
            return factor == BlendFactor::SRC_ALPHA_SATURATE ? VK_BLEND_FACTOR_SRC_ALPHA_SATURATE : static_cast<VkBlendFactor>(factor);
        }

        constexpr VkPipelineStageFlags2 ToVk(stage Stages)
        {
            VkPipelineStageFlags2 Result = 0;
            if (Stages & stage::Stage_Vertex)
                Result |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
            if (Stages & stage::Stage_Fragment)
                Result |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            if (Stages & stage::Stage_ColorOutput)
                Result |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            if (Stages & stage::Stage_Compute)
                Result |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            if (Stages & stage::Stage_Transfer)
                Result |= VK_PIPELINE_STAGE_2_COPY_BIT;
            if (Stages & stage::Stage_AllCommands)
                Result |= VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            return Result;
        };

        constexpr VkAccessFlags2 ToVk(access Accesses)
        {
            VkAccessFlags2 Result = 0;
            if (Accesses & access::Access_IndirectCommandRead)
                Result |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
            if (Accesses & access::Access_TransferWrite)
                Result |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
            if (Accesses & access::Access_ShaderRead)
                Result |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
            if (Accesses & access::Access_ShaderWrite)
                Result |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            if (Accesses & access::Access_ColorRead)
                Result |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
            if (Accesses & access::Access_ColorWrite)
                Result |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            if (Accesses & access::Access_DepthStencilRead)
                Result |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            if (Accesses & access::Access_DepthStencilWrite)
                Result |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            return Result;
        }

        void transitionImage(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout)
        {
            VkImageMemoryBarrier2 barrier = {};
            barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            barrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
            barrier.oldLayout = oldLayout;
            barrier.newLayout = newLayout;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image;
            barrier.subresourceRange.aspectMask = aspect;
            barrier.subresourceRange.levelCount = 1;
            barrier.subresourceRange.layerCount = 1;

            VkDependencyInfo dependencyInfo = {};
            dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
            dependencyInfo.imageMemoryBarrierCount = 1;
            dependencyInfo.pImageMemoryBarriers = &barrier;
            vkCmdPipelineBarrier2(cmd, &dependencyInfo);
        }
    } // namespace

    struct PresentContext
    {
        VkSemaphore aquired = VK_NULL_HANDLE;
        VkSemaphore rendered = VK_NULL_HANDLE;
        VkFence presented = VK_NULL_HANDLE;
        bool presentPending = false;
    };

    struct CommandBuffer
    {
        Device* device = nullptr;
        VkCommandPool pool = VK_NULL_HANDLE;
        VkCommandBuffer handle = VK_NULL_HANDLE;
        uint64 retireValue = 0;
        VkQueryPool timestampPool = VK_NULL_HANDLE;
        VkDeviceAddress timestampDestinations[kTimestampQueryCount] = {};
        uint32 timestampCount = 0;
    };

    struct RenderView
    {
        Device* device = nullptr;
        VkImageView handle = VK_NULL_HANDLE;
        uint32 width = 0;
        uint32 height = 0;
        bool swapchainView = false;
    };

    struct Swapchain
    {
        Format format = Format::UNDEFINED;
        VkSwapchainKHR handle = VK_NULL_HANDLE;
        uint32 imageCount = 0;
        uint32 extentX = 0, extentY = 0;
        VkImage images[kMaxSwapchainImages];
        RenderView views[kMaxSwapchainImages];
        bool presented[kMaxSwapchainImages];
        bool recreate = false;

        uint32 imageIndex;
        bool acquired;
        bool imageInGeneral;
    };

    struct PSO
    {
        Device* device = nullptr;
        VkPipeline handle = VK_NULL_HANDLE;
        VkPipelineBindPoint bindPoint = VK_PIPELINE_BIND_POINT_MAX_ENUM;
    };

    struct TimelineSemaphore
    {
        Device* device = nullptr;
        VkSemaphore handle = VK_NULL_HANDLE;
    };

    struct GpuHeapOwner
    {
        Device* device = nullptr;
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
    };

    struct Device
    {
        VkInstance instance = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
        PFN_vkDestroyDebugUtilsMessengerEXT destroyDebugMessenger = VK_NULL_HANDLE;
        VkSurfaceKHR surface = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice device = VK_NULL_HANDLE;
        VkQueue queue = VK_NULL_HANDLE;
        uint32 queueFamily = 0;
        VkPhysicalDeviceMemoryProperties memoryProperties = {};
        VkPhysicalDeviceDescriptorHeapPropertiesEXT descriptorHeapProperties = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT };
        char deviceName[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE] = {};
        DeviceCaps caps = {};
        // VkFormatFeatureFlags2 formatFeatures[formatCount];
        uint32 heapMemoryType = 0;
        // uint32 descriptorHeapMemoryType;
        // uint32 readbackMemoryType;
        // uint32 textureMemoryType;
        DeviceFunctions fn = {};

        CommandBuffer commandBuffers[kCommandBufferCount] = {};
        uint32 nextCommandBuffer = 0;
        uint32 activeCommandBuffer = 0;
        VkSemaphore retirement = VK_NULL_HANDLE;
        uint64 retirementValue = 0;
        // VkImage pending_initializations[max_pending_initializations];
        // VkImageAspectFlags pending_aspects[max_pending_initializations];
        // uint32 pending_initialization_count;

        Swapchain swapchain = {};
        PresentContext presentContexts[kMaxSwapchainImages];
        uint32 presentContextCount = 0;
        uint32 nextPresentContext;

        Device() = default;
        Device(const Device&) = delete;
        Device& operator=(const Device&) = delete;

        ~Device();
    };

    namespace {
        DeviceInit failedDeviceInit(Device* device, Error error)
        {
            delete device;
            return { .device = nullptr, .error = error };
        }

        void destroySwapchainResources(Device* device, Swapchain& swapchain)
        {
            for (uint32 i = 0; i < device->swapchain.imageCount; ++i)
                vkDestroyImageView(device->device, device->swapchain.views[i].handle, nullptr);
            vkDestroySwapchainKHR(device->device, swapchain.handle, nullptr);
        }

        void recreateSwapchain(Device* device, VkSurfaceCapabilitiesKHR capabilities)
        {
            waitIdle(device);

            Swapchain& swapchain = device->swapchain;

            uint32 imageCount = device->presentContextCount < capabilities.minImageCount ? capabilities.minImageCount : device->presentContextCount;
            if (capabilities.maxImageCount != 0 && imageCount > capabilities.maxImageCount)
                imageCount = capabilities.maxImageCount;
            if (imageCount > kMaxSwapchainImages)
                imageCount = kMaxSwapchainImages;

            VkCompositeAlphaFlagsKHR alphaModes = capabilities.supportedCompositeAlpha;
            VkSwapchainCreateInfoKHR swapchainInfo = {};
            swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
            swapchainInfo.surface = device->surface;
            swapchainInfo.minImageCount = imageCount;
            swapchainInfo.imageFormat = toVk(device->swapchain.format);
            swapchainInfo.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
            swapchainInfo.imageExtent = capabilities.currentExtent;
            swapchainInfo.imageArrayLayers = 1;
            swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
            swapchainInfo.preTransform = capabilities.currentTransform;
            swapchainInfo.compositeAlpha = (alphaModes & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) != 0 ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : static_cast<VkCompositeAlphaFlagBitsKHR>(alphaModes & (0u - alphaModes));
            swapchainInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
            swapchainInfo.clipped = VK_TRUE;
            swapchainInfo.oldSwapchain = swapchain.handle;
            VkSwapchainKHR newHandle = VK_NULL_HANDLE;
            requireVk(vkCreateSwapchainKHR(device->device, &swapchainInfo, nullptr, &newHandle));

            destroySwapchainResources(device, swapchain);

            device->swapchain.handle = newHandle;
            device->swapchain.extentX = capabilities.currentExtent.width;
            device->swapchain.extentY = capabilities.currentExtent.height;
            device->swapchain.imageCount = kMaxSwapchainImages;
            requireVk(vkGetSwapchainImagesKHR(device->device, device->swapchain.handle, &device->swapchain.imageCount, device->swapchain.images));
            for (uint32 i = 0; i < device->swapchain.imageCount; ++i)
            {
                VkImageViewCreateInfo viewInfo = {};
                viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                viewInfo.image = device->swapchain.images[i];
                viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
                viewInfo.format = toVk(device->swapchain.format);
                viewInfo.subresourceRange = {};
                viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                viewInfo.subresourceRange.levelCount = 1;
                viewInfo.subresourceRange.layerCount = 1;

                RenderView& view = device->swapchain.views[i];
                view.device = device;
                view.width = device->swapchain.extentX;
                view.height = device->swapchain.extentY;
                view.swapchainView = true;
                requireVk(vkCreateImageView(device->device, &viewInfo, nullptr, &view.handle));
                device->swapchain.presented[i] = false;
            }
            device->swapchain.recreate = false;
        }

        void pushConstants(CommandBuffer* cmd, ByteSpan constants)
        {
            assert((constants.size & 3) == 0 && constants.size <= cmd->device->caps.maxPushDataSize);
            if (constants.size)
            {
                VkPushDataInfoEXT info = {};
                info.sType = VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT;
                info.data = { .address = constants.data, .size = constants.size };
                cmd->device->fn.cmdPushData(cmd->handle, &info);
            }
        }

    } // namespace

    Device::~Device()
    {
        if (device)
        {
            waitIdle(this);
            destroySwapchainResources(this, swapchain);

            for (uint32 i = 0; i < presentContextCount; ++i)
            {
                vkDestroySemaphore(device, presentContexts[i].aquired, nullptr);
                vkDestroySemaphore(device, presentContexts[i].rendered, nullptr);
                vkDestroyFence(device, presentContexts[i].presented, nullptr);
            }
            for (CommandBuffer& cmd : commandBuffers)
            {
                vkDestroyQueryPool(device, cmd.timestampPool, nullptr);
                vkDestroyCommandPool(device, cmd.pool, nullptr);
            }
            vkDestroySemaphore(device, retirement, nullptr);
            vkDestroyDevice(device, nullptr);
        }

        if (instance && surface)
            vkDestroySurfaceKHR(instance, surface, nullptr);

#if !defined(NDEBUG)
        if (debugMessenger && destroyDebugMessenger)
            destroyDebugMessenger(instance, debugMessenger, nullptr);
#endif
        if (instance)
            vkDestroyInstance(instance, nullptr);
    }

    DeviceInit createDevice(const DeviceDesc& desc)
    {
        assert(desc.window && desc.swapchainFormat != Format::UNDEFINED);
        assert(desc.desiredSwapchainImageCount > 0 && desc.desiredSwapchainImageCount <= kMaxSwapchainImages);

        uint32 loaderVersion = 0;
        if (vkEnumerateInstanceVersion(&loaderVersion) != VK_SUCCESS || loaderVersion < VK_API_VERSION_1_4)
        {
            fprintf(stderr, "vkEnumerateInstanceVersion: Vulkan 1.4 is not supported by the Vulkan loader\n");
            return { .error = Error::UNSUPPORTED };
        }

        VkExtensionProperties availableExtensions[kMaxExtensions];
        uint32 availableExtensionCount = kMaxExtensions;
        vkEnumerateInstanceExtensionProperties(nullptr, &availableExtensionCount, availableExtensions);

        const char* extensions[4] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
            VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
            VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME,
        };
        uint32 extensionCount = 4;
        for (uint32 i = 0; i < extensionCount; ++i)
        {
            if (!hasExtension(availableExtensions, availableExtensionCount, extensions[i]))
            {
                fprintf(stderr, "createDevice: Vulkan loader does not support %s\n", extensions[i]);
                return { .error = Error::UNSUPPORTED };
            }
        }

        const char* layers[1] = {};
        uint32 layerCount = 0;

#if !defined(NDEBUG)
        const bool debugUtils = hasExtension(availableExtensions, availableExtensionCount, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        if (debugUtils)
            extensions[extensionCount++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

        VkLayerProperties availableLayers[kMaxLayers];
        uint32 availableLayerCount = kMaxLayers;
        vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers);
        if (hasLayer(availableLayers, availableLayerCount, "VK_LAYER_KHRONOS_validation"))
        {
            layers[0] = "VK_LAYER_KHRONOS_validation";
            layerCount = 1;
        }
#endif

        Device* device = new Device{};
        device->swapchain.format = desc.swapchainFormat;
        device->presentContextCount = desc.desiredSwapchainImageCount;

        VkApplicationInfo applicationInfo = {};
        applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        applicationInfo.pApplicationName = desc.applicationName;
        applicationInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
        applicationInfo.pEngineName = "LEIS++";
        applicationInfo.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
        applicationInfo.apiVersion = VK_API_VERSION_1_4;

#if !defined(NDEBUG)
        VkDebugUtilsMessengerCreateInfoEXT messengerInfo = {};
        messengerInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        messengerInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        messengerInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        messengerInfo.pfnUserCallback = debugCallback;
#endif

        VkInstanceCreateInfo instanceInfo = {};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
#if !defined(NDEBUG)
        instanceInfo.pNext = debugUtils ? &messengerInfo : nullptr;
#endif
        instanceInfo.pApplicationInfo = &applicationInfo;
        instanceInfo.enabledLayerCount = layerCount;
        instanceInfo.ppEnabledLayerNames = layers;
        instanceInfo.enabledExtensionCount = extensionCount;
        instanceInfo.ppEnabledExtensionNames = extensions;

        if (vkCreateInstance(&instanceInfo, nullptr, &device->instance) != VK_SUCCESS)
        {
            fprintf(stderr, "createDevice: vkCreateInstance failed\n");
            return failedDeviceInit(device, Error::DRIVER_ERROR);
        }

#if !defined(NDEBUG)
        if (debugUtils)
        {
            const PFN_vkCreateDebugUtilsMessengerEXT createDebugMessenger = loadInstanceProc<PFN_vkCreateDebugUtilsMessengerEXT>(device->instance, "vkCreateDebugUtilsMessengerEXT");
            device->destroyDebugMessenger = loadInstanceProc<PFN_vkDestroyDebugUtilsMessengerEXT>(device->instance, "vkDestroyDebugUtilsMessengerEXT");

            if (createDebugMessenger(device->instance, &messengerInfo, nullptr, &device->debugMessenger) != VK_SUCCESS)
                fprintf(stderr, "createDevice createDebugMessenger failed\n");
        }
#endif

        VkWin32SurfaceCreateInfoKHR surfaceInfo = {};
        surfaceInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
        surfaceInfo.hinstance = GetModuleHandleA(nullptr);
        surfaceInfo.hwnd = static_cast<HWND>(desc.window);
        requireVk(vkCreateWin32SurfaceKHR(device->instance, &surfaceInfo, nullptr, &device->surface));

        VkPhysicalDevice availablePhysicalDevices[kMaxPhysicalDevices];
        uint32 availablePhysicalDeviceCount = kMaxPhysicalDevices;
        vkEnumeratePhysicalDevices(device->instance, &availablePhysicalDeviceCount, availablePhysicalDevices);

        VkPhysicalDeviceProperties physicalProperties[kMaxPhysicalDevices];
        const char* missing[kMaxPhysicalDevices];
        for (uint32 i = 0; i < availablePhysicalDeviceCount; ++i)
        {
            uint32 queueFamily = 0;
            VkPhysicalDevice physicalDevice = availablePhysicalDevices[i];
            VkPhysicalDeviceProperties& properties = physicalProperties[i];
            vkGetPhysicalDeviceProperties(physicalDevice, &properties);
            missing[i] = checkPhysicalDevice(physicalDevice, properties, device->surface, toVk(desc.swapchainFormat), queueFamily);
            if (missing[i])
                continue;
            if (!device->physicalDevice || properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            {
                device->physicalDevice = physicalDevice;
                device->queueFamily = queueFamily;
                memcpy(device->deviceName, properties.deviceName, sizeof(device->deviceName));
            }
        }
        if (!device->physicalDevice)
        {
            for (uint32 i = 0; i < availablePhysicalDeviceCount; ++i)
                fprintf(stderr, "createDevice: %s does not support %s\n", physicalProperties[i].deviceName, missing[i]);
            fprintf(stderr, "createDevice: no GPU supports the required feature set\n");
            return failedDeviceInit(device, Error::UNSUPPORTED);
        }

        VkPhysicalDeviceProperties2 properties2 = {};
        properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties2.pNext = &device->descriptorHeapProperties;
        vkGetPhysicalDeviceProperties2(device->physicalDevice, &properties2);
        device->caps.maxPushDataSize = device->descriptorHeapProperties.maxPushDataSize;
        device->descriptorHeapProperties.pNext = nullptr;

        vkGetPhysicalDeviceMemoryProperties(device->physicalDevice, &device->memoryProperties);
        if (!findMemoryType(device->memoryProperties, kHeapMemoryProperties, device->heapMemoryType))
        {
            fprintf(stderr, "createDevice: no memory type is device-local and CPU-visible\n");
            return failedDeviceInit(device, Error::UNSUPPORTED);
        }

        FeatureChain features;
        features.link();
        features.vulkan11.shaderDrawParameters = VK_TRUE;
        features.vulkan12.timelineSemaphore = VK_TRUE;
        features.vulkan12.bufferDeviceAddress = VK_TRUE;
        features.vulkan12.scalarBlockLayout = VK_TRUE;
        features.vulkan13.synchronization2 = VK_TRUE;
        features.vulkan13.dynamicRendering = VK_TRUE;
        features.vulkan14.maintenance5 = VK_TRUE;
        features.swapchainMaintenance1.swapchainMaintenance1 = VK_TRUE;
        features.descriptorHeap.descriptorHeap = VK_TRUE;

        const float queuePriority = 1.0f;
        VkDeviceQueueCreateInfo queueInfo = {};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = device->queueFamily;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &queuePriority;

        VkDeviceCreateInfo deviceInfo = {};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.pNext = &features.core;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.enabledExtensionCount = detail::arrayCount(kRequiredDeviceExtensions);
        deviceInfo.ppEnabledExtensionNames = kRequiredDeviceExtensions;
        if (vkCreateDevice(device->physicalDevice, &deviceInfo, nullptr, &device->device) != VK_SUCCESS)
        {
            fprintf(stderr, "createDevice: vkCreateDevice failed\n");
            return failedDeviceInit(device, Error::DRIVER_ERROR);
        }
        vkGetDeviceQueue(device->device, device->queueFamily, 0, &device->queue);

        device->fn.cmdPushData = loadDeviceProc<PFN_vkCmdPushDataEXT>(device->device, "vkCmdPushDataEXT");

        if (!device->fn.cmdPushData)
        {
            fprintf(stderr, "createDevice: driver is missing vkCmdPushDataEXT\n");
            return failedDeviceInit(device, Error::DRIVER_ERROR);
        }

        VkSemaphoreTypeCreateInfo timelineSemaphoreTypeInfo = {};
        timelineSemaphoreTypeInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
        timelineSemaphoreTypeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;

        VkSemaphoreCreateInfo timelineSemaphoreInfo = {};
        timelineSemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        timelineSemaphoreInfo.pNext = &timelineSemaphoreTypeInfo;
        requireVk(vkCreateSemaphore(device->device, &timelineSemaphoreInfo, nullptr, &device->retirement));

        for (CommandBuffer& cmd : device->commandBuffers)
        {
            cmd.device = device;
            VkCommandPoolCreateInfo poolInfo = {};
            poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
            poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
            poolInfo.queueFamilyIndex = device->queueFamily;
            requireVk(vkCreateCommandPool(device->device, &poolInfo, nullptr, &cmd.pool));

            VkCommandBufferAllocateInfo allocateInfo = {};
            allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            allocateInfo.commandPool = cmd.pool;
            allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            allocateInfo.commandBufferCount = 1;
            requireVk(vkAllocateCommandBuffers(device->device, &allocateInfo, &cmd.handle));

            VkQueryPoolCreateInfo queryPoolInfo = {};
            queryPoolInfo.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
            queryPoolInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
            queryPoolInfo.queryCount = kTimestampQueryCount;
            requireVk(vkCreateQueryPool(device->device, &queryPoolInfo, nullptr, &cmd.timestampPool));
        }

        VkSemaphoreCreateInfo binarySemaphoreInfo = {};
        binarySemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        VkFenceCreateInfo fenceInfo = {};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        for (uint32 i = 0; i < device->presentContextCount; ++i)
        {
            PresentContext& ctx = device->presentContexts[i];
            requireVk(vkCreateSemaphore(device->device, &binarySemaphoreInfo, nullptr, &ctx.aquired));
            requireVk(vkCreateSemaphore(device->device, &binarySemaphoreInfo, nullptr, &ctx.rendered));
            requireVk(vkCreateFence(device->device, &fenceInfo, nullptr, &ctx.presented));
        }

        device->caps.deviceName = device->deviceName;

        return { .device = device, .error = Error::NONE };
    }

    void destroyDevice(Device* device)
    {
        delete device;
    }

    const DeviceCaps& getDeviceCaps(const Device* device)
    {
        return device->caps;
    }

    void waitIdle(Device* device)
    {
        assertVk(vkDeviceWaitIdle(device->device));
        for (uint32 i = 0; i < detail::arrayCount(device->presentContexts); ++i)
        {
            PresentContext& ctx = device->presentContexts[i];
            if (ctx.presentPending)
            {
                assertVk(vkWaitForFences(device->device, 1, &ctx.presented, VK_TRUE, ~0ull));
                ctx.presentPending = false;
            }
        }
    }

    SwapchainFrame acquire(Device* device)
    {
        Swapchain& swapchain = device->swapchain;
        assert(!swapchain.acquired && device->activeCommandBuffer == 0);

        VkSurfaceCapabilitiesKHR capabilities = {};
        assertVk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device->physicalDevice, device->surface, &capabilities));
        if (capabilities.currentExtent.width == 0 || capabilities.currentExtent.height == 0)
            return {};
        if (!swapchain.handle || swapchain.recreate || capabilities.currentExtent.width != swapchain.extentX || capabilities.currentExtent.height != swapchain.extentY)
            recreateSwapchain(device, capabilities);

        PresentContext& ctx = device->presentContexts[device->nextPresentContext];
        if (ctx.presentPending)
        {
            assertVk(vkWaitForFences(device->device, 1, &ctx.presented, VK_TRUE, ~0ull));
            ctx.presentPending = false;
        }

        const VkResult result = vkAcquireNextImageKHR(device->device, swapchain.handle, ~0ULL, ctx.aquired, VK_NULL_HANDLE, &swapchain.imageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            device->swapchain.recreate = true;
            return {};
        }

        device->swapchain.acquired = true;
        device->swapchain.imageInGeneral = false;

        return { .view = &device->swapchain.views[swapchain.imageIndex], .extentX = device->swapchain.extentX, .extentY = device->swapchain.extentY };
    }

    void SubmitAndPresent(Device* device, Span<CommandBuffer* const> cmds, TimelinePoint completion)
    {
        Swapchain& swapchain = device->swapchain;
        PresentContext& ctx = device->presentContexts[device->nextPresentContext];
        assert(swapchain.acquired && cmds.size > 0 && cmds.size == device->activeCommandBuffer);
        assert(completion.semaphore && completion.semaphore->device == device);

        const VkImageLayout oldLayout = swapchain.imageInGeneral ? VK_IMAGE_LAYOUT_GENERAL : swapchain.presented[swapchain.imageIndex] ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_UNDEFINED;
        transitionImage(cmds.data[cmds.size - 1]->handle, swapchain.images[swapchain.imageIndex], VK_IMAGE_ASPECT_COLOR_BIT, oldLayout, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        assertVk(vkResetFences(device->device, 1, &ctx.presented));

        VkCommandBufferSubmitInfo cmdInfos[kCommandBufferCount] = {};
        device->retirementValue++;
        for (size_t i = 0; i < cmds.size; ++i)
        {
            CommandBuffer* cmd = cmds.data[i];
            assert(cmd->device == device);
            assertVk(vkEndCommandBuffer(cmd->handle));
            cmd->retireValue = device->retirementValue;
            cmdInfos[i].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
            cmdInfos[i].commandBuffer = cmd->handle;
        }
        device->activeCommandBuffer = 0;

        const VkSemaphoreSubmitInfo waitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = ctx.aquired,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        };

        const VkSemaphoreSubmitInfo signalInfos[3] = {
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = completion.semaphore->handle,
                .value = completion.value,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = device->retirement,
                .value = device->retirementValue,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = ctx.rendered,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
        };

        const VkSubmitInfo2 submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &waitInfo,
            .commandBufferInfoCount = static_cast<uint32>(cmds.size),
            .pCommandBufferInfos = cmdInfos,
            .signalSemaphoreInfoCount = 3,
            .pSignalSemaphoreInfos = signalInfos,
        };
        assertVk(vkQueueSubmit2(device->queue, 1, &submitInfo, VK_NULL_HANDLE));

        const VkSwapchainPresentFenceInfoKHR presentFenceInfo = {
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_KHR,
            .swapchainCount = 1,
            .pFences = &ctx.presented,
        };
        const VkPresentInfoKHR presentInfo = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .pNext = &presentFenceInfo,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &ctx.rendered,
            .swapchainCount = 1,
            .pSwapchains = &swapchain.handle,
            .pImageIndices = &swapchain.imageIndex,
        };
        VkResult result = vkQueuePresentKHR(device->queue, &presentInfo);
        ctx.presentPending = true;
        swapchain.acquired = false;
        swapchain.presented[swapchain.imageIndex] = true;
        device->nextPresentContext = (device->nextPresentContext + 1) % device->presentContextCount;

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
            swapchain.recreate = true;
        else
            assertVk(result);
    }

    TimelineSemaphore* createTimelineSemaphore(Device* device, uint64 initialValue)
    {
        const VkSemaphoreTypeCreateInfo typeInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
            .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
            .initialValue = initialValue,
        };
        const VkSemaphoreCreateInfo semaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = &typeInfo,
        };
        TimelineSemaphore* result = new TimelineSemaphore{ .device = device };
        requireVk(vkCreateSemaphore(device->device, &semaphoreInfo, nullptr, &result->handle));
        return result;
    }

    void destroyTimelineSemaphore(TimelineSemaphore* semaphore)
    {
        vkDestroySemaphore(semaphore->device->device, semaphore->handle, nullptr);
        delete semaphore;
    }

    void waitTimeline(TimelinePoint point)
    {
        const VkSemaphoreWaitInfo waitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores = &point.semaphore->handle,
            .pValues = &point.value,
        };
        assertVk(vkWaitSemaphores(point.semaphore->device->device, &waitInfo, ~0ull));
    }

    PSO* createGraphicsPSO(Device* device, const GraphicsPSODesc& desc)
    {
        assert(desc.colorTargets.size > 0 && desc.colorTargets.size <= kMaxColorAttachment);

        const VkShaderModuleCreateInfo vertModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.vertexSpirv.size * sizeof(uint32),
            .pCode = desc.vertexSpirv.data,
        };
        const VkShaderModuleCreateInfo fragModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.fragmentSpirv.size * sizeof(uint32),
            .pCode = desc.fragmentSpirv.data,
        };
        const VkPipelineShaderStageCreateInfo stageInfo[2] = {
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = &vertModuleInfo,
                .stage = VK_SHADER_STAGE_VERTEX_BIT,
                .pName = "vertexMain",
            },
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = &fragModuleInfo,
                .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                .pName = "fragmentMain",
            },
        };

        const VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        };

        const VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        };

        const VkPipelineViewportStateCreateInfo viewportInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        };

        const VkPipelineRasterizationStateCreateInfo rasterizationInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = VK_CULL_MODE_NONE,
            .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
            .lineWidth = 1.0f,
        };

        const VkPipelineMultisampleStateCreateInfo multisampleInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        };

        VkPipelineColorBlendAttachmentState blendAttachments[kMaxColorAttachment] = {};
        VkFormat colorFormats[kMaxColorAttachment] = {};
        for (size_t i = 0; i < desc.colorTargets.size; ++i)
        {
            const ColorTargetDesc& target = desc.colorTargets.data[i];
            blendAttachments[i] = {
                .blendEnable = target.blend.enabled ? VK_TRUE : VK_FALSE,
                .srcColorBlendFactor = toVk(target.blend.color.src),
                .dstColorBlendFactor = toVk(target.blend.color.dst),
                .colorBlendOp = static_cast<VkBlendOp>(target.blend.color.op),
                .srcAlphaBlendFactor = toVk(target.blend.alpha.src),
                .dstAlphaBlendFactor = toVk(target.blend.alpha.dst),
                .alphaBlendOp = static_cast<VkBlendOp>(target.blend.alpha.op),
                .colorWriteMask = target.writeMask,
            };
            colorFormats[i] = toVk(target.format);
        }
        const VkPipelineColorBlendStateCreateInfo colorBlendInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = static_cast<uint32>(desc.colorTargets.size),
            .pAttachments = blendAttachments,
        };

        const VkPipelineDepthStencilStateCreateInfo depthStencilInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        };

        const VkDynamicState dynamicStates[2] = {
            VK_DYNAMIC_STATE_VIEWPORT_WITH_COUNT,
            VK_DYNAMIC_STATE_SCISSOR_WITH_COUNT,
        };

        const VkPipelineDynamicStateCreateInfo dynamicInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = 2,
            .pDynamicStates = dynamicStates,
        };

        const VkPipelineRenderingCreateInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = static_cast<uint32>(desc.colorTargets.size),
            .pColorAttachmentFormats = colorFormats,
        };

        const VkPipelineCreateFlags2CreateInfo flagInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
            .pNext = &renderingInfo,
            .flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT,
        };

        const VkGraphicsPipelineCreateInfo pipelineInfo = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = &flagInfo,
            .stageCount = 2,
            .pStages = stageInfo,
            .pVertexInputState = &vertexInputInfo,
            .pInputAssemblyState = &inputAssemblyInfo,
            .pViewportState = &viewportInfo,
            .pRasterizationState = &rasterizationInfo,
            .pMultisampleState = &multisampleInfo,
            .pDepthStencilState = &depthStencilInfo,
            .pColorBlendState = &colorBlendInfo,
            .pDynamicState = &dynamicInfo,
            .basePipelineIndex = -1,
        };

        VkPipeline pipeline = VK_NULL_HANDLE;
        const VkResult result = vkCreateGraphicsPipelines(device->device, nullptr, 1, &pipelineInfo, nullptr, &pipeline);
        if (result != VK_SUCCESS)
        {
            fprintf(stderr, "createGraphicsPSO: vkCreateGraphicsPipelines failed with %s (%d)\n", toString(result), static_cast<int32>(result));
            return nullptr;
        }

        return new PSO{ .device = device, .handle = pipeline, .bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS };
    }

    PSO* createComputePSO(Device* device, const ComputePSODesc& desc)
    {
        const VkShaderModuleCreateInfo computeModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.computeSpirv.size * sizeof(uint32),
            .pCode = desc.computeSpirv.data,
        };
        const VkPipelineShaderStageCreateInfo stageInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext = &computeModuleInfo,
            .stage = VK_SHADER_STAGE_COMPUTE_BIT,
            .pName = "computeMain",
        };
        const VkPipelineCreateFlags2CreateInfo flagsInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
            .flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT,
        };
        const VkComputePipelineCreateInfo pipelineInfo = {
            .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
            .pNext = &flagsInfo,
            .stage = stageInfo,
            .basePipelineIndex = -1,
        };
        VkPipeline pipeline = VK_NULL_HANDLE;
        const VkResult result = vkCreateComputePipelines(device->device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
        if (result != VK_SUCCESS)
        {
            fprintf(stderr, "createComputePSO: vkCreateComputePipelines failed with %s (%d)\n", toString(result), static_cast<int32>(result));
            return nullptr;
        }

        return new PSO{ .device = device, .handle = pipeline, .bindPoint = VK_PIPELINE_BIND_POINT_COMPUTE };
    }

    void destroyPSO(PSO* pso)
    {
        vkDestroyPipeline(pso->device->device, pso->handle, nullptr);
        delete pso;
    }

    GpuHeap createGpuHeap(Device* device, uint64 byteCount)
    {
        assert(byteCount > 0);
        GpuHeapOwner* owner = new GpuHeapOwner{ .device = device };

        VkBufferCreateInfo bufferInfo = {};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.usage = kHeapBufferUsage;
        bufferInfo.size = static_cast<VkDeviceSize>(byteCount);
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        requireVk(vkCreateBuffer(device->device, &bufferInfo, nullptr, &owner->buffer));

        VkMemoryRequirements memoryRequirement = {};
        vkGetBufferMemoryRequirements(device->device, owner->buffer, &memoryRequirement);
        assert(memoryRequirement.memoryTypeBits & (1u << device->heapMemoryType));

        VkMemoryAllocateFlagsInfo allocateFlags{};
        allocateFlags.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        allocateFlags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo allocateInfo = {};
        allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocateInfo.pNext = &allocateFlags;
        allocateInfo.allocationSize = memoryRequirement.size;
        allocateInfo.memoryTypeIndex = device->heapMemoryType;
        requireVk(vkAllocateMemory(device->device, &allocateInfo, nullptr, &owner->memory));

        requireVk(vkBindBufferMemory(device->device, owner->buffer, owner->memory, 0));

        void* mapped;
        requireVk(vkMapMemory(device->device, owner->memory, 0, VK_WHOLE_SIZE, 0, &mapped));

        VkBufferDeviceAddressInfo addressInfo = {};
        addressInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
        addressInfo.buffer = owner->buffer;

        const VkDeviceAddress address = vkGetBufferDeviceAddress(device->device, &addressInfo);

        return {
            .range = { .cpu = static_cast<byte*>(mapped), .gpu = reinterpret_cast<byte*>(static_cast<uintptr>(address)), .size = byteCount },
            .owner = owner,
        };
    }

    void destroyGpuHeap(const GpuHeap& heap)
    {
        vkUnmapMemory(heap.owner->device->device, heap.owner->memory);
        vkDestroyBuffer(heap.owner->device->device, heap.owner->buffer, nullptr);
        vkFreeMemory(heap.owner->device->device, heap.owner->memory, nullptr);
        delete heap.owner;
    }

    CommandBuffer* beginCommands(Device* device)
    {
        assert(device->activeCommandBuffer < kCommandBufferCount);
        CommandBuffer* cmd = &device->commandBuffers[device->nextCommandBuffer];
        device->nextCommandBuffer = (device->nextCommandBuffer + 1) % kCommandBufferCount;

        VkSemaphoreWaitInfo waitInfo = {};
        waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
        waitInfo.semaphoreCount = 1;
        waitInfo.pSemaphores = &device->retirement;
        waitInfo.pValues = &cmd->retireValue;
        assertVk(vkWaitSemaphores(device->device, &waitInfo, ~0ull));
        assertVk(vkResetCommandPool(device->device, cmd->pool, 0));

        VkCommandBufferBeginInfo beginInfo = {};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        assertVk(vkBeginCommandBuffer(cmd->handle, &beginInfo));
        device->activeCommandBuffer++;

        return cmd;
    }

    void Barrier(CommandBuffer* Cmd, stage Before, access BeforeAccess, stage After, access AfterAccess)
    {
        const VkMemoryBarrier2 MemoryBarrier = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
            .srcStageMask = ToVk(Before),
            .srcAccessMask = ToVk(BeforeAccess),
            .dstStageMask = ToVk(After),
            .dstAccessMask = ToVk(AfterAccess),
        };
        const VkDependencyInfo DependencyInfo = {
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .memoryBarrierCount = 1,
            .pMemoryBarriers = &MemoryBarrier,
        };
        vkCmdPipelineBarrier2(Cmd->handle, &DependencyInfo);
    }

    void BeginRendering(CommandBuffer* cmd, const RenderingDesc& desc)
    {
        assert(desc.colors.size > 0 && desc.colors.size <= kMaxColorAttachment);
        Device* device = cmd->device;
        Swapchain& swapchain = device->swapchain;

        VkRenderingAttachmentInfo attachments[kMaxColorAttachment] = {};
        for (size_t i = 0; i < desc.colors.size; ++i)
        {
            const ColorAttachment& color = desc.colors.data[i];
            if (color.view->swapchainView && !swapchain.imageInGeneral)
            {
                assert(swapchain.acquired && color.view == &swapchain.views[swapchain.imageIndex]);
                const VkImageLayout oldLayout = swapchain.presented[swapchain.imageIndex] ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_UNDEFINED;
                transitionImage(cmd->handle, swapchain.images[swapchain.imageIndex], VK_IMAGE_ASPECT_COLOR_BIT, oldLayout, VK_IMAGE_LAYOUT_GENERAL);
                swapchain.imageInGeneral = true;
            }
            attachments[i] = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = color.view->handle,
                .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
                .loadOp = static_cast<VkAttachmentLoadOp>(color.load),
                .storeOp = static_cast<VkAttachmentStoreOp>(color.store),
                .clearValue = { .color = { .float32 = { color.Clear.r, color.Clear.g, color.Clear.b, color.Clear.a } } },
            };
        }

        const RenderView* area = desc.colors.data[0].view;
        const VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea{ .extent = { .width = area->width, .height = area->height } },
            .layerCount = 1,
            .colorAttachmentCount = static_cast<uint32>(desc.colors.size),
            .pColorAttachments = attachments,
        };
        vkCmdBeginRendering(cmd->handle, &renderingInfo);

        const VkViewport viewport = {
            .width = static_cast<float>(area->width),
            .height = static_cast<float>(area->height),
            .maxDepth = 1.0f,
        };
        vkCmdSetViewportWithCount(cmd->handle, 1, &viewport);

        const VkRect2D scissor = {
            .offset = { .x = 0, .y = 0 },
            .extent = { .width = area->width, .height = area->height },
        };
        vkCmdSetScissorWithCount(cmd->handle, 1, &scissor);
    }

    void EndRendering(CommandBuffer* cmd)
    {
        vkCmdEndRendering(cmd->handle);
    }

    void BindPSO(CommandBuffer* cmd, const PSO* pso)
    {
        vkCmdBindPipeline(cmd->handle, pso->bindPoint, pso->handle);
    }

    void Draw(CommandBuffer* cmd, ByteSpan constants, uint32 vertexCount, uint32 instanceCount, uint32 firstVertex, uint32 firstInstance)
    {
        pushConstants(cmd, constants);
        vkCmdDraw(cmd->handle, vertexCount, instanceCount, firstVertex, firstInstance);
    }

    void Dispatch(CommandBuffer* Cmd, ByteSpan Constants, uint32x3 GroupCount)
    {
        pushConstants(Cmd, Constants);
        vkCmdDispatch(Cmd->handle, GroupCount.x, GroupCount.y, GroupCount.z);
    }

} // namespace leis
