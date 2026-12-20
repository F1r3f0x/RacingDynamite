#ifndef IGNITION_WEATHER_INIT_H
#define IGNITION_WEATHER_INIT_H
#include <stdint.h>
#include "lisa3d.h"
void Race_InitWeather(void);
extern volatile uint32_t g_weatherTick;
extern int32_t * volatile g_weatherMesh;
extern volatile LisaObjectDescriptor * volatile g_weatherDescriptors;
extern volatile uint32_t g_weatherParticleCountersA[2];
extern volatile uint32_t g_weatherParticleCountersB[2];
extern volatile uint32_t g_weatherResetBounds[4];
extern volatile int32_t g_weatherVoices[2];
#endif
