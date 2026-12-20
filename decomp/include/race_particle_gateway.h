#ifndef IGNITION_RACE_PARTICLE_GATEWAY_H
#define IGNITION_RACE_PARTICLE_GATEWAY_H
#include "race_particle_moving_effect.h"
/* Native particle boundaries; no production stubs. The gateway pushes both
 * record and slot even where Ghidra inferred one argument. */
void Race_UpdateWreckParticleType7(SceneryParticle *, int32_t); /* race_vehicle_wreck.c */
void Race_UpdateWreckParticle(SceneryParticle *, int32_t);
void Race_UpdateCheckpointCollisions(void);
void Race_UpdateDynamicSourceVolumes(void);
void Race_SpawnEnvironmentalParticles(void);
void Race_SpawnScenerySourceParticles(void);
void Race_SpawnEliminationParticles(int32_t);
void Race_UpdateSceneryParticles(void);
#endif
