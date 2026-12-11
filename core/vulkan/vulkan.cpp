#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <map>
#include <cstring>
#include <set>
#include <cstdint>

#ifdef __linux__
    #define VK_USE_PLATFORM_WAYLAND_KHR
    #define GLFW_EXPOSE_NATIVE_WAYLAND
#endif

#define GLFW_INCLUDE_VULKAN

#include <vulkan.h>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

const std::vector<const char*> deviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

static void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
    auto* vulkan_data = static_cast<vulkan_data_t*>(glfwGetWindowUserPointer(window));

    vulkan_data->framebufferResized = true;
}

vulkan_data_t *init_vulkan(project_settings_t *settings) {
    vulkan_data_t *vulkan_data = (vulkan_data_t *) calloc(1, sizeof(vulkan_data_t));
    vulkan_data->currentFrame = 0;
    vulkan_data->framebufferResized = false;

    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    vulkan_data->window = glfwCreateWindow(settings->window->width, settings->window->height, settings->appname, nullptr, nullptr);
    glfwSetWindowUserPointer(vulkan_data->window, vulkan_data);
    glfwSetFramebufferSizeCallback(vulkan_data->window, framebufferResizeCallback);

    // Create vulkan instance.
    VkApplicationInfo appInfo{};

    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = settings->appname;

    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

    appInfo.pEngineName = "No Engine";
    appInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo{};

    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions;

    // Load extensions
    glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    createInfo.enabledExtensionCount = glfwExtensionCount;
    createInfo.ppEnabledExtensionNames = glfwExtensions;
    createInfo.enabledLayerCount = 0;

    VkResult instance_result = vkCreateInstance(&createInfo, nullptr, &vulkan_data->instance);

    // Check if creating the instance succeeded.
    if (instance_result != VK_SUCCESS)
        std::runtime_error("Failed to create vulkan instance.");

    uint32_t extensionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> extensions(extensionCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

    std::cout << "available extensions:\n";

    for (const auto& extension : extensions)
        std::cout << '\t' << extension.extensionName << '\n';

    return vulkan_data;
}

bool check_device_extension_support(VkPhysicalDevice device) {
    uint32_t extensionCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());

    for (const auto& extension : availableExtensions)
        requiredExtensions.erase(extension.extensionName);

    return requiredExtensions.empty();
}

bool is_device_suitable(VkPhysicalDevice device, vulkan_data_t *vulkan_data) {
    QueueFamilyIndices indices = findQueueFamilies(device, vulkan_data);
    bool extensionsSupported = check_device_extension_support(device);

    bool swapChainAdequate = false;

    if (extensionsSupported) {
        SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device, vulkan_data);

        swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
    }

    return indices.isComplete() && extensionsSupported && swapChainAdequate;
}

int rate_device_suitability(VkPhysicalDevice device, VkPhysicalDeviceProperties deviceProperties) {
    int score = 0;

    // Discrete GPUs have a significant performance advantage
    if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
        score += 1000;

    return score;
}

void pick_physical_device(vulkan_data_t *vulkan_data) {
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(vulkan_data->instance, &deviceCount, nullptr);

    if (deviceCount == 0)
        throw std::runtime_error("failed to find GPUs with Vulkan support!");

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(vulkan_data->instance, &deviceCount, devices.data());

    for (const auto& device : devices) {
        if (is_device_suitable(device, vulkan_data)) {
            physicalDevice = device;

            break;
        }
    }

    if (physicalDevice == VK_NULL_HANDLE) // Check if any suitable device was found
        throw std::runtime_error("failed to find a suitable GPU!");

    std::multimap<int, VkPhysicalDevice> candidates;

    for (const auto& device : devices) {
        VkPhysicalDeviceProperties deviceProperties{};
        vkGetPhysicalDeviceProperties(device, &deviceProperties);

        printf("Found device %s\n", deviceProperties.deviceName);

        int score = rate_device_suitability(device, deviceProperties);
        candidates.insert(std::make_pair(score, device));
    }

    // Check if the best candidate is suitable at all
    if (candidates.rbegin()->first > 0)
        physicalDevice = candidates.rbegin()->second;
    else
        throw std::runtime_error("failed to find a suitable GPU!");

    vulkan_data->physicalDevice = physicalDevice;
    vkGetPhysicalDeviceProperties(physicalDevice, &vulkan_data->physicalDeviceProperties);
    vkGetPhysicalDeviceFeatures(physicalDevice, &vulkan_data->physicalDeviceFeatures);
}

QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, vulkan_data_t *vulkan_data) {
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    int i = 0;

    for (const auto& queueFamily : queueFamilies) {
        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, vulkan_data->surface, &presentSupport);

        if (presentSupport)
            indices.presentFamily = i;

        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
            indices.graphicsFamily = i;

        if (indices.isComplete())
            break;

        i++;
    }

    return indices;
}

