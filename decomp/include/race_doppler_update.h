#ifndef IGNITION_RACE_DOPPLER_UPDATE_H
#define IGNITION_RACE_DOPPLER_UPDATE_H
#include "race.h"
#include "audio.h"
#include "pos_animation.h"
#include "crt_float_to_integer.h"
#include <stddef.h>
typedef struct RaceDopplerSource { int32_t descriptor, voice; } RaceDopplerSource;
typedef char RaceDopplerSource8[(sizeof(RaceDopplerSource) == 8) ? 1 : -1];
typedef char RaceDopplerVoice4[(offsetof(RaceDopplerSource, voice) == 4) ? 1 : -1];
typedef char RaceDopplerVolume12[(offsetof(SoundVoice, volume) == 12) ? 1 : -1];
extern volatile RaceDopplerSource * volatile g_raceDopplerSources553078;
void Race_UpdateDynamicSourceVolumes(void);
#endif
