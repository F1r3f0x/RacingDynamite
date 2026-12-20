#ifndef IGNITION_RACE_WEATHER_GEOMETRY_H
#define IGNITION_RACE_WEATHER_GEOMETRY_H
#include "weather_init.h"
#include "race_particle_moving_effect.h"
#include "audio.h"
/* These are consumed views, not mesh allocation/capacity declarations. */
typedef struct RaceWeatherMeshHeader { int32_t vertex_count, polygon_count; } RaceWeatherMeshHeader;
typedef char RaceWeatherHeader8[(sizeof(RaceWeatherMeshHeader) == 8) ? 1 : -1];
typedef char RaceWeatherPolygon4[(offsetof(RaceWeatherMeshHeader, polygon_count) == 4) ? 1 : -1];
typedef char RaceWeatherVoiceVolume12[(offsetof(SoundVoice, volume) == 12) ? 1 : -1];
void Race_UpdateWeatherGeometry(void);
#endif
