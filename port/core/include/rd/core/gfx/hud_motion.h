#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// Coordinates use the original exclusive player bounds. The dial draws
// independently of the other instruments, with the speed digits fixed.
typedef struct RdHudBounds {
    int left, top, right, bottom, dial_right, dial_bottom;
} RdHudBounds;
float rd_hud_random(uint32_t *seed);
RdHudBounds rd_hud_bounds(int x, int y, int end_x, int end_y, double vibration,
                          int paused, uint32_t *seed);
void rd_hud_needle(double *angle, double rpm, int x, int y, int base, int radius, int points[6]);
#ifdef __cplusplus
}
#endif
