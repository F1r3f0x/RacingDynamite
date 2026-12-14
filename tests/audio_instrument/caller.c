#include "audio.h"
#include <stdio.h>
#include <string.h>

static void save(const char *name, const uint8_t *header, size_t size, const uint16_t *data)
{
    FILE *file = fopen(name, "wb");
    if (!file || fwrite(header, size, 1, file) != 1 || fwrite(data, 2, 129, file) != 129 || fclose(file))
        ExitProcess(41);
}

int main(void)
{
    uint8_t patch[335] = "GF1PATCH110";
    uint8_t instrument[298 + 40];
    uint16_t raw[129], deltas[129], expected[129];
    SoundSample *pat, *xi;
    int i, loaded;

    Audio_InitSampleBanks();
    if (!CreateDirectoryA("samples", NULL))
        ExitProcess(40);
    memset(instrument, 0, sizeof(instrument));
    patch[247] = instrument[298] = 2;
    patch[248] = instrument[299] = 1; /* 258 bytes */
    patch[251] = instrument[302] = 5;
    patch[255] = 22;
    patch[259] = 0x80;
    patch[260] = 0xbb; /* 48000 Hz */
    patch[294] = 3;
    instrument[312] = 16;
    for (i = 0; i < 129; ++i) {
        expected[i] = (uint16_t)(i & 1 ? 12800 : -12800);
        raw[i] = expected[i] ^ 0x8000;
        deltas[i] = expected[i] - (i ? expected[i - 1] : 0);
    }
    save("samples\\3.PAT", patch, sizeof(patch), raw);
    save("samples\\4.XI", instrument, sizeof(instrument), deltas);
    loaded = Audio_LoadSampleGroup("samples", 1, 2);
    if (!DeleteFileA("samples\\3.PAT") || !DeleteFileA("samples\\4.XI") || !RemoveDirectoryA("samples"))
        ExitProcess(42);
    pat = Audio_GetSample(1, 2, 3);
    xi = Audio_GetSample(1, 2, 4);
    if (!loaded || !pat || !xi)
        ExitProcess(43);
    if (pat->length != 129 || pat->bits_per_sample != 16 || pat->sample_rate != 48000
        || pat->loop_start != 2 || pat->loop_length != 8)
        ExitProcess(44);
    if (xi->length != 129 || xi->bits_per_sample != 16 || xi->sample_rate != 22050
        || xi->loop_start != 2 || xi->loop_length != 127)
        ExitProcess(45);
    if (memcmp(pat->data, expected, sizeof(expected)))
        ExitProcess(47);
    if (memcmp(xi->data, expected, sizeof(expected)))
        ExitProcess(48);
    for (i = 0; i < 64; ++i)
        if (pat->envelope[i] != 200 || xi->envelope[i] != 200)
            ExitProcess(49);
    Audio_FreeAllSampleBanks();
    return 0;
}
