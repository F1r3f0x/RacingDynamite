#ifndef IGNITION_RACE_SURFACE_VOICE_H
#define IGNITION_RACE_SURFACE_VOICE_H
#include "audio.h"
#include <stdint.h>
void Race_UpdateSurfaceVoice(void);
typedef char RaceSurfaceVoiceVolume12[(offsetof(SoundVoice, volume) == 12) ? 1 : -1];
typedef char RaceSurfaceVoiceFrequency16[(offsetof(SoundVoice, frequency) == 16) ? 1 : -1];
typedef char RaceSurfaceVoiceRecord36[(sizeof(SoundVoice) == 36) ? 1 : -1];
#endif
