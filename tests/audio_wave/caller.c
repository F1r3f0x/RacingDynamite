#include "audio.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    /* RIFF header, PCM format, 129 bytes, one pad byte, and a sampler loop. */
    uint8_t wave[234] = {0};
    uint8_t expected[129];
    SoundSample *sample;
    FILE *file;
    int i, loaded;

    Audio_InitSampleBanks();
    memcpy(wave, "RIFF", 4);
    wave[4] = sizeof(wave) - 8;
    memcpy(wave + 8, "WAVEfmt ", 8);
    wave[16] = 16;
    wave[20] = wave[22] = 1;
    wave[24] = wave[28] = 0x44;
    wave[25] = wave[29] = 0xac;
    wave[32] = 1;
    wave[34] = 8;
    memcpy(wave + 36, "data", 4);
    wave[40] = sizeof(expected);
    for (i = 0; i < sizeof(expected); ++i) {
        expected[i] = i & 1 ? 50 : (uint8_t)-50;
        wave[44 + i] = expected[i] ^ 0x80;
    }
    memcpy(wave + 174, "smpl", 4);
    wave[178] = 52;
    wave[210] = 1;
    wave[226] = 5;
    wave[230] = 77;

    if (!CreateDirectoryA("samples", NULL))
        ExitProcess(40);
    file = fopen("samples\\3.WAV", "wb");
    if (!file || fwrite(wave, 1, sizeof(wave), file) != sizeof(wave) || fclose(file))
        ExitProcess(41);
    loaded = Audio_LoadSampleGroup("samples", 1, 2);
    if (!DeleteFileA("samples\\3.WAV") || !RemoveDirectoryA("samples"))
        ExitProcess(42);
    sample = Audio_GetSample(1, 2, 3);
    if (!loaded || !sample || sample->length != sizeof(expected) || sample->sample_rate != 44100
        || sample->bits_per_sample != 8 || sample->loop_start != 5 || sample->loop_length != 72)
        ExitProcess(43);
    if (memcmp(sample->data, expected, sizeof(expected)))
        ExitProcess(44);
    for (i = 0; i < 64; ++i)
        if (sample->envelope[i] != 200)
            ExitProcess(45);
    Audio_FreeAllSampleBanks();
    return 0;
}
