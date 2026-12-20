#ifndef IGNITION_WEATHER_INIT_H
#define IGNITION_WEATHER_INIT_H
#include <stdint.h>
#include "lisa3d.h"
void Race_InitWeather(void);
extern volatile uint32_t g_weatherTick563CF4;
extern int32_t * volatile g_weatherMesh563C30;
extern volatile LisaObjectDescriptor * volatile g_weatherDescriptors553030;
extern volatile uint32_t g_weatherWords563D28[2];
extern volatile uint32_t g_weatherWords563D38[2];
extern volatile uint32_t g_weatherWords525E30[4];
extern volatile int32_t g_weatherVoices525E50[2];
#endif
