#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace
{
constexpr const char *REQUIRED_DEVICE_EXTENSIONS[] = {VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME};

constexpr VkPhysicalDeviceVulkan11Features REQUIRED_FEATURES_11 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
    .shaderDrawParameters = VK_TRUE, // SV_VertexID
};

constexpr VkPhysicalDeviceVulkan12Features REQUIRED_FEATURES_12 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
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

} // namespace
