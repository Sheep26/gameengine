#include <vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <stdexcept>
#include <iostream>
#include <map>

#include "vulkan/vulkan.h"
#include "GLFW/glfw3.h"

#define GLFW_INCLUDE_VULKAN

vulkan_data_t *init_vulkan(project_settings_t *settings) {
    vulkan_data_t *vulkan_data = (vulkan_data_t *) calloc(1, sizeof(vulkan_data_t));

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

bool is_device_suitable(VkPhysicalDevice device) {
    VkPhysicalDeviceProperties deviceProperties;
    VkPhysicalDeviceFeatures deviceFeatures;
    vkGetPhysicalDeviceProperties(device, &deviceProperties);
    vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

    return deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && deviceFeatures.geometryShader;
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
        if (is_device_suitable(device)) {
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
}

void cleanup_vulkan(vulkan_data_t *vulkan_data) {
    vkDestroyInstance(vulkan_data->instance, nullptr);
    // glfwDestroyWindow(vulkan_data->window);
    glfwTerminate();

    free(vulkan_data);
}