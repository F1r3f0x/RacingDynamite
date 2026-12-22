#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t index, split, model, controller, finished;
    int32_t active, pending, cooldown, rear, high;
    uint32_t counter, handle, siren;
    double elapsed, rear_x, rear_z;
    double energy, countdown, speed, force, vx, vz;
    double x, y, z, dx, dz, yaw, pitch, roll;
    void *context;
    double (*random)(void *);
    void (*publish)(void *, const uint32_t *);
    int (*live)(void *, uint32_t);
    uint32_t (*spatial)(void *, int, int, int, int, int, float, float);
    void (*stop)(void *, uint32_t);
    uint32_t (*play)(void *, int, int);
} RdTurbo;

void rd_exhaust(RdTurbo *s);
void rd_turbo_step(RdTurbo *s);
void rd_turbo_action(RdTurbo *s, int32_t action);
void rd_turbo_trail(RdTurbo *s);
const int32_t *rd_turbo_uv(int frame);

#ifdef __cplusplus
}
#endif
