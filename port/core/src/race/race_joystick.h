#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t paused, selection, prompt, last;
    int32_t page, retry_available, choice, credits;
    int32_t mode, network, trial, demo, limit;
    int32_t x, y, button, previous_x, previous_y;
    int32_t music, screen_size;
    int32_t restart, pending, change_music, clear;
} RdRaceJoystick;

// Query the CD only on a horizontal edge. Zero means unavailable.
void rd_race_joystick(RdRaceJoystick *s, int32_t (*tracks)(void *), void *context);

#ifdef __cplusplus
}
#endif
