#include "platform.h"
#include "race.h"
#include "race_sound_init.h"
#include "log.h"
#include <stdlib.h>

extern volatile int32_t g_raceAudioChannels, g_raceAudioVoices;
static void (*volatile stage)(void) = Race_LoadStage2;

/* The native sound initializer refuses a second initialization. Check the
 * config it saw at the genuine exit(1) boundary, before CRT teardown. */
static void check_setup(void)
{
    if (g_raceSoundInit.channels != 3 ||
        g_raceSoundInit.max_voices != -2 ||
        g_raceSoundInit.reserved_0a != 0x4729)
        ExitProcess(42);
    if (g_raceSoundInit.latency_ticks != 10)
        ExitProcess(43);
    ExitProcess(0);
}

int main(void)
{
    g_logEchoToStdout = 1;
    if (stage != Race_LoadStage2 || !Log_Init() || atexit(check_setup))
        return 41;
    g_soundInitialized = 1;
    g_raceAudioChannels = 3;
    g_raceAudioVoices = 0x21fffe;
    g_raceSoundInit.reserved_0a = 0x4729;
    Race_InitSoundSystem();
    ExitProcess(44);
    return 44;
}
