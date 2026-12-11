#include <vulkan.h>
#include <vulkan/vulkan.h>

#include <rendering.h>
#include <stdexcept>

void drawFrame(vulkan_data_t *vulkan_data) {
    vkWaitForFences(vulkan_data->device, 1, &vulkan_data->inFlightFences[vulkan_data->currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(vulkan_data->device, vulkan_data->swapChain, UINT64_MAX, vulkan_data->imageAvailableSemaphores[vulkan_data->currentFrame], VK_NULL_HANDLE, &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapChain(vulkan_data);

        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
        throw std::runtime_error("Failed to acquire swap chain image!");

    vkResetFences(vulkan_data->device, 1, &vulkan_data->inFlightFences[vulkan_data->currentFrame]);

    vkResetCommandBuffer(vulkan_data->commandBuffers[vulkan_data->currentFrame], /*VkCommandBufferResetFlagBits*/ 0);
    record_command_buffer(vulkan_data->commandBuffers[vulkan_data->currentFrame], imageIndex, vulkan_data);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = {vulkan_data->imageAvailableSemaphores[vulkan_data->currentFrame]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;

    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &vulkan_data->commandBuffers[vulkan_data->currentFrame];

    VkSemaphore signalSemaphores[] = {vulkan_data->renderFinishedSemaphores[vulkan_data->currentFrame]};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(vulkan_data->graphicsQueue, 1, &submitInfo, vulkan_data->inFlightFences[vulkan_data->currentFrame]) != VK_SUCCESS)
        throw std::runtime_error("Failed to submit draw command buffer!");

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = {vulkan_data->swapChain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;

    presentInfo.pImageIndices = &imageIndex;
    result = vkQueuePresentKHR(vulkan_data->presentQueue, &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || vulkan_data->framebufferResized) {
        vulkan_data->framebufferResized = false;

        recreateSwapChain(vulkan_data);
    } else if (result != VK_SUCCESS)
        throw std::runtime_error("Failed to present swap chain image!");

    vulkan_data->currentFrame = (vulkan_data->currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}