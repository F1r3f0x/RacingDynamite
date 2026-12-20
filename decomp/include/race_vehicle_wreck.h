#ifndef IGNITION_RACE_VEHICLE_WRECK_H
#define IGNITION_RACE_VEHICLE_WRECK_H
#include "race_particle_moving_effect.h"
#include "race_vehicle_object_update.h"
/* Existing race-owned storage. This owner adds no racer/mesh/scratch arena. */
extern volatile SceneryParticle g_raceParticleScratch;
uint32_t Race_PublishSceneryParticle(const SceneryParticle *particle);
/* Type9 uses texture3, initial frame0, step358 and lifetime31. Its last
 * update reads rectangle floor(31*358/1024)=10, before retiring the particle. */
extern int32_t g_raceCheckpointTextureRects[16][4];
/* The last eleven checkpoint rectangles supply every type-7 wreck quad. */
#define g_raceWreck7Frames (*(int32_t (*)[11][4])&g_raceCheckpointTextureRects[5])

typedef char RaceWreck7Particle100[(sizeof(SceneryParticle) == 100) ? 1 : -1];
typedef char RaceWreck7Vehicle16[(offsetof(SceneryParticle, vel_x) == 16) ? 1 : -1];
typedef char RaceWreck7Age20[(offsetof(SceneryParticle, vel_y) == 20) ? 1 : -1];
typedef char RaceWreck7Lifetime24[(offsetof(SceneryParticle, vel_z) == 24) ? 1 : -1];
typedef char RaceWreck7QuadFrames52[(offsetof(SceneryParticle, rot_y) == 52) ? 1 : -1];
typedef char RaceWreck7QuadTexture56[(offsetof(SceneryParticle, rot_z) == 56) ? 1 : -1];
typedef char RaceWreck7QuadFrame72[(offsetof(SceneryParticle, field_48) == 72) ? 1 : -1];
typedef char RaceWreck7QuadStep76[(offsetof(SceneryParticle, field_4c) == 76) ? 1 : -1];
typedef char RaceWreck7QuadAge80[(offsetof(SceneryParticle, life) == 80) ? 1 : -1];
typedef char RaceWreck7QuadLifetime84[(offsetof(SceneryParticle, field_54) == 84) ? 1 : -1];
void Race_UpdateWreckParticleType7(SceneryParticle *particle, int32_t slot);
#endif