void create_logical_device(vulkan_data_t *vulkan_data) {
    QueueFamilyIndices indices = findQueueFamilies(vulkan_data->physicalDevice, vulkan_data);
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    std::set<uint32_t> uniqueQueueFamilies = {indices.graphicsFamily.value(), indices.presentFamily.value()};

    float queuePriority = 1.0f;

    for (uint32_t queueFamily : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo queueCreateInfo{};

        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamily;

        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(queueCreateInfo);
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    VkDeviceCreateInfo createInfo{};

    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pQueueCreateInfos = queueCreateInfos.data();

    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pEnabledFeatures = &deviceFeatures;

    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();
    createInfo.enabledLayerCount = 0;

    if (vkCreateDevice(vulkan_data->physicalDevice, &createInfo, nullptr, &vulkan_data->device) != VK_SUCCESS)
        throw std::runtime_error("Failed to create logical device!");

    vkGetDeviceQueue(vulkan_data->device, indices.graphicsFamily.value(), 0, &vulkan_data->graphicsQueue);
    vkGetDeviceQueue(vulkan_data->device, indices.presentFamily.value(), 0, &vulkan_data->presentQueue);
}

void create_window_surface(vulkan_data_t *vulkan_data) {
    if (glfwCreateWindowSurface(vulkan_data->instance, vulkan_data->window, nullptr, &vulkan_data->surface) != VK_SUCCESS)
        throw std::runtime_error("failed to create window surface!");
}

void createImageViews(vulkan_data_t *vulkan_data) {
    vulkan_data->swapChainImageViews.resize(vulkan_data->swapChainImages.size());

    for (size_t i = 0; i < vulkan_data->swapChainImages.size(); i++) {
        VkImageViewCreateInfo createInfo{};

        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = vulkan_data->swapChainImages[i];

        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = vulkan_data->swapChainImageFormat;

        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(vulkan_data->device, &createInfo, nullptr, &vulkan_data->swapChainImageViews[i]) != VK_SUCCESS)
            throw std::runtime_error("Failed to create image views!");
    }
}

uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties, vulkan_data_t *vulkan_data) {
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(vulkan_data->physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
            return i;

    throw std::runtime_error("Failed to find suitable memory type!");
}

void createVertexBuffer(vulkan_data_t *vulkan_data) {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;

    bufferInfo.size = sizeof(vertices[0]) * vertices.size();
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(vulkan_data->device, &bufferInfo, nullptr, &vulkan_data->vertexBuffer) != VK_SUCCESS)
        throw std::runtime_error("failed to create vertex buffer!");

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(vulkan_data->device, vulkan_data->vertexBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, vulkan_data);

    if (vkAllocateMemory(vulkan_data->device, &allocInfo, nullptr, &vulkan_data->vertexBufferMemory) != VK_SUCCESS)
        throw std::runtime_error("Failed to allocate vertex buffer memory!");

    void* data;
    vkBindBufferMemory(vulkan_data->device, vulkan_data->vertexBuffer, vulkan_data->vertexBufferMemory, 0);

    vkMapMemory(vulkan_data->device, vulkan_data->vertexBufferMemory, 0, bufferInfo.size, 0, &data);
    memcpy(data, vertices.data(), (size_t) bufferInfo.size);
    vkUnmapMemory(vulkan_data->device, vulkan_data->vertexBufferMemory);
}

void cleanup_vulkan(vulkan_data_t *vulkan_data) {
    cleanupSwapChain(vulkan_data);
    vkDestroyBuffer(vulkan_data->device, vulkan_data->vertexBuffer, nullptr);
    vkFreeMemory(vulkan_data->device, vulkan_data->vertexBufferMemory, nullptr);

    vkDestroyPipeline(vulkan_data->device, vulkan_data->graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(vulkan_data->device, vulkan_data->pipelineLayout, nullptr);

    vkDestroyRenderPass(vulkan_data->device, vulkan_data->renderPass, nullptr);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(vulkan_data->device, vulkan_data->renderFinishedSemaphores[i], nullptr);
        vkDestroySemaphore(vulkan_data->device, vulkan_data->imageAvailableSemaphores[i], nullptr);
        vkDestroyFence(vulkan_data->device, vulkan_data->inFlightFences[i], nullptr);
    }

    vkDestroyCommandPool(vulkan_data->device, vulkan_data->commandPool, nullptr);

    vkDestroySwapchainKHR(vulkan_data->device, vulkan_data->swapChain, nullptr);
    vkDestroyDevice(vulkan_data->device, nullptr);

    vkDestroySurfaceKHR(vulkan_data->instance, vulkan_data->surface, nullptr);
    vkDestroyInstance(vulkan_data->instance, nullptr);

    glfwDestroyWindow(vulkan_data->window);
    glfwTerminate();

    free(vulkan_data);
}