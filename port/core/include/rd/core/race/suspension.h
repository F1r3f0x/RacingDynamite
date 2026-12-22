#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct RdSuspension {
    int32_t model, ai, tier, half, airborne, spin, raised, wall;
    int32_t outer[4], material[4], cached[4];
    double outer_height[4], height[4];
    double x0, x1, z0, z1, scale;
    double y, vy, speed, ground, pitch, roll;
    double grip, traction, resistance;
} RdSuspension;

void rd_suspension(RdSuspension *s, int remote);

#ifdef __cplusplus
}
#endif
