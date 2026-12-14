#include "audio.h"
#include <windows.h>

static SoundSample samples[3];
static SoundVoice voices[3];

int main(void)
{
    int i;
    g_mixerMaxVoices = 0;
    g_mixerStepDivisor = 3;
    for (i = 0; i < 3; ++i) {
        voices[i].sample = samples + i;
        voices[i].next_active = i < 2 ? voices + i + 1 : 0;
    }
    samples[0].length = 256;
    voices[0].frequency = 1;
    voices[0].position_int = 10;
    voices[0].position_frac = 0xc0000000u;

    samples[1].length = 250;
    voices[1].frequency = 3;
    voices[1].position_int = 3;

    samples[2].length = 100;
    samples[2].loop_start = 10;
    samples[2].loop_length = 30;
    voices[2].frequency = 1;
    voices[2].position_int = 47;
    voices[2].loop_remaining = 2;

    if (Audio_ProcessVoiceList(voices) != 1) ExitProcess(41);
    if (voices[0].position_int != 96 || voices[0].position_frac != 0x15555550u
            || voices[0].frequency != 1)
        ExitProcess(42);
    if (voices[1].position_int != 259 || voices[1].position_frac || voices[1].frequency)
        ExitProcess(43);
    if (voices[2].position_int != 72 || voices[2].position_frac != 0x55555550u
            || voices[2].loop_remaining || voices[2].frequency != 1)
        ExitProcess(44);
    return 0;
}
