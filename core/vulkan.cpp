#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <map>
#include <cstring>
#include <set>
#include <cstdint>
#include <limits>
#include <algorithm>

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

vulkan_data_t *init_vulkan(project_settings_t *settings) {
    vulkan_data_t *vulkan_data = (vulkan_data_t *) calloc(1, sizeof(vulkan_data_t));

    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    vulkan_data->window = glfwCreateWindow(settings->window->width, settings->window->height, settings->appname, nullptr, nullptr);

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

SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, vulkan_data_t *vulkan_data) {
    SwapChainSupportDetails details;

    uint32_t formatCount;
    uint32_t presentModeCount;

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, vulkan_data->surface, &details.capabilities);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, vulkan_data->surface, &formatCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, vulkan_data->surface, &presentModeCount, nullptr);

    if (formatCount != 0) {
        details.formats.resize(formatCount);

        vkGetPhysicalDeviceSurfaceFormatsKHR(device, vulkan_data->surface, &formatCount, details.formats.data());
    }

    if (presentModeCount != 0) {
        details.presentModes.resize(presentModeCount);

        vkGetPhysicalDeviceSurfacePresentModesKHR(device, vulkan_data->surface, &presentModeCount, details.presentModes.data());
    }

    return details;
}

VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) {
    for (const auto& availableFormat : availableFormats) {
        if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB && availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            return availableFormat;
    }

    return availableFormats[0];
}

VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes) {
    for (const auto& availablePresentMode : availablePresentModes) {
        if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR)
            return availablePresentMode;
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, vulkan_data_t *vulkan_data) {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        return capabilities.currentExtent;
    else {
        int width, height;
        glfwGetFramebufferSize(vulkan_data->window, &width, &height);

        VkExtent2D actualExtent = { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };

        actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

        return actualExtent;
    }
}

void createSwapChain(vulkan_data_t *vulkan_data) {
    SwapChainSupportDetails swapChainSupport = querySwapChainSupport(vulkan_data->physicalDevice, vulkan_data);

    VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
    VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
    VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities, vulkan_data);
}

void cleanup_vulkan(vulkan_data_t *vulkan_data) {
    vkDestroyDevice(vulkan_data->device, nullptr);
    vkDestroySurfaceKHR(vulkan_data->instance, vulkan_data->surface, nullptr);
    vkDestroyInstance(vulkan_data->instance, nullptr);

    glfwDestroyWindow(vulkan_data->window);
    glfwTerminate();

    free(vulkan_data);
}