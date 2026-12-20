#ifndef IGNITION_RACE_SOUND_INIT_H
#define IGNITION_RACE_SOUND_INIT_H
#include "audio.h"
void Race_InitSoundSystem(void);
extern volatile SoundInitConfig g_raceSoundInit;
extern volatile int32_t g_raceOptionalVoice;
extern char g_raceCarDirectories[11][9];
#endif
