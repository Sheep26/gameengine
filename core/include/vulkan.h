#ifndef VULKAN_H
#define VULKAN_H

#include <project_settings_t.h>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#define VULKAN_SUCCESS 0
#define VULKAN_FAILED_INSTANCE_ERR 3

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    VkInstance instance;

    // Physical device
    VkPhysicalDevice physicalDevice;
    VkPhysicalDeviceProperties physicalDeviceProperties;
    VkPhysicalDeviceFeatures physicalDeviceFeatures;

    // Logical device
    VkDevice device;
    VkQueue graphicsQueue;
    VkQueue presentQueue;

    // Window
    GLFWwindow* window;
    VkSurfaceKHR surface;

    uint16_t status;
} vulkan_data_t;

// Init + window surface
vulkan_data_t *init_vulkan(project_settings_t *settings);
void create_window_surface(vulkan_data_t *vulkan_data);

// Device
void pick_physical_device(vulkan_data_t *vulkan_data);
void create_logical_device(vulkan_data_t *vulkan_data);

// Swap chain
void createSwapChain(vulkan_data_t *vulkan_data);

void cleanup_vulkan(vulkan_data_t *vulkan_data);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus

#include <optional>
#include <vector>

struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

struct QueueFamilyIndices {
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() {
        return graphicsFamily.has_value();
    }
};

QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, vulkan_data_t *vulkan_data);

// Swap chain
SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, vulkan_data_t *vulkan_data);
VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, vulkan_data_t *vulkan_data);

#endif
#endif