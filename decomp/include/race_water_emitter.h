#ifndef IGNITION_RACE_WATER_EMITTER_H
#define IGNITION_RACE_WATER_EMITTER_H
#include "race.h"
#include <stddef.h>
/* Consumed32-byte view at racer+5D8, not the complete racer extent. */
typedef struct RaceWaterSurfaceHistory {
    int32_t current[4];
    int32_t recent[4];
} RaceWaterSurfaceHistory;
typedef char RaceWaterHistorySize32[(sizeof(RaceWaterSurfaceHistory) == 32) ? 1 : -1];
typedef char RaceWaterHistoryRecent16[(offsetof(RaceWaterSurfaceHistory, recent) == 16) ? 1 : -1];
void Race_SpawnWaterSplashParticles(void);
#endif
