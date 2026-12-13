#ifndef IGNITION_RACE_PARTICLE_GATEWAY_H
#define IGNITION_RACE_PARTICLE_GATEWAY_H
#include "race_particle_moving_effect.h"
/* Native particle boundaries; no production stubs. The gateway pushes both
 * record and slot even where Ghidra inferred one argument. */
void sub_004307B0(SceneryParticle *, int32_t); /* race_vehicle_wreck.c */
void sub_00432040(SceneryParticle *, int32_t);
void sub_00429A40(void);
void sub_0042AA00(void);
void sub_0042ACB0(void);
void sub_0042B5D0(void);
void sub_00444890(int32_t);
void sub_00434190(void);
#endif
