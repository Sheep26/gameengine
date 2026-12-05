#ifndef VULKAN_H
#define VULKAN_H

#include <project_settings_t.h>

#include "vulkan/vulkan.h"
#include "GLFW/glfw3.h"

#define VULKAN_SUCCESS 0
#define VULKAN_FAILED_INSTANCE_ERR 3

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    VkInstance instance;
    VkPhysicalDevice physicalDevice;
    VkPhysicalDeviceProperties physicalDeviceProperties;

    uint16_t status;
} vulkan_data_t;

vulkan_data_t *init_vulkan(project_settings_t *settings);
void cleanup_vulkan(vulkan_data_t *vulkan_data);
void pick_physical_device(vulkan_data_t *vulkan_data);

#ifdef __cplusplus
}
#endif

#endif