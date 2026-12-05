#include <stdio.h>
#include <project_settings_t.h>

void app_main(project_settings_t* settings) {
    printf("%s\n", settings->appname);
}