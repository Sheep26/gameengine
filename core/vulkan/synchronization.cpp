#include <vulkan.h>
#include <vulkan/vulkan.h>

#include <stdexcept>

void create_sync_objects(vulkan_data_t *vulkan_data) {
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    if (vkCreateSemaphore(vulkan_data->device, &semaphoreInfo, nullptr, &vulkan_data->imageAvailableSemaphore) != VK_SUCCESS || vkCreateSemaphore(vulkan_data->device, &semaphoreInfo, nullptr, &vulkan_data->renderFinishedSemaphore) != VK_SUCCESS || vkCreateFence(vulkan_data->device, &fenceInfo, nullptr, &vulkan_data->inFlightFence) != VK_SUCCESS)
        throw std::runtime_error("Failed to create semaphores!");
}