#ifndef VULKAN_H
#define VULKAN_H

#include <project_settings_t.h>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#define MAX_FRAMES_IN_FLIGHT 2

#ifdef __cplusplus
#include <vector>
#endif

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

    // Swapchain
    VkSwapchainKHR swapChain;
    VkFormat swapChainImageFormat;
    VkExtent2D swapChainExtent;

    // Drawing
    VkPipeline graphicsPipeline;
    VkPipelineLayout pipelineLayout;
    VkRenderPass renderPass;

    VkCommandPool commandPool;

    uint32_t currentFrame;

#ifdef __cplusplus
    std::vector<VkImage> swapChainImages;
    std::vector<VkImageView> swapChainImageViews;
    std::vector<VkFramebuffer> swapChainFramebuffers;

    std::vector<VkCommandBuffer> commandBuffers;
    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence> inFlightFences;
#endif
} vulkan_data_t;

// Init + window surface
vulkan_data_t *init_vulkan(project_settings_t *settings);
void create_window_surface(vulkan_data_t *vulkan_data);

// Device
void pick_physical_device(vulkan_data_t *vulkan_data);
void create_logical_device(vulkan_data_t *vulkan_data);

// Presentation
void createSwapChain(vulkan_data_t *vulkan_data);
void createImageViews(vulkan_data_t *vulkan_data);

// Drawing
void create_graphics_pipeline(vulkan_data_t *vulkan_data);
void create_render_pass(vulkan_data_t *vulkan_data);

void create_framebuffers(vulkan_data_t *vulkan_data);
void create_command_pool(vulkan_data_t *vulkan_data);

void create_command_buffer(vulkan_data_t *vulkan_data);
void record_command_buffer(VkCommandBuffer commandBuffer, uint32_t imageIndex, vulkan_data_t *vulkan_data);

// Synchronization
void create_sync_objects(vulkan_data_t *vulkan_data);

// Clean up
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

// Graphics pipeline
VkShaderModule create_shader_module(vulkan_data_t *vulkan_data, const std::vector<char>& code);

#endif
#endif