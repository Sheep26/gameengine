#ifndef VULKAN_H
#define VULKAN_H

#include <project_settings_t.h>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#define MAX_FRAMES_IN_FLIGHT 2

#ifdef __cplusplus
#include <optional>
#include <vector>
#include <array>
#include <glm/glm.hpp>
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
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;

    uint32_t currentFrame;
    bool framebufferResized;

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
void recreateSwapChain(vulkan_data_t *vulkan_data);

void cleanupSwapChain(vulkan_data_t *vulkan_data);
void createImageViews(vulkan_data_t *vulkan_data);

// Drawing
void create_graphics_pipeline(vulkan_data_t *vulkan_data);
void create_render_pass(vulkan_data_t *vulkan_data);

void create_framebuffers(vulkan_data_t *vulkan_data);
void create_command_pool(vulkan_data_t *vulkan_data);

void create_command_buffer(vulkan_data_t *vulkan_data);
void record_command_buffer(VkCommandBuffer commandBuffer, uint32_t imageIndex, vulkan_data_t *vulkan_data);

void create_sync_objects(vulkan_data_t *vulkan_data);
void createVertexBuffer(vulkan_data_t *vulkan_data);
uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties, vulkan_data_t *vulkan_data);
void cleanup_vulkan(vulkan_data_t *vulkan_data);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus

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


struct Vertex {
    glm::vec2 pos;
    glm::vec3 color;

    static VkVertexInputBindingDescription getBindingDescription() {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(Vertex);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        return bindingDescription;
    }

    static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};

        attributeDescriptions[0].binding = 0;
        attributeDescriptions[0].location = 0;
        attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
        attributeDescriptions[0].offset = offsetof(Vertex, pos);

        attributeDescriptions[1].binding = 0;
        attributeDescriptions[1].location = 1;
        attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributeDescriptions[1].offset = offsetof(Vertex, color);

        return attributeDescriptions;
    }
};

const std::vector<Vertex> vertices = {
    {{0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},
    {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
    {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}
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