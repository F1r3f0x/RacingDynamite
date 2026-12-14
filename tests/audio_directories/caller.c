#include "audio.h"
#include "menu.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t pcm[129];
    SoundSample *sample;
    FILE *file;
    int i;

    if (!CreateDirectoryA("baltazar", NULL) || !CreateDirectoryA("baltazar\\data", NULL) ||
        !CreateDirectoryA("baltazar\\data\\sound", NULL) ||
        !CreateDirectoryA("baltazar\\data\\sound\\12-cars", NULL))
        ExitProcess(40);
    for (i = 0; i < sizeof(pcm); ++i)
        pcm[i] = (uint8_t)(i * 13);
    file = fopen("baltazar\\data\\sound\\12-cars\\12-engine.rW8", "wb");
    if (!file || fwrite(pcm, 1, sizeof(pcm), file) != sizeof(pcm) || fclose(file))
        ExitProcess(41);

    /* Force the already-initialized DirectSound return. Menu setup still loads bank zero. */
    g_dsInitialized = 1;
    g_soundInitialized = -1;
    Menu_InitAudio();
    if (!DeleteFileA("baltazar\\data\\sound\\12-cars\\12-engine.rW8") ||
        !RemoveDirectoryA("baltazar\\data\\sound\\12-cars") ||
        !RemoveDirectoryA("baltazar\\data\\sound") ||
        !RemoveDirectoryA("baltazar\\data") || !RemoveDirectoryA("baltazar"))
        ExitProcess(42);
    if (!g_soundDisabled || !g_soundSampleBanks[0])
        ExitProcess(43);
    if (!g_soundSampleBanks[0][12] || g_soundSampleBanks[0][13])
        ExitProcess(46);
    sample = Audio_GetSample(0, 12, 12);
    if (!sample || Audio_GetSample(0, 12, 13))
        ExitProcess(44);
    if (sample->length != sizeof(pcm) || sample->sample_rate != 22050 ||
        sample->bits_per_sample != 8 || memcmp(sample->data, pcm, sizeof(pcm)))
        ExitProcess(45);
    Audio_FreeAllSampleBanks();
    return 0;
}
