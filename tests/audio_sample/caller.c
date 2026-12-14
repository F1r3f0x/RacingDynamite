#include "audio.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t pcm[129];
    SoundSample *sample;
    FILE *file;
    int i, loaded;

    Audio_InitSampleBanks();
    for (i = 0; i < sizeof(pcm); ++i)
        pcm[i] = i & 1 ? 50 : (uint8_t)-50;
    /* The smoke image runs in a new private directory for each variant. */
    if (!CreateDirectoryA("samples", NULL))
        ExitProcess(40);
    file = fopen("samples\\3.RW8", "wb");
    if (!file || fwrite(pcm, 1, sizeof(pcm), file) != sizeof(pcm) || fclose(file))
        ExitProcess(41);
    loaded = Audio_LoadSampleGroup("samples", 1, 2);
    if (!DeleteFileA("samples\\3.RW8") || !RemoveDirectoryA("samples"))
        ExitProcess(42);
    sample = Audio_GetSample(1, 2, 3);
    if (!loaded || !sample || sample->length != sizeof(pcm) || sample->loop_length != sizeof(pcm)
        || sample->loop_start || sample->bits_per_sample != 8 || memcmp(sample->data, pcm, sizeof(pcm)))
        ExitProcess(43);
    if (sample->sample_rate != 22050)
        ExitProcess(44);
    if (sample->envelope_shift != 1 || sample->chunk_reciprocal != 0x80000000u)
        ExitProcess(45);
    for (i = 0; i < 64; ++i)
        if (sample->envelope[i] != 200)
            ExitProcess(46);
    Audio_FreeAllSampleBanks();
    return 0;
}
