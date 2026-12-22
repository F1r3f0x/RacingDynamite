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
typedef struct RdHudPanels {
    double level;
    int flash, icon, start;
} RdHudPanels;
RdHudPanels rd_hud_panels(int gear, double level, int active, double power, int flash,
                          double delta, double countdown, double elapsed, int paused, int network);
// Two 12-word LISA triangles for layouts 0 through 2.
void rd_hud_bar(uint32_t packets[24], const int32_t *coordinates, int layout,
                int right, int bottom, double power);
float rd_hud_random(uint32_t *seed);
RdHudBounds rd_hud_bounds(int x, int y, int end_x, int end_y, double vibration,
                          int paused, uint32_t *seed);
void rd_hud_speed(char text[16], double speed);
void rd_hud_needle(double *angle, double rpm, int x, int y, int base, int radius, int points[6]);
#ifdef __cplusplus
}
#endif
