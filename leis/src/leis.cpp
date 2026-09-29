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
        constexpr u32 MAX_EXTENSIONS = 512;
        constexpr u32 MAX_LAYERS = 64;
        constexpr u32 MAX_PHYSICAL_DEVICES = 16;
        constexpr u32 MAX_QUEUE_FAMILIES = 64;
        constexpr u32 MAX_SWAPCHAIN_IMAGES = 8;
        constexpr u32 MAX_COLOR_ATTACHMENT = 8;
        constexpr u32 TIMESTAMP_QUERY_COUNT = 16;
        constexpr u32 COMMAND_BUFFER_COUNT = 4;
        constexpr u32 FORMAT_COUNT = static_cast<u32>(Format_Undefined);

        constexpr const char* REQUIRED_DEVICE_EXTENSIONS[3] = {
            VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME,
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME,
        };

        constexpr VkMemoryPropertyFlags HEAP_MEMORY_PROPERTIES = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

        constexpr VkBufferUsageFlags HEAP_BUFFER_USAGE = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

        struct device_functions
        {
            PFN_vkCmdPushDataEXT CmdPushData;
            // PFN_vkWriteResourceDescriptorsEXT WriteResourceDescriptors;
            // PFN_vkWriteSamplerDescriptorsEXT WriteSamplerDescriptors;
            // PFN_vkCmdBindResourceHeapEXT CmdBindResourceHeap;
            // PFN_vkCmdBindSamplerHeapEXT CmdBindSamplerHeap;
            // PFN_vkCmdCopyMemoryToImageKHR CmdCopyMemoryToImage;
            // PFN_vkCmdCopyQueryPoolResultsToMemoryKHR CmdCopyQueryPoolResultsToMemory;
            // PFN_vkCmdDrawIndirect2KHR CmdDrawIndirect;
            // PFN_vkCmdDispatchIndirect2KHR CmdDispatchIndirect;
        };

        struct feature_chain
        {
            VkPhysicalDeviceFeatures2 Core = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
            VkPhysicalDeviceVulkan11Features Vulkan11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES };
            VkPhysicalDeviceVulkan12Features Vulkan12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
            VkPhysicalDeviceVulkan13Features Vulkan13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
            VkPhysicalDeviceVulkan14Features Vulkan14 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES };
            VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR SwapchainMaintenance1 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR };
            VkPhysicalDeviceDescriptorHeapFeaturesEXT DescriptorHeap = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT };

            void Link()
            {
                Core.pNext = &Vulkan11;
                Vulkan11.pNext = &Vulkan12;
                Vulkan12.pNext = &Vulkan13;
                Vulkan13.pNext = &Vulkan14;
                Vulkan14.pNext = &SwapchainMaintenance1;
                SwapchainMaintenance1.pNext = &DescriptorHeap;
                DescriptorHeap.pNext = nullptr;
            }

            feature_chain() = default;
            feature_chain(const feature_chain&) = delete;
            feature_chain& operator=(const feature_chain&) = delete;
            feature_chain(feature_chain&&) = delete;
            feature_chain& operator=(feature_chain&&) = delete;
        };

        const char* ToString(VkResult Result)
        {
            switch (Result)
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

        void RequireVk(VkResult Result)
        {
            if (Result != VK_SUCCESS)
            {
                fprintf(stderr, "Vulkan call failed with %s (%d)\n", ToString(Result), static_cast<s32>(Result));
                abort();
            }
        }

        void AssertVk(VkResult Result)
        {
            assert(Result == VK_SUCCESS);
            (void)Result;
        }

        template<typename T>
        T LoadInstanceProc(VkInstance Instance, const char* Name)
            requires(detail::is_pointer_v<T>)
        {
            return reinterpret_cast<T>(vkGetInstanceProcAddr(Instance, Name));
        }

        template<typename T>
        T LoadDeviceProc(VkDevice Device, const char* Name)
            requires(detail::is_pointer_v<T>)
        {
            return reinterpret_cast<T>(vkGetDeviceProcAddr(Device, Name));
        }

        b32 HasExtension(const VkExtensionProperties* Extensions, u32 Count, const char* Name)
        {
            for (u32 I = 0; I < Count; ++I)
                if (strcmp(Extensions[I].extensionName, Name) == 0)
                    return true;
            return false;
        }

        b32 HasLayer(const VkLayerProperties* Layers, u32 Count, const char* Name)
        {
            for (u32 I = 0; I < Count; ++I)
                if (strcmp(Layers[I].layerName, Name) == 0)
                    return true;
            return false;
        }

#if !defined(NDEBUG)
        VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT Severity, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* CallbackData, void*)
        {
            if (Severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT && CallbackData && CallbackData->pMessage)
                fprintf(stderr, "Leis Validation: %s\n", CallbackData->pMessage);
            return VK_FALSE;
        }
#endif

        const char* CheckPhysicalDevice(VkPhysicalDevice PhysicalDevice, const VkPhysicalDeviceProperties& Properties, VkSurfaceKHR Surface, VkFormat SwapchainFormat, u32& QueueFamily)
        {
            if (Properties.apiVersion < VK_API_VERSION_1_4)
                return "Vulkan 1.4";

            VkExtensionProperties AvailableExtensions[MAX_EXTENSIONS];
            u32 AvailableExtensionCount = MAX_EXTENSIONS;
            vkEnumerateDeviceExtensionProperties(PhysicalDevice, nullptr, &AvailableExtensionCount, AvailableExtensions);
            for (const char* Name : REQUIRED_DEVICE_EXTENSIONS)
                if (!HasExtension(AvailableExtensions, AvailableExtensionCount, Name))
                    return Name;

            feature_chain Features{};
            Features.Link();
            vkGetPhysicalDeviceFeatures2(PhysicalDevice, &Features.Core);
            struct required_feature
            {
                VkBool32 Supported;
                const char* Name;
            };
            const required_feature RequiredFeatures[] = {
                { .Supported = Features.Vulkan11.shaderDrawParameters, .Name = "shaderDrawParameters" },
                { .Supported = Features.Vulkan12.timelineSemaphore, .Name = "timelineSemaphore" },
                { .Supported = Features.Vulkan12.bufferDeviceAddress, .Name = "bufferDeviceAddress" },
                { .Supported = Features.Vulkan12.scalarBlockLayout, .Name = "scalarBlockLayout" },
                { .Supported = Features.Vulkan13.synchronization2, .Name = "synchronization2" },
                { .Supported = Features.Vulkan13.dynamicRendering, .Name = "dynamicRendering" },
                { .Supported = Features.Vulkan14.maintenance5, .Name = "maintenance5" },
                { .Supported = Features.SwapchainMaintenance1.swapchainMaintenance1, .Name = "swapchainMaintenance1" },
                { .Supported = Features.DescriptorHeap.descriptorHeap, .Name = "descriptorHeap" },
            };
            for (const required_feature& Feature : RequiredFeatures)
                if (!Feature.Supported)
                    return Feature.Name;

            VkSurfaceFormatKHR AvailableSurfaceFormats[FORMAT_COUNT];
            u32 AvailableSurfaceFormatCount = FORMAT_COUNT;
            vkGetPhysicalDeviceSurfaceFormatsKHR(PhysicalDevice, Surface, &AvailableSurfaceFormatCount, AvailableSurfaceFormats);
            b32 FormatSupported = false;
            for (u32 I = 0; I < AvailableSurfaceFormatCount; ++I)
                if (AvailableSurfaceFormats[I].format == SwapchainFormat && AvailableSurfaceFormats[I].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                    FormatSupported = true;

            if (!FormatSupported)
                return "Request Swapchain format";

            VkQueueFamilyProperties AvailableFamilies[MAX_QUEUE_FAMILIES];
            u32 AvailableFamilyCount = MAX_QUEUE_FAMILIES;
            vkGetPhysicalDeviceQueueFamilyProperties(PhysicalDevice, &AvailableFamilyCount, AvailableFamilies);
            for (u32 I = 0; I < AvailableFamilyCount; ++I)
            {
                VkBool32 PresentSupported = VK_FALSE;
                AssertVk(vkGetPhysicalDeviceSurfaceSupportKHR(PhysicalDevice, I, Surface, &PresentSupported));
                if ((AvailableFamilies[I].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 && PresentSupported)
                {
                    QueueFamily = I;
                    return nullptr;
                }
            }

            return "Graphics queue that can present";
        }

        b32 FindMemoryType(const VkPhysicalDeviceMemoryProperties& Properties, VkMemoryPropertyFlags Required, u32& MemoryType)
        {
            for (u32 I = 0; I < Properties.memoryTypeCount; ++I)
            {
                const VkMemoryPropertyFlags Flags = Properties.memoryTypes[I].propertyFlags;
                if ((Flags & Required) == Required)
                {

                    MemoryType = I;
                    return true;
                }
            }
            return false;
        }

        constexpr VkFormat ToVk(format Format)
        {
            switch (Format)
            {
            case Format_RGBA8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
            case Format_BGRA8_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
            case Format_D32_FLOAT: return VK_FORMAT_D32_SFLOAT;
            case Format_Undefined: return VK_FORMAT_UNDEFINED;
            }
            return VK_FORMAT_UNDEFINED;
        }

        static_assert(static_cast<s32>(LoadOp_Load) == VK_ATTACHMENT_LOAD_OP_LOAD && static_cast<s32>(LoadOp_Clear) == VK_ATTACHMENT_LOAD_OP_CLEAR && static_cast<s32>(LoadOp_Discard) == VK_ATTACHMENT_LOAD_OP_DONT_CARE);
        static_assert(static_cast<s32>(StoreOp_Store) == VK_ATTACHMENT_STORE_OP_STORE && static_cast<s32>(StoreOp_Discard) == VK_ATTACHMENT_STORE_OP_DONT_CARE);
        static_assert(static_cast<s32>(BlendOp_Add) == VK_BLEND_OP_ADD && static_cast<s32>(BlendOp_Subtract) == VK_BLEND_OP_SUBTRACT && static_cast<s32>(BlendOp_ReverseSubtract) == VK_BLEND_OP_REVERSE_SUBTRACT);
        static_assert(static_cast<s32>(BlendOp_Min) == VK_BLEND_OP_MIN && static_cast<s32>(BlendOp_Max) == VK_BLEND_OP_MAX);
        static_assert(static_cast<s32>(BlendFactor_Zero) == VK_BLEND_FACTOR_ZERO && static_cast<s32>(BlendFactor_One) == VK_BLEND_FACTOR_ONE);
        static_assert(static_cast<s32>(BlendFactor_SrcColor) == VK_BLEND_FACTOR_SRC_COLOR && static_cast<s32>(BlendFactor_OneMinusSrcColor) == VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR);
        static_assert(static_cast<s32>(BlendFactor_DstColor) == VK_BLEND_FACTOR_DST_COLOR && static_cast<s32>(BlendFactor_OneMinusDstColor) == VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR);
        static_assert(static_cast<s32>(BlendFactor_SrcAlpha) == VK_BLEND_FACTOR_SRC_ALPHA && static_cast<s32>(BlendFactor_OneMinusSrcAlpha) == VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);

        constexpr VkBlendFactor ToVk(blend_factor Factor)
        {
            return Factor == BlendFactor_SrcAlphaSaturate ? VK_BLEND_FACTOR_SRC_ALPHA_SATURATE : static_cast<VkBlendFactor>(Factor);
        }

        constexpr VkPipelineStageFlags2 ToVk(stage Stages)
        {
            VkPipelineStageFlags2 Result = 0;
            if (Stages & Stage_Vertex)
                Result |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
            if (Stages & Stage_Fragment)
                Result |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            if (Stages & Stage_ColorOutput)
                Result |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            if (Stages & Stage_Compute)
                Result |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            if (Stages & Stage_Transfer)
                Result |= VK_PIPELINE_STAGE_2_COPY_BIT;
            if (Stages & Stage_AllCommands)
                Result |= VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            return Result;
        };

        constexpr VkAccessFlags2 ToVk(access Accesses)
        {
            VkAccessFlags2 Result = 0;
            if (Accesses & Access_IndirectCommandRead)
                Result |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
            if (Accesses & Access_TransferWrite)
                Result |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
            if (Accesses & Access_ShaderRead)
                Result |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
            if (Accesses & Access_ShaderWrite)
                Result |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            if (Accesses & Access_ColorRead)
                Result |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
            if (Accesses & Access_ColorWrite)
                Result |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            if (Accesses & Access_DepthStencilRead)
                Result |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            if (Accesses & Access_DepthStencilWrite)
                Result |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            return Result;
        }

        void TransitionImage(VkCommandBuffer Cmd, VkImage Image, VkImageAspectFlags Aspect, VkImageLayout OldLayout, VkImageLayout NewLayout)
        {
            const VkImageMemoryBarrier2 Barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
                .oldLayout = OldLayout,
                .newLayout = NewLayout,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = Image,
                .subresourceRange = { .aspectMask = Aspect, .levelCount = 1, .layerCount = 1 },
            };
            const VkDependencyInfo DependencyInfo = {
                .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
                .imageMemoryBarrierCount = 1,
                .pImageMemoryBarriers = &Barrier,
            };
            vkCmdPipelineBarrier2(Cmd, &DependencyInfo);
        }
    } // namespace

    struct present_context
    {
        VkSemaphore Aquired = VK_NULL_HANDLE;
        VkSemaphore Rendered = VK_NULL_HANDLE;
        VkFence Presented = VK_NULL_HANDLE;
        b32 PresentPending = false;
    };

    struct command_buffer
    {
        device* Device = nullptr;
        VkCommandPool Pool = VK_NULL_HANDLE;
        VkCommandBuffer Handle = VK_NULL_HANDLE;
        u64 RetireValue = 0;
        VkQueryPool TimestampPool = VK_NULL_HANDLE;
        VkDeviceAddress TimestampDestinations[TIMESTAMP_QUERY_COUNT] = {};
        u32 TimestampCount = 0;
    };

    struct render_view
    {
        device* Device = nullptr;
        VkImageView Handle = VK_NULL_HANDLE;
        u32 Width = 0;
        u32 Height = 0;
        b32 SwapchainView = false;
    };

    struct swapchain
    {
        format Format = Format_Undefined;
        VkSwapchainKHR Handle = VK_NULL_HANDLE;
        u32 ImageCount = 0;
        u32 ExtentX = 0, ExtentY = 0;
        VkImage Images[MAX_SWAPCHAIN_IMAGES];
        render_view Views[MAX_SWAPCHAIN_IMAGES];
        b32 Presented[MAX_SWAPCHAIN_IMAGES];
        b32 Recreate = false;

        u32 ImageIndex;
        b32 Acquired;
        b32 ImageInGeneral;
    };

    struct pso
    {
        device* Device = nullptr;
        VkPipeline Handle = VK_NULL_HANDLE;
        VkPipelineBindPoint BindPoint = VK_PIPELINE_BIND_POINT_MAX_ENUM;
    };

    struct timeline_semaphore
    {
        device* Device = nullptr;
        VkSemaphore Handle = VK_NULL_HANDLE;
    };

    struct gpu_heap_owner
    {
        device* Device = nullptr;
        VkBuffer Buffer = VK_NULL_HANDLE;
        VkDeviceMemory Memory = VK_NULL_HANDLE;
    };

    struct device
    {
        VkInstance Instance = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT DebugMessenger = VK_NULL_HANDLE;
        PFN_vkDestroyDebugUtilsMessengerEXT DestroyDebugMessenger = VK_NULL_HANDLE;
        VkSurfaceKHR Surface = VK_NULL_HANDLE;
        VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
        VkDevice Device = VK_NULL_HANDLE;
        VkQueue Queue = VK_NULL_HANDLE;
        u32 QueueFamily = 0;
        VkPhysicalDeviceMemoryProperties MemoryProperties = {};
        VkPhysicalDeviceDescriptorHeapPropertiesEXT DescriptorHeapProperties = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT };
        char DeviceName[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE] = {};
        device_caps Caps = {};
        // VkFormatFeatureFlags2 FormatFeatures[FORMAT_COUNT];
        u32 HeapMemoryType = 0;
        // u32 DescriptorHeapMemoryType;
        // u32 ReadbackMemoryType;
        // u32 TextureMemoryType;
        device_functions Fn = {};

        command_buffer CommandBuffers[COMMAND_BUFFER_COUNT] = {};
        u32 NextCommandBuffer = 0;
        u32 ActiveCommandBuffer = 0;
        VkSemaphore Retirement = VK_NULL_HANDLE;
        u64 RetirementValue = 0;
        // VkImage PendingInitializations[MAX_PENDING_INITIALIZATIONS];
        // VkImageAspectFlags PendingAspects[MAX_PENDING_INITIALIZATIONS];
        // u32 PendingInitializationCount;

        swapchain Swapchain = {};
        present_context PresentContexts[MAX_SWAPCHAIN_IMAGES];
        u32 PresentContextCount = 0;
        u32 NextPresentContext;

        device() = default;
        device(const device&) = delete;
        device& operator=(const device&) = delete;

        ~device();
    };

    namespace {
        device_init FailedDeviceInit(device* Device, error Error)
        {
            delete Device;
            return { .Device = nullptr, .Error = Error };
        }

        void DestroySwapchainResources(device* Device, swapchain& Swapchain)
        {
            for (u32 I = 0; I < Device->Swapchain.ImageCount; ++I)
                vkDestroyImageView(Device->Device, Device->Swapchain.Views[I].Handle, nullptr);
            vkDestroySwapchainKHR(Device->Device, Swapchain.Handle, nullptr);
        }

        void RecreateSwapchain(device* Device, VkSurfaceCapabilitiesKHR Capabilities)
        {
            WaitIdle(Device);

            swapchain& Swapchain = Device->Swapchain;

            u32 ImageCount = Device->PresentContextCount < Capabilities.minImageCount ? Capabilities.minImageCount : Device->PresentContextCount;
            if (Capabilities.maxImageCount != 0 && ImageCount > Capabilities.maxImageCount)
                ImageCount = Capabilities.maxImageCount;
            if (ImageCount > MAX_SWAPCHAIN_IMAGES)
                ImageCount = MAX_SWAPCHAIN_IMAGES;

            VkCompositeAlphaFlagsKHR AlphaModes = Capabilities.supportedCompositeAlpha;
            const VkSwapchainCreateInfoKHR SwapchainInfo = {
                .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
                .surface = Device->Surface,
                .minImageCount = ImageCount,
                .imageFormat = ToVk(Device->Swapchain.Format),
                .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
                .imageExtent = Capabilities.currentExtent,
                .imageArrayLayers = 1,
                .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .preTransform = Capabilities.currentTransform,
                .compositeAlpha = (AlphaModes & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) != 0 ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : static_cast<VkCompositeAlphaFlagBitsKHR>(AlphaModes & (0u - AlphaModes)),
                .presentMode = VK_PRESENT_MODE_FIFO_KHR,
                .clipped = VK_TRUE,
                .oldSwapchain = Swapchain.Handle,
            };
            VkSwapchainKHR NewHandle = VK_NULL_HANDLE;
            RequireVk(vkCreateSwapchainKHR(Device->Device, &SwapchainInfo, nullptr, &NewHandle));

            DestroySwapchainResources(Device, Swapchain);

            Device->Swapchain.Handle = NewHandle;
            Device->Swapchain.ExtentX = Capabilities.currentExtent.width;
            Device->Swapchain.ExtentY = Capabilities.currentExtent.height;
            Device->Swapchain.ImageCount = MAX_SWAPCHAIN_IMAGES;
            RequireVk(vkGetSwapchainImagesKHR(Device->Device, Device->Swapchain.Handle, &Device->Swapchain.ImageCount, Device->Swapchain.Images));
            for (u32 I = 0; I < Device->Swapchain.ImageCount; ++I)
            {
                const VkImageViewCreateInfo ViewInfo = {
                    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                    .image = Device->Swapchain.Images[I],
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = ToVk(Device->Swapchain.Format),
                    .subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 },
                };

                render_view& View = Device->Swapchain.Views[I];
                View = { .Device = Device, .Width = Device->Swapchain.ExtentX, .Height = Device->Swapchain.ExtentY, .SwapchainView = true };
                RequireVk(vkCreateImageView(Device->Device, &ViewInfo, nullptr, &View.Handle));
                Device->Swapchain.Presented[I] = false;
            }
            Device->Swapchain.Recreate = false;
        }

        void PushConstants(command_buffer* Cmd, byte_span Constants)
        {
            assert((Constants.Size & 3) == 0 && Constants.Size <= Cmd->Device->Caps.MaxPushDataSize);
            if (Constants.Size)
            {
                const VkPushDataInfoEXT Info = {
                    .sType = VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT,
                    .data = { .address = Constants.Data, .size = Constants.Size },
                };
                Cmd->Device->Fn.CmdPushData(Cmd->Handle, &Info);
            }
        }

    } // namespace

    device::~device()
    {
        if (Device)
        {
            WaitIdle(this);
            DestroySwapchainResources(this, Swapchain);

            for (u32 I = 0; I < PresentContextCount; ++I)
            {
                vkDestroySemaphore(Device, PresentContexts[I].Aquired, nullptr);
                vkDestroySemaphore(Device, PresentContexts[I].Rendered, nullptr);
                vkDestroyFence(Device, PresentContexts[I].Presented, nullptr);
            }
            for (command_buffer& Cmd : CommandBuffers)
            {
                vkDestroyQueryPool(Device, Cmd.TimestampPool, nullptr);
                vkDestroyCommandPool(Device, Cmd.Pool, nullptr);
            }
            vkDestroySemaphore(Device, Retirement, nullptr);
            vkDestroyDevice(Device, nullptr);
        }

        if (Instance && Surface)
            vkDestroySurfaceKHR(Instance, Surface, nullptr);

#if !defined(NDEBUG)
        if (DebugMessenger && DestroyDebugMessenger)
            DestroyDebugMessenger(Instance, DebugMessenger, nullptr);
#endif
        if (Instance)
            vkDestroyInstance(Instance, nullptr);
    }

    device_init CreateDevice(const device_desc& Desc)
    {
        assert(Desc.Window && Desc.SwapchainFormat != Format_Undefined);
        assert(Desc.DesiredSwapchainImageCount > 0 && Desc.DesiredSwapchainImageCount <= MAX_SWAPCHAIN_IMAGES);

        u32 LoaderVersion = 0;
        if (vkEnumerateInstanceVersion(&LoaderVersion) != VK_SUCCESS || LoaderVersion < VK_API_VERSION_1_4)
        {
            fprintf(stderr, "vkEnumerateInstanceVersion: Vulkan 1.4 is not supported by the Vulkan loader\n");
            return { .Error = Error_Unsupported };
        }

        VkExtensionProperties AvailableExtensions[MAX_EXTENSIONS];
        u32 AvailableExtensionCount = MAX_EXTENSIONS;
        vkEnumerateInstanceExtensionProperties(nullptr, &AvailableExtensionCount, AvailableExtensions);

        const char* Extensions[4] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
            VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
            VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME,
        };
        u32 ExtensionCount = 4;
        for (u32 I = 0; I < ExtensionCount; ++I)
        {
            if (!HasExtension(AvailableExtensions, AvailableExtensionCount, Extensions[I]))
            {
                fprintf(stderr, "CreateDevice: Vulkan loader does not support %s\n", Extensions[I]);
                return { .Error = Error_Unsupported };
            }
        }

        const char* Layers[1] = {};
        u32 LayerCount = 0;

#if !defined(NDEBUG)
        const b32 DebugUtils = HasExtension(AvailableExtensions, AvailableExtensionCount, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        if (DebugUtils)
            Extensions[ExtensionCount++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

        VkLayerProperties AvailableLayers[MAX_LAYERS];
        u32 AvailableLayerCount = MAX_LAYERS;
        vkEnumerateInstanceLayerProperties(&AvailableLayerCount, AvailableLayers);
        if (HasLayer(AvailableLayers, AvailableLayerCount, "VK_LAYER_KHRONOS_validation"))
        {
            Layers[0] = "VK_LAYER_KHRONOS_validation";
            LayerCount = 1;
        }
#endif

        device* Device = new device{};
        Device->Swapchain.Format = Desc.SwapchainFormat;
        Device->PresentContextCount = Desc.DesiredSwapchainImageCount;

        const VkApplicationInfo ApplicationInfo = {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = Desc.ApplicationName,
            .applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
            .pEngineName = "LEIS++",
            .engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
            .apiVersion = VK_API_VERSION_1_4,
        };

#if !defined(NDEBUG)
        const VkDebugUtilsMessengerCreateInfoEXT MessengerInfo = {
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
            .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
            .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
            .pfnUserCallback = DebugCallback,
        };
#endif

        const VkInstanceCreateInfo InstanceInfo = {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
#if !defined(NDEBUG)
            .pNext = DebugUtils ? &MessengerInfo : nullptr,
#endif
            .pApplicationInfo = &ApplicationInfo,
            .enabledLayerCount = LayerCount,
            .ppEnabledLayerNames = Layers,
            .enabledExtensionCount = ExtensionCount,
            .ppEnabledExtensionNames = Extensions,
        };

        if (vkCreateInstance(&InstanceInfo, nullptr, &Device->Instance) != VK_SUCCESS)
        {
            fprintf(stderr, "CreateDevice: vkCreateInstance failed\n");
            return FailedDeviceInit(Device, Error_DriverError);
        }

#if !defined(NDEBUG)
        if (DebugUtils)
        {
            const PFN_vkCreateDebugUtilsMessengerEXT CreateDebugMessenger = LoadInstanceProc<PFN_vkCreateDebugUtilsMessengerEXT>(Device->Instance, "vkCreateDebugUtilsMessengerEXT");
            Device->DestroyDebugMessenger = LoadInstanceProc<PFN_vkDestroyDebugUtilsMessengerEXT>(Device->Instance, "vkDestroyDebugUtilsMessengerEXT");

            if (CreateDebugMessenger(Device->Instance, &MessengerInfo, nullptr, &Device->DebugMessenger) != VK_SUCCESS)
                fprintf(stderr, "CreateDevice CreateDebugMessenger failed\n");
        }
#endif

        const VkWin32SurfaceCreateInfoKHR SurfaceInfo = {
            .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
            .hinstance = GetModuleHandleA(nullptr),
            .hwnd = static_cast<HWND>(Desc.Window),
        };
        RequireVk(vkCreateWin32SurfaceKHR(Device->Instance, &SurfaceInfo, nullptr, &Device->Surface));

        VkPhysicalDevice AvailablePhysicalDevices[MAX_PHYSICAL_DEVICES];
        u32 AvailablePhysicalDeviceCount = MAX_PHYSICAL_DEVICES;
        vkEnumeratePhysicalDevices(Device->Instance, &AvailablePhysicalDeviceCount, AvailablePhysicalDevices);

        VkPhysicalDeviceProperties PhysicalProperties[MAX_PHYSICAL_DEVICES];
        const char* Missing[MAX_PHYSICAL_DEVICES];
        for (u32 I = 0; I < AvailablePhysicalDeviceCount; ++I)
        {
            u32 QueueFamily = 0;
            VkPhysicalDevice PhysicalDevice = AvailablePhysicalDevices[I];
            VkPhysicalDeviceProperties& Properties = PhysicalProperties[I];
            vkGetPhysicalDeviceProperties(PhysicalDevice, &Properties);
            Missing[I] = CheckPhysicalDevice(PhysicalDevice, Properties, Device->Surface, ToVk(Desc.SwapchainFormat), QueueFamily);
            if (Missing[I])
                continue;
            if (!Device->PhysicalDevice || Properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            {
                Device->PhysicalDevice = PhysicalDevice;
                Device->QueueFamily = QueueFamily;
                memcpy(Device->DeviceName, Properties.deviceName, sizeof(Device->DeviceName));
            }
        }
        if (!Device->PhysicalDevice)
        {
            for (u32 I = 0; I < AvailablePhysicalDeviceCount; ++I)
                fprintf(stderr, "CreateDevice: %s does not support %s\n", PhysicalProperties[I].deviceName, Missing[I]);
            fprintf(stderr, "CreateDevice: no GPU supports the required feature set\n");
            return FailedDeviceInit(Device, Error_Unsupported);
        }

        VkPhysicalDeviceProperties2 Properties2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &Device->DescriptorHeapProperties };
        vkGetPhysicalDeviceProperties2(Device->PhysicalDevice, &Properties2);
        Device->Caps.MaxPushDataSize = Device->DescriptorHeapProperties.maxPushDataSize;
        Device->DescriptorHeapProperties.pNext = nullptr;

        vkGetPhysicalDeviceMemoryProperties(Device->PhysicalDevice, &Device->MemoryProperties);
        if (!FindMemoryType(Device->MemoryProperties, HEAP_MEMORY_PROPERTIES, Device->HeapMemoryType))
        {
            fprintf(stderr, "CreateDevice: no memory type is device-local and CPU-visible\n");
            return FailedDeviceInit(Device, Error_Unsupported);
        }

        feature_chain Features;
        Features.Link();
        Features.Vulkan11.shaderDrawParameters = VK_TRUE;
        Features.Vulkan12.timelineSemaphore = VK_TRUE;
        Features.Vulkan12.bufferDeviceAddress = VK_TRUE;
        Features.Vulkan12.scalarBlockLayout = VK_TRUE;
        Features.Vulkan13.synchronization2 = VK_TRUE;
        Features.Vulkan13.dynamicRendering = VK_TRUE;
        Features.Vulkan14.maintenance5 = VK_TRUE;
        Features.SwapchainMaintenance1.swapchainMaintenance1 = VK_TRUE;
        Features.DescriptorHeap.descriptorHeap = VK_TRUE;

        const r32 QueuePriority = 1.0f;
        const VkDeviceQueueCreateInfo QueueInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = Device->QueueFamily,
            .queueCount = 1,
            .pQueuePriorities = &QueuePriority,
        };

        const VkDeviceCreateInfo DeviceInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &Features.Core,
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &QueueInfo,
            .enabledExtensionCount = detail::arrayCount(REQUIRED_DEVICE_EXTENSIONS),
            .ppEnabledExtensionNames = REQUIRED_DEVICE_EXTENSIONS,
        };
        if (vkCreateDevice(Device->PhysicalDevice, &DeviceInfo, nullptr, &Device->Device) != VK_SUCCESS)
        {
            fprintf(stderr, "CreateDevice: vkCreateDevice failed\n");
            return FailedDeviceInit(Device, Error_DriverError);
        }
        vkGetDeviceQueue(Device->Device, Device->QueueFamily, 0, &Device->Queue);

        Device->Fn.CmdPushData = LoadDeviceProc<PFN_vkCmdPushDataEXT>(Device->Device, "vkCmdPushDataEXT");

        if (!Device->Fn.CmdPushData)
        {
            fprintf(stderr, "CreateDevice: driver is missing vkCmdPushDataEXT\n");
            return FailedDeviceInit(Device, Error_DriverError);
        }

        const VkSemaphoreTypeCreateInfo TimelineSemaphoreTypeInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
            .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
        };
        const VkSemaphoreCreateInfo TimelineSemaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = &TimelineSemaphoreTypeInfo,
        };
        RequireVk(vkCreateSemaphore(Device->Device, &TimelineSemaphoreInfo, nullptr, &Device->Retirement));

        for (command_buffer& Cmd : Device->CommandBuffers)
        {
            Cmd.Device = Device;
            const VkCommandPoolCreateInfo PoolInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
                .queueFamilyIndex = Device->QueueFamily,
            };
            RequireVk(vkCreateCommandPool(Device->Device, &PoolInfo, nullptr, &Cmd.Pool));

            const VkCommandBufferAllocateInfo AllocateInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .commandPool = Cmd.Pool,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandBufferCount = 1,
            };
            RequireVk(vkAllocateCommandBuffers(Device->Device, &AllocateInfo, &Cmd.Handle));

            const VkQueryPoolCreateInfo QueryPoolInfo = {
                .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                .queryType = VK_QUERY_TYPE_TIMESTAMP,
                .queryCount = TIMESTAMP_QUERY_COUNT,
            };
            RequireVk(vkCreateQueryPool(Device->Device, &QueryPoolInfo, nullptr, &Cmd.TimestampPool));
        }

        const VkSemaphoreCreateInfo BinarySemaphoreInfo = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
        const VkFenceCreateInfo FenceInfo = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
        for (u32 I = 0; I < Device->PresentContextCount; ++I)
        {
            present_context& Ctx = Device->PresentContexts[I];
            RequireVk(vkCreateSemaphore(Device->Device, &BinarySemaphoreInfo, nullptr, &Ctx.Aquired));
            RequireVk(vkCreateSemaphore(Device->Device, &BinarySemaphoreInfo, nullptr, &Ctx.Rendered));
            RequireVk(vkCreateFence(Device->Device, &FenceInfo, nullptr, &Ctx.Presented));
        }

        Device->Caps.DeviceName = Device->DeviceName;

        return { .Device = Device, .Error = Error_None };
    }

    void DestroyDevice(device* Device)
    {
        delete Device;
    }

    const device_caps& GetDeviceCaps(const device* Device)
    {
        return Device->Caps;
    }

    void WaitIdle(device* Device)
    {
        AssertVk(vkDeviceWaitIdle(Device->Device));
        for (u32 I = 0; I < detail::arrayCount(Device->PresentContexts); ++I)
        {
            present_context& Ctx = Device->PresentContexts[I];
            if (Ctx.PresentPending)
            {
                AssertVk(vkWaitForFences(Device->Device, 1, &Ctx.Presented, VK_TRUE, ~0ull));
                Ctx.PresentPending = false;
            }
        }
    }

    swapchain_frame Acquire(device* Device)
    {
        swapchain& Swapchain = Device->Swapchain;
        assert(!Swapchain.Acquired && Device->ActiveCommandBuffer == 0);

        VkSurfaceCapabilitiesKHR Capabilities = {};
        AssertVk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(Device->PhysicalDevice, Device->Surface, &Capabilities));
        if (Capabilities.currentExtent.width == 0 || Capabilities.currentExtent.height == 0)
            return {};
        if (!Swapchain.Handle || Swapchain.Recreate || Capabilities.currentExtent.width != Swapchain.ExtentX || Capabilities.currentExtent.height != Swapchain.ExtentY)
            RecreateSwapchain(Device, Capabilities);

        present_context& Ctx = Device->PresentContexts[Device->NextPresentContext];
        if (Ctx.PresentPending)
        {
            AssertVk(vkWaitForFences(Device->Device, 1, &Ctx.Presented, VK_TRUE, ~0ull));
            Ctx.PresentPending = false;
        }

        const VkResult Result = vkAcquireNextImageKHR(Device->Device, Swapchain.Handle, ~0ULL, Ctx.Aquired, VK_NULL_HANDLE, &Swapchain.ImageIndex);
        if (Result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            Device->Swapchain.Recreate = true;
            return {};
        }

        Device->Swapchain.Acquired = true;
        Device->Swapchain.ImageInGeneral = false;

        return { .View = &Device->Swapchain.Views[Swapchain.ImageIndex], .ExtentX = Device->Swapchain.ExtentX, .ExtentY = Device->Swapchain.ExtentY };
    }

    void SubmitAndPresent(device* Device, span<command_buffer* const> Cmds, timeline_point Completion)
    {
        swapchain& Swapchain = Device->Swapchain;
        present_context& Ctx = Device->PresentContexts[Device->NextPresentContext];
        assert(Swapchain.Acquired && Cmds.Size > 0 && Cmds.Size == Device->ActiveCommandBuffer);
        assert(Completion.Semaphore && Completion.Semaphore->Device == Device);

        const VkImageLayout OldLayout = Swapchain.ImageInGeneral ? VK_IMAGE_LAYOUT_GENERAL : Swapchain.Presented[Swapchain.ImageIndex] ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_UNDEFINED;
        TransitionImage(Cmds.Data[Cmds.Size - 1]->Handle, Swapchain.Images[Swapchain.ImageIndex], VK_IMAGE_ASPECT_COLOR_BIT, OldLayout, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        AssertVk(vkResetFences(Device->Device, 1, &Ctx.Presented));

        VkCommandBufferSubmitInfo CmdInfos[COMMAND_BUFFER_COUNT] = {};
        Device->RetirementValue++;
        for (size_t I = 0; I < Cmds.Size; ++I)
        {
            command_buffer* Cmd = Cmds.Data[I];
            assert(Cmd->Device == Device);
            AssertVk(vkEndCommandBuffer(Cmd->Handle));
            Cmd->RetireValue = Device->RetirementValue;
            CmdInfos[I] = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = Cmd->Handle };
        }
        Device->ActiveCommandBuffer = 0;

        const VkSemaphoreSubmitInfo WaitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = Ctx.Aquired,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        };

        const VkSemaphoreSubmitInfo SignalInfos[3] = {
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = Completion.Semaphore->Handle,
                .value = Completion.Value,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = Device->Retirement,
                .value = Device->RetirementValue,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = Ctx.Rendered,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
        };

        const VkSubmitInfo2 SubmitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &WaitInfo,
            .commandBufferInfoCount = static_cast<u32>(Cmds.Size),
            .pCommandBufferInfos = CmdInfos,
            .signalSemaphoreInfoCount = 3,
            .pSignalSemaphoreInfos = SignalInfos,
        };
        AssertVk(vkQueueSubmit2(Device->Queue, 1, &SubmitInfo, VK_NULL_HANDLE));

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
            .pSwapchains = &Swapchain.Handle,
            .pImageIndices = &Swapchain.ImageIndex,
        };
        VkResult Result = vkQueuePresentKHR(Device->Queue, &PresentInfo);
        Ctx.PresentPending = true;
        Swapchain.Acquired = false;
        Swapchain.Presented[Swapchain.ImageIndex] = true;
        Device->NextPresentContext = (Device->NextPresentContext + 1) % Device->PresentContextCount;

        if (Result == VK_ERROR_OUT_OF_DATE_KHR || Result == VK_SUBOPTIMAL_KHR)
            Swapchain.Recreate = true;
        else
            AssertVk(Result);
    }

    timeline_semaphore* CreateTimelineSemaphore(device* Device, u64 InitialValue)
    {
        const VkSemaphoreTypeCreateInfo TypeInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
            .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
            .initialValue = InitialValue,
        };
        const VkSemaphoreCreateInfo SemaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = &TypeInfo,
        };
        timeline_semaphore* Result = new timeline_semaphore{ .Device = Device };
        RequireVk(vkCreateSemaphore(Device->Device, &SemaphoreInfo, nullptr, &Result->Handle));
        return Result;
    }

    void DestroyTimelineSemaphore(timeline_semaphore* Semaphore)
    {
        vkDestroySemaphore(Semaphore->Device->Device, Semaphore->Handle, nullptr);
        delete Semaphore;
    }

    void WaitTimeline(timeline_point Point)
    {
        const VkSemaphoreWaitInfo WaitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores = &Point.Semaphore->Handle,
            .pValues = &Point.Value,
        };
        AssertVk(vkWaitSemaphores(Point.Semaphore->Device->Device, &WaitInfo, ~0ull));
    }

    pso* CreateGraphicsPSO(device* Device, const graphics_pso_desc& Desc)
    {
        assert(Desc.ColorTargets.Size > 0 && Desc.ColorTargets.Size <= MAX_COLOR_ATTACHMENT);

        const VkShaderModuleCreateInfo VertModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = Desc.VertexSpirv.Size * sizeof(u32),
            .pCode = Desc.VertexSpirv.Data,
        };
        const VkShaderModuleCreateInfo FragModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = Desc.FragmentSpirv.Size * sizeof(u32),
            .pCode = Desc.FragmentSpirv.Data,
        };
        const VkPipelineShaderStageCreateInfo StageInfo[2] = {
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = &VertModuleInfo,
                .stage = VK_SHADER_STAGE_VERTEX_BIT,
                .pName = "VertexMain",
            },
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = &FragModuleInfo,
                .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                .pName = "FragmentMain",
            },
        };

        const VkPipelineVertexInputStateCreateInfo VertexInputInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        };

        const VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        };

        const VkPipelineViewportStateCreateInfo ViewportInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        };

        const VkPipelineRasterizationStateCreateInfo RasterizationInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = VK_CULL_MODE_NONE,
            .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
            .lineWidth = 1.0f,
        };

        const VkPipelineMultisampleStateCreateInfo MultisampleInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        };

        VkPipelineColorBlendAttachmentState BlendAttachments[MAX_COLOR_ATTACHMENT] = {};
        VkFormat ColorFormats[MAX_COLOR_ATTACHMENT] = {};
        for (size_t I = 0; I < Desc.ColorTargets.Size; ++I)
        {
            const color_target_desc& Target = Desc.ColorTargets.Data[I];
            BlendAttachments[I] = {
                .blendEnable = Target.Blend.Enabled ? VK_TRUE : VK_FALSE,
                .srcColorBlendFactor = ToVk(Target.Blend.Color.Src),
                .dstColorBlendFactor = ToVk(Target.Blend.Color.Dst),
                .colorBlendOp = static_cast<VkBlendOp>(Target.Blend.Color.Op),
                .srcAlphaBlendFactor = ToVk(Target.Blend.Alpha.Src),
                .dstAlphaBlendFactor = ToVk(Target.Blend.Alpha.Dst),
                .alphaBlendOp = static_cast<VkBlendOp>(Target.Blend.Alpha.Op),
                .colorWriteMask = Target.WriteMask,
            };
            ColorFormats[I] = ToVk(Target.Format);
        }
        const VkPipelineColorBlendStateCreateInfo ColorBlendInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = static_cast<u32>(Desc.ColorTargets.Size),
            .pAttachments = BlendAttachments,
        };

        const VkPipelineDepthStencilStateCreateInfo DepthStencilInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        };

        const VkDynamicState DynamicStates[2] = {
            VK_DYNAMIC_STATE_VIEWPORT_WITH_COUNT,
            VK_DYNAMIC_STATE_SCISSOR_WITH_COUNT,
        };

        const VkPipelineDynamicStateCreateInfo DynamicInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = 2,
            .pDynamicStates = DynamicStates,
        };

        const VkPipelineRenderingCreateInfo RenderingInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = static_cast<u32>(Desc.ColorTargets.Size),
            .pColorAttachmentFormats = ColorFormats,
        };

        const VkPipelineCreateFlags2CreateInfo FlagInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
            .pNext = &RenderingInfo,
            .flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT,
        };

        const VkGraphicsPipelineCreateInfo PipelineInfo = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = &FlagInfo,
            .stageCount = 2,
            .pStages = StageInfo,
            .pVertexInputState = &VertexInputInfo,
            .pInputAssemblyState = &InputAssemblyInfo,
            .pViewportState = &ViewportInfo,
            .pRasterizationState = &RasterizationInfo,
            .pMultisampleState = &MultisampleInfo,
            .pDepthStencilState = &DepthStencilInfo,
            .pColorBlendState = &ColorBlendInfo,
            .pDynamicState = &DynamicInfo,
            .basePipelineIndex = -1,
        };

        VkPipeline Pipeline = VK_NULL_HANDLE;
        const VkResult Result = vkCreateGraphicsPipelines(Device->Device, nullptr, 1, &PipelineInfo, nullptr, &Pipeline);
        if (Result != VK_SUCCESS)
        {
            fprintf(stderr, "CreateGraphicsPSO: vkCreateGraphicsPipelines failed with %s (%d)\n", ToString(Result), static_cast<s32>(Result));
            return nullptr;
        }

        return new pso{ .Device = Device, .Handle = Pipeline, .BindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS };
    }

    pso* CreateComputePSO(device* Device, const compute_pso_desc& Desc)
    {
        const VkShaderModuleCreateInfo ComputeModuleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = Desc.ComputeSpirv.Size * sizeof(u32),
            .pCode = Desc.ComputeSpirv.Data,
        };
        const VkPipelineShaderStageCreateInfo StageInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext = &ComputeModuleInfo,
            .stage = VK_SHADER_STAGE_COMPUTE_BIT,
            .pName = "ComputeMain",
        };
        const VkPipelineCreateFlags2CreateInfo FlagsInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
            .flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT,
        };
        const VkComputePipelineCreateInfo PipelineInfo = {
            .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
            .pNext = &FlagsInfo,
            .stage = StageInfo,
            .basePipelineIndex = -1,
        };
        VkPipeline Pipeline = VK_NULL_HANDLE;
        const VkResult Result = vkCreateComputePipelines(Device->Device, VK_NULL_HANDLE, 1, &PipelineInfo, nullptr, &Pipeline);
        if (Result != VK_SUCCESS)
        {
            fprintf(stderr, "CreateComputePSO: vkCreateComputePipelines failed with %s (%d)\n", ToString(Result), static_cast<s32>(Result));
            return nullptr;
        }

        return new pso{ .Device = Device, .Handle = Pipeline, .BindPoint = VK_PIPELINE_BIND_POINT_COMPUTE };
    }

    void DestroyPSO(pso* PSO)
    {
        vkDestroyPipeline(PSO->Device->Device, PSO->Handle, nullptr);
        delete PSO;
    }

    gpu_heap CreateGpuHeap(device* Device, u64 ByteCount)
    {
        assert(ByteCount > 0);
        gpu_heap_owner* Owner = new gpu_heap_owner{ .Device = Device };

        const VkBufferCreateInfo BufferInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = static_cast<VkDeviceSize>(ByteCount),
            .usage = HEAP_BUFFER_USAGE,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };
        RequireVk(vkCreateBuffer(Device->Device, &BufferInfo, nullptr, &Owner->Buffer));

        VkMemoryRequirements MemoryRequirement = {};
        vkGetBufferMemoryRequirements(Device->Device, Owner->Buffer, &MemoryRequirement);
        assert(MemoryRequirement.memoryTypeBits & (1u << Device->HeapMemoryType));

        const VkMemoryAllocateFlagsInfo AllocateFlags = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,
            .flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT,
        };
        const VkMemoryAllocateInfo AllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext = &AllocateFlags,
            .allocationSize = MemoryRequirement.size,
            .memoryTypeIndex = Device->HeapMemoryType,
        };
        RequireVk(vkAllocateMemory(Device->Device, &AllocateInfo, nullptr, &Owner->Memory));

        RequireVk(vkBindBufferMemory(Device->Device, Owner->Buffer, Owner->Memory, 0));

        void* Mapped;
        RequireVk(vkMapMemory(Device->Device, Owner->Memory, 0, VK_WHOLE_SIZE, 0, &Mapped));

        const VkBufferDeviceAddressInfo AddressInfo = { .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, .buffer = Owner->Buffer };
        const VkDeviceAddress Address = vkGetBufferDeviceAddress(Device->Device, &AddressInfo);

        return {
            .Range = { .Cpu = static_cast<byte*>(Mapped), .Gpu = reinterpret_cast<byte*>(static_cast<uintptr>(Address)), .Size = ByteCount },
            .Owner = Owner,
        };
    }

    void DestroyGpuHeap(const gpu_heap& Heap)
    {
        vkUnmapMemory(Heap.Owner->Device->Device, Heap.Owner->Memory);
        vkDestroyBuffer(Heap.Owner->Device->Device, Heap.Owner->Buffer, nullptr);
        vkFreeMemory(Heap.Owner->Device->Device, Heap.Owner->Memory, nullptr);
        delete Heap.Owner;
    }

    command_buffer* BeginCommands(device* Device)
    {
        assert(Device->ActiveCommandBuffer < COMMAND_BUFFER_COUNT);
        command_buffer* Cmd = &Device->CommandBuffers[Device->NextCommandBuffer];
        Device->NextCommandBuffer = (Device->NextCommandBuffer + 1) % COMMAND_BUFFER_COUNT;

        const VkSemaphoreWaitInfo WaitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores = &Device->Retirement,
            .pValues = &Cmd->RetireValue,
        };
        AssertVk(vkWaitSemaphores(Device->Device, &WaitInfo, ~0ull));
        AssertVk(vkResetCommandPool(Device->Device, Cmd->Pool, 0));

        const VkCommandBufferBeginInfo BeginInfo = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
        AssertVk(vkBeginCommandBuffer(Cmd->Handle, &BeginInfo));
        Device->ActiveCommandBuffer++;

        return Cmd;
    }

    void Barrier(command_buffer* Cmd, stage Before, access BeforeAccess, stage After, access AfterAccess)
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
        vkCmdPipelineBarrier2(Cmd->Handle, &DependencyInfo);
    }

    void BeginRendering(command_buffer* Cmd, const rendering_desc& Desc)
    {
        assert(Desc.Colors.Size > 0 && Desc.Colors.Size <= MAX_COLOR_ATTACHMENT);
        device* Device = Cmd->Device;
        swapchain& Swapchain = Device->Swapchain;

        VkRenderingAttachmentInfo Attachments[MAX_COLOR_ATTACHMENT] = {};
        for (size_t I = 0; I < Desc.Colors.Size; ++I)
        {
            const color_attachment& Color = Desc.Colors.Data[I];
            if (Color.View->SwapchainView && !Swapchain.ImageInGeneral)
            {
                assert(Swapchain.Acquired && Color.View == &Swapchain.Views[Swapchain.ImageIndex]);
                const VkImageLayout OldLayout = Swapchain.Presented[Swapchain.ImageIndex] ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_UNDEFINED;
                TransitionImage(Cmd->Handle, Swapchain.Images[Swapchain.ImageIndex], VK_IMAGE_ASPECT_COLOR_BIT, OldLayout, VK_IMAGE_LAYOUT_GENERAL);
                Swapchain.ImageInGeneral = true;
            }
            Attachments[I] = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = Color.View->Handle,
                .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
                .loadOp = static_cast<VkAttachmentLoadOp>(Color.Load),
                .storeOp = static_cast<VkAttachmentStoreOp>(Color.Store),
                .clearValue = { .color = { .float32 = { Color.Clear.r, Color.Clear.g, Color.Clear.b, Color.Clear.a } } },
            };
        }

        const render_view* Area = Desc.Colors.Data[0].View;
        const VkRenderingInfo RenderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea{ .extent = { .width = Area->Width, .height = Area->Height } },
            .layerCount = 1,
            .colorAttachmentCount = static_cast<u32>(Desc.Colors.Size),
            .pColorAttachments = Attachments,
        };
        vkCmdBeginRendering(Cmd->Handle, &RenderingInfo);

        const VkViewport Viewport = {
            .width = static_cast<r32>(Area->Width),
            .height = static_cast<r32>(Area->Height),
            .maxDepth = 1.0f,
        };
        vkCmdSetViewportWithCount(Cmd->Handle, 1, &Viewport);

        const VkRect2D Scissor = {
            .offset = { .x = 0, .y = 0 },
            .extent = { .width = Area->Width, .height = Area->Height },
        };
        vkCmdSetScissorWithCount(Cmd->Handle, 1, &Scissor);
    }

    void EndRendering(command_buffer* Cmd)
    {
        vkCmdEndRendering(Cmd->Handle);
    }

    void BindPSO(command_buffer* Cmd, const pso* PSO)
    {
        vkCmdBindPipeline(Cmd->Handle, PSO->BindPoint, PSO->Handle);
    }

    void Draw(command_buffer* Cmd, byte_span Constants, u32 VertexCount, u32 InstanceCount, u32 FirstVertex, u32 FirstInstance)
    {
        PushConstants(Cmd, Constants);
        vkCmdDraw(Cmd->Handle, VertexCount, InstanceCount, FirstVertex, FirstInstance);
    }

    void Dispatch(command_buffer* Cmd, byte_span Constants, uint32x3 GroupCount)
    {
        PushConstants(Cmd, Constants);
        vkCmdDispatch(Cmd->Handle, GroupCount.x, GroupCount.y, GroupCount.z);
    }

} // namespace leis
