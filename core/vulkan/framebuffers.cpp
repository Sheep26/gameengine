#include <vulkan.h>
#include <vulkan/vulkan.h>

#include <stdexcept>

void create_framebuffers(vulkan_data_t *vulkan_data) {
    vulkan_data->swapChainFramebuffers.resize(vulkan_data->swapChainImageViews.size());

    for (size_t i = 0; i < vulkan_data->swapChainImageViews.size(); i++) {
        VkImageView attachments[] = { vulkan_data->swapChainImageViews[i] };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = vulkan_data->renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = vulkan_data->swapChainExtent.width;
        framebufferInfo.height = vulkan_data->swapChainExtent.height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(vulkan_data->device, &framebufferInfo, nullptr, &vulkan_data->swapChainFramebuffers[i]) != VK_SUCCESS)
            throw std::runtime_error("failed to create framebuffer!");
    }
}