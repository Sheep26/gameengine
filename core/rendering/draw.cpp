#include <vulkan.h>
#include <vulkan/vulkan.h>

#include <rendering.h>
#include <stdexcept>

void drawFrame(vulkan_data_t *vulkan_data) {
    vkWaitForFences(vulkan_data->device, 1, &vulkan_data->inFlightFence, VK_TRUE, UINT64_MAX);
    vkResetFences(vulkan_data->device, 1, &vulkan_data->inFlightFence);

    uint32_t imageIndex;
    vkAcquireNextImageKHR(vulkan_data->device, vulkan_data->swapChain, UINT64_MAX, vulkan_data->imageAvailableSemaphore, VK_NULL_HANDLE, &imageIndex);

    vkResetCommandBuffer(vulkan_data->commandBuffer, /*VkCommandBufferResetFlagBits*/ 0);
    record_command_buffer(vulkan_data->commandBuffer, imageIndex, vulkan_data);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = {vulkan_data->imageAvailableSemaphore};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;

    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &vulkan_data->commandBuffer;

    VkSemaphore signalSemaphores[] = {vulkan_data->renderFinishedSemaphore};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(vulkan_data->graphicsQueue, 1, &submitInfo, vulkan_data->inFlightFence) != VK_SUCCESS)
        throw std::runtime_error("Failed to submit draw command buffer!");

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = {vulkan_data->swapChain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;

    presentInfo.pImageIndices = &imageIndex;
    vkQueuePresentKHR(vulkan_data->presentQueue, &presentInfo);
}