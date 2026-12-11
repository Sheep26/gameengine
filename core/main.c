#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include <project_settings_t.h>
#include <vulkan.h>

#include <rendering.h>

extern void app_main(project_settings_t *settings, vulkan_data_t *vulkan_data);

int main(void) {
    project_settings_t *settings = calloc(1, sizeof(project_settings_t));
    settings->window = calloc(1, sizeof(window_settings_t));

    // Read project settings
    FILE *file = fopen("project_settings.ini", "r");
    if (!file) return 1;

    char line[256];
    char section[64] = "";

    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;

        if (line[0] == '\0' || line[0] == ';' || line[0] == '#')
            continue;

        if (line[0] == '[')
            sscanf(line, "[%63[^]]]", section);
        else {
            char key[64], value[128];

            if (sscanf(line, "%63[^=]=%127[^\n]", key, value) != 2)
                continue;

            if (strcmp(section, "window") == 0) {
                if (strcmp(key, "width") == 0)
                    settings->window->width = (uint16_t) atoi(value);

                else if (strcmp(key, "height") == 0)
                    settings->window->height = (uint16_t) atoi(value);
            } if (strcmp(section, "global") == 0) {
                if (strcmp(key, "appname") == 0) {
                    strncpy(settings->appname, value, sizeof(settings->appname) - 1);

                    settings->appname[sizeof(settings->appname) - 1] = '\0';
                }
            }
        }
    }

    fclose(file);

    vulkan_data_t *vulkan_data = init_vulkan(settings);
    create_window_surface(vulkan_data);

    pick_physical_device(vulkan_data);
    printf("Picking device %s\n", vulkan_data->physicalDeviceProperties.deviceName);

    create_logical_device(vulkan_data);
    createSwapChain(vulkan_data);
    createImageViews(vulkan_data);

    create_render_pass(vulkan_data);
    create_graphics_pipeline(vulkan_data);
    create_framebuffers(vulkan_data);

    create_command_pool(vulkan_data);
    createVertexBuffer(vulkan_data);
    create_command_buffer(vulkan_data);
    create_sync_objects(vulkan_data);

    // Let the devs code runn.
    app_main(settings, vulkan_data);

    while (!glfwWindowShouldClose(vulkan_data->window)) {
        glfwPollEvents();

        drawFrame(vulkan_data);
    }

    vkDeviceWaitIdle(vulkan_data->device);
    cleanup_vulkan(vulkan_data);
    return 0;
}