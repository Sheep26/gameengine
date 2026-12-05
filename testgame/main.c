#include <stdio.h>
#include <project_settings_t.h>
#include <vulkan.h>

void app_main(project_settings_t *settings, vulkan_data_t *vulkan_data) {
    while (!glfwWindowShouldClose(vulkan_data->window)) {
        glfwPollEvents();
    }
}