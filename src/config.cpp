#include "leis/types.h"

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace
{

constexpr u32 MAX_SWAPCHAIN_IMAGE = 8;
constexpr u32 COMMAND_BUFFER_COUNT = 4;
constexpr u32 MAX_TEXTURE_DESCRIPTORS = 16384;
constexpr u32 MAX_SAMPLER_DESCRIPTORS = 16;

constexpr u32 TEXTURE_SET = 0;
constexpr u32 SAMPLER_SET = 1;

constexpr VkBufferUsageFlags UNIVERSAL_BUFFER_USAGE = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
    VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

constexpr VkMemoryPropertyFlags CPU_VISIBLE_REQUIRED = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
constexpr VkMemoryPropertyFlags CPU_VISIBLE_PREFERRED = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
constexpr VkMemoryPropertyFlags GPU_VISIBLE_ONLY = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

constexpr const char *REQUIRED_DEVICE_EXTENSIONS[] = {VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME};

constexpr VkPhysicalDeviceVulkan11Features REQUIRED_FEATURES_11 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
    .shaderDrawParameters = VK_TRUE, // SV_VertexID
};

constexpr VkPhysicalDeviceVulkan12Features REQUIRED_FEATURES_12 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
    .descriptorIndexing = VK_TRUE,
    .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
    .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
    .descriptorBindingPartiallyBound = VK_TRUE, // empty slots are legal
    .runtimeDescriptorArray = VK_TRUE, // Texture2D Textures[]
    .scalarBlockLayout = VK_TRUE, // C-like struct layout shared with Slang (-fvk-use-c-layout)
    .timelineSemaphore = VK_TRUE, // command buffer retirement
    .bufferDeviceAddress = VK_TRUE, // GPU pointers in push constants
};

constexpr VkPhysicalDeviceVulkan13Features REQUIRED_FEATURES_13 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
    .synchronization2 = VK_TRUE, // vkCmdPipelineBarrier2 / vkQueueSubmit2
    .dynamicRendering = VK_TRUE, // no renderpasss
};

constexpr VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR REQUIRED_SWAPCHAIN_MAINTENANCE_1 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR,
    .swapchainMaintenance1 = VK_TRUE,
};

constexpr VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR DESIRED_UNIFIED_IMAGE_LAYOUTS = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR,
    .unifiedImageLayouts = VK_TRUE, // allow a simpler layout, reducing the need to transition between certain specialized layouts.
};

} // namespace
