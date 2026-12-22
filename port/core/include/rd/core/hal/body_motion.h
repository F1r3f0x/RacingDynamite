#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct RdLandingParticle {
    int32_t type, pos_x, pos_y, pos_z, vel_x, vel_y, vel_z, drag;
} RdLandingParticle;

typedef struct RdVerticalBody {
    double x, y, z, vy, rear_x, rear_z, speed, ground, previous;
    int32_t material, airborne, raised, impact, signal, finished, follow;
    int32_t wreck, water, volume, count;
    RdLandingParticle particles[2];
    double other_height;
} RdVerticalBody;

typedef struct RdBodyLean {
    double dx, dz, previous_dx, previous_dz, yaw, lateral, longitudinal;
} RdBodyLean;

void rd_vertical_body(RdVerticalBody *body);
void rd_visual_angles(int32_t spin, double pitch, double roll, double lateral, double longitudinal,
                      double *body_pitch, double *body_roll);
void rd_body_lean(RdBodyLean *body);
void rd_attachment(double lateral, double longitudinal, int32_t vertices[9]);

#ifdef __cplusplus
}
#endif
