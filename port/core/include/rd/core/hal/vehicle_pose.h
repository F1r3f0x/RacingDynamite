#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdVehiclePose {
    double x, y, z, ground, pitch, yaw, roll, body_pitch, body_roll;
} RdVehiclePose;
typedef struct RdPartPose {
    int32_t position[3], rotation[3];
} RdPartPose;
void rd_name_mesh(uint32_t mesh[14], uint32_t index);
double rd_grid_position(int count, int32_t slot, int32_t x, int32_t y, int32_t z,
                        double angle, double pos[3]);
void rd_vehicle_pose(const RdVehiclePose *car, const int32_t bounds[4], RdPartPose *body,
                     RdPartPose *wheel, RdPartPose *shadow, int32_t output[12]);
double rd_recovery_ease(double fraction);
#ifdef __cplusplus
}
#endif
