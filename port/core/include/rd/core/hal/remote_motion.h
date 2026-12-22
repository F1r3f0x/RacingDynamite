#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdRemoteMotion {
    double x, z, vx, vz, y, ground;
    int32_t airborne, impact, received;
} RdRemoteMotion;
void rd_remote_motion(RdRemoteMotion *car);
#ifdef __cplusplus
}
#endif
