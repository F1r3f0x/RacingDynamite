#pragma once
#include <rd/core/gfx/hud_layout.h>

#ifdef __cplusplus
extern "C" {
#endif

void rd_viewport_orbit(double position[3], double rotation[3], double x, double y, double z, double heading);
void rd_viewport_flyby(double position[3], double rotation[3], int track, int angle, double elapsed);
double rd_viewport_zoom(float *phase);
int rd_viewport_results(int split, int first, int second, double finish, int trial_limit, int debug_camera);
int32_t rd_viewport_arrow(double countdown);
int32_t rd_viewport_background(uint8_t *pixels, int32_t width, int32_t height,
                               const RdPlayerView views[2], int32_t split, int32_t orbit,
                               int32_t track, int32_t section, int32_t projection);
void rd_viewport_divider(uint8_t *pixels, int32_t width, int32_t height);

#ifdef __cplusplus
}
#endif
