#ifndef IGNITION_RACE_ENGINE_VOICE_H
#define IGNITION_RACE_ENGINE_VOICE_H
#include "audio.h"
#include "race_sound_init.h"
#include "lisa3d.h"
#include <stdint.h>
void Race_UpdateEngineVoice(void);
typedef union RaceEngineDouble { double value; uint32_t words[2]; int32_t integer; } RaceEngineDouble;
typedef char RaceEngineInteger0[(offsetof(RaceEngineDouble, integer) == 0 && sizeof(((RaceEngineDouble *)0)->integer) == 4) ? 1 : -1];
typedef char RaceEngineDouble8[(sizeof(RaceEngineDouble) == 8) ? 1 : -1];
typedef char RaceEngineCurveSignedByte[(sizeof(int8_t) == 1 && (int8_t)255 == -1) ? 1 : -1];
typedef char RaceEngineGhostX4[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];
typedef char RaceEngineGhostZ12[(offsetof(LisaObjectDescriptor, position_z) == 12) ? 1 : -1];
#endif
