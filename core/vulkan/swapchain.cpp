#include <stdexcept>
#include <limits>
#include <algorithm>

#include <vulkan.h>
#include <vulkan/vulkan.h>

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

    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;

    if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount)
        imageCount = swapChainSupport.capabilities.maxImageCount;

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = vulkan_data->surface;

    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;

    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;

    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    QueueFamilyIndices indices = findQueueFamilies(vulkan_data->physicalDevice, vulkan_data);
    uint32_t queueFamilyIndices[] = {indices.graphicsFamily.value(), indices.presentFamily.value()};

    if (indices.graphicsFamily != indices.presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;

        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;

        createInfo.queueFamilyIndexCount = 0; // Optional
        createInfo.pQueueFamilyIndices = nullptr; // Optional
    }

    createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;

    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(vulkan_data->device, &createInfo, nullptr, &vulkan_data->swapChain) != VK_SUCCESS)
        throw std::runtime_error("Failed to create swap chain!");

    vkGetSwapchainImagesKHR(vulkan_data->device, vulkan_data->swapChain, &imageCount, nullptr);
    vulkan_data->swapChainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(vulkan_data->device, vulkan_data->swapChain, &imageCount, vulkan_data->swapChainImages.data());

    vulkan_data->swapChainImageFormat = surfaceFormat.format;
    vulkan_data->swapChainExtent = extent;
}

void recreateSwapChain(vulkan_data_t *vulkan_data) {
    int width = 0, height = 0;
    glfwGetFramebufferSize(vulkan_data->window, &width, &height);

    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(vulkan_data->window, &width, &height);

        glfwWaitEvents();
    }

    vkDeviceWaitIdle(vulkan_data->device);
    cleanupSwapChain(vulkan_data);

    createSwapChain(vulkan_data);
    createImageViews(vulkan_data);
    create_framebuffers(vulkan_data);
}

void cleanupSwapChain(vulkan_data_t *vulkan_data) {
    for (auto framebuffer : vulkan_data->swapChainFramebuffers)
        vkDestroyFramebuffer(vulkan_data->device, framebuffer, nullptr);

    vulkan_data->swapChainImageViews.clear();

    for (auto imageView : vulkan_data->swapChainImageViews)
        vkDestroyImageView(vulkan_data->device, imageView, nullptr);

    vulkan_data->swapChainImageViews.clear();
    vkDestroySwapchainKHR(vulkan_data->device, vulkan_data->swapChain, nullptr);
    vulkan_data->swapChain = VK_NULL_HANDLE;
}