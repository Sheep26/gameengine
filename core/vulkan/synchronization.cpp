#include <vulkan.h>
#include <vulkan/vulkan.h>

#include <stdexcept>

void create_sync_objects(vulkan_data_t *vulkan_data) {
    vulkan_data->imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    vulkan_data->renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    vulkan_data->inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        if (vkCreateSemaphore(vulkan_data->device, &semaphoreInfo, nullptr, &vulkan_data->imageAvailableSemaphores[i]) != VK_SUCCESS || vkCreateSemaphore(vulkan_data->device, &semaphoreInfo, nullptr, &vulkan_data->renderFinishedSemaphores[i]) != VK_SUCCESS || vkCreateFence(vulkan_data->device, &fenceInfo, nullptr, &vulkan_data->inFlightFences[i]) != VK_SUCCESS)
            throw std::runtime_error("failed to create synchronization objects for a frame!");
}