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

extern const int32_t rd_torque_parameters[12][3][8];
void rd_select_gear(RdTransmission *s, const int16_t *first, const int16_t *second);
void rd_brake(RdTransmission *s, int32_t progress);
void rd_drive_direction(RdTransmission *s, int32_t first, int32_t second);
#ifdef __cplusplus
}
#endif
