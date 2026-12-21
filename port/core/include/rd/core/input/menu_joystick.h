#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t present, enabled;
    int16_t axes[2];
    struct { uint8_t bytes[2]; } buttons;
} RdMenuJoystick;

typedef struct {
    int32_t button_a[2], button_b[2], axis_x[2], axis_y[2];
} RdMenuJoystickLatches;

void rd_menu_joysticks(RdMenuJoystick devices[2], RdMenuJoystickLatches *previous,
                       uint32_t page, uint8_t presses[256]);

#ifdef __cplusplus
}
#endif
