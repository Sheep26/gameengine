#ifndef PROJECT_SETTINGS_T_H
#define PROJECT_SETTINGS_T_H

#include <stdint.h>

typedef struct {
    uint16_t width;
    uint16_t height;
} window_settings_t;

typedef struct {
    char appname[128];

    window_settings_t *window;
} project_settings_t;

#endif