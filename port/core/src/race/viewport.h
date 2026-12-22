#pragma once
#include <rd/core/gfx/hud_layout.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double x, y, z, heading, angle;
} RdCameraSource;

// Matches the 200-byte camera record consumed by the Windows viewport.
typedef struct {
    double height, heading, unused[3], reverse_heading, roll, height_offset, pitch, smoothing;
    int32_t minimum_height, distance, scale_x, scale_y;
    double bias, yaw, rear_yaw, forward[3], rear[3], desired, target_pitch, desired_rear, terrain;
} RdVehicleCamera;
void rd_camera_init(RdVehicleCamera *out, const RdCameraSource *drivers, int count,
                    double free_view[6], int32_t *debug);
void rd_camera_intro(RdVehicleCamera *config, const RdCameraSource *racer, double timer);
void rd_viewport_chase(double position[3], double rotation[3], const RdVehicleCamera *cfg,
                       int rear, int secondary);
int rd_viewport_cinematic(int split, int first, int second, double finish, int page);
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
