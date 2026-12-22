#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    double speed, angle, rear_x, rear_z;
    int32_t gear, counter, limit, ai;
    int32_t sounds;
    float sound_x, sound_z;
    int32_t finished, finish_gate, rank, count;
    double finish_time, elapsed, countdown;
    int32_t drift_mode, event_2f8;
} RdTransmission;

typedef struct {
    int32_t model, gear, tier, controller, device, game_mode, boost;
    int32_t finished, gate, count, position, rank, adjustment;
    int32_t airborne, skidding, limited, skid_ticks, bonus, ticks, high;
    double speed, slip, angle, finish_time, seconds, elapsed, countdown;
    double rank_boost, last_boost, force, rpm;
} RdPowertrain;

typedef struct {
    int32_t model, kind, override_8;
    double control_a8, filtered_b0, speed, scale_148, steering;
} RdSteering;

void rd_steer(RdSteering *s, int32_t delta_time);
void rd_powertrain(RdPowertrain *s, const int16_t *curve, int32_t throttle, int32_t mode);
extern const int32_t rd_torque_parameters[12][3][8];
void rd_select_gear(RdTransmission *s, const int16_t *first, const int16_t *second);
void rd_brake(RdTransmission *s, int32_t progress);
void rd_drive_direction(RdTransmission *s, int32_t first, int32_t second);
#ifdef __cplusplus
}
#endif
