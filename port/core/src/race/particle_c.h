#pragma once
#include <stdint.h>
#include "../../../../decomp/include/scenery_particle.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double x, y, z, vx, vz, pitch, yaw, roll;
    int32_t rear;
} RdTrailCar;
int rd_pursuit_trail(const RdTrailCar *car, uint32_t *seed, SceneryParticle packets[3]);
int rd_environment_source(int32_t kind, int32_t *timer, const int32_t position[3],
                          int smoke, int detail, int mode, int32_t position_flag,
                          uint32_t *seed, SceneryParticle *particle);

int rd_texture_tick(int32_t track, float *timer);

typedef struct {
    double x, y, z, yaw, speed;
    double corner_x[4], corner_z[4];
    int32_t controller, airborne, ticks, current[4], recent[4];
} RdWaterSpray;

int rd_water_spray(RdWaterSpray *car, uint32_t *seed, SceneryParticle out[2]);

typedef struct RdWheelEffects {
    double x, y, z, vx, vz, yaw, speed;
    double rear[2], front[2];
    int32_t wrecked, submerged, rolling, force_dirt, dirt_contact;
    int32_t airborne, landing, surface[4], wheel_x[4], wheel_z[4];
} RdWheelEffects;

// Four pairs of dirt particles, four landing puffs and one tire sprite.
int rd_wheel_effects(RdWheelEffects *car, uint32_t *seed, SceneryParticle out[13],
                     void *ctx, int (*skids)(void *));
int rd_particle_admit(int32_t kind, int32_t x, int32_t z, double leader_x, double leader_z,
                      double second_x, double second_z, int split, double timer, int prompt,
                      uint32_t *work_out);
int32_t rd_particle_priority(int32_t kind);
uint32_t rd_particle_slot(int32_t kind, int32_t x, int32_t z, double leader_x, double leader_z,
                          double second_x, double second_z, int split, double timer, int prompt,
                          const void *pool, int (*type_at)(const void *, uint32_t));
#ifdef __cplusplus
}
#endif
