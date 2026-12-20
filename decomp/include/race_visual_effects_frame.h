#ifndef IGNITION_RACE_VISUAL_EFFECTS_FRAME_H
#define IGNITION_RACE_VISUAL_EFFECTS_FRAME_H
#include "race_state_reset.h"
#include "race_countdown.h"
#include "race_ghost_motion.h"
#include "crt_fmod.h"
/* Authenticated void cdecl callees; bodies remain unsourced, not stubbed. */
void Race_SpawnWaterSplashParticles(void);
void Race_UpdateWeatherGeometry(void);
void Race_UpdateVehicleVisualEffects(void);
extern volatile int32_t g_raceActiveRacerCount;
#endif
