#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double height, yaw, reverse_yaw, roll_offset, smoothing_offset;
    int32_t minimum_height, distance;
    double converted_yaw, converted_reverse_yaw;
    double target_x, target_y, target_z, reverse_x, reverse_y, reverse_z;
    double target_yaw, target_pitch, target_reverse_yaw, terrain_offset;
} RdChaseConfig;

typedef struct {
    double x, y, z, yaw, pitch, velocity_delta;
    int32_t state354, state358, state35c, road_index, road_mode;
    int32_t special, pitch_frozen, special_state;
} RdChaseRacer;

int rd_update_chase(RdChaseConfig *cfg, const RdChaseRacer *racer, double countdown,
                    double forward_angle, double reverse_angle, int terrain_class, int shake);

#ifdef __cplusplus
}
#endif
