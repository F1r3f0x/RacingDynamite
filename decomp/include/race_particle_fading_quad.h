#ifndef IGNITION_RACE_PARTICLE_FADING_QUAD_H
#define IGNITION_RACE_PARTICLE_FADING_QUAD_H
#include "race_particle_shapes.h"
typedef char RaceAttachedIndex4[(offsetof(SceneryParticle, pos_x) == 4) ? 1 : -1];
typedef char RaceAttachedAngles8[(offsetof(SceneryParticle, pos_y) == 8) ? 1 : -1];
typedef char RaceAttachedAge32[(offsetof(SceneryParticle, gravity) == 32) ? 1 : -1];
typedef char RaceAttachedLifetime36[(offsetof(SceneryParticle, field_24) == 36) ? 1 : -1];
void Race_UpdateAttachedSpriteParticleType11(SceneryParticle *particle, int32_t slot);
#endif
