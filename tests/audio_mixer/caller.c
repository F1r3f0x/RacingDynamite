#include "audio.h"

static SoundVoicePool pool;
static SoundSample sample;
static uint8_t data[8] = {0, 1, 2, 3, 4, 5, 6, 7};
static uint16_t values[8] = {0x7fff, 0xffff, 0x8000, 0x00ff, 0x0100, 0x7f00, 0, 0x1234};
static int16_t table_space[512];
static int16_t common[6], right[6], surround[6];
static uint16_t first[5], second[7];
static SoundLockInfo lock_info = {first, second, 2, 3};

int main(void)
{
    int i;
    SoundVoice *voice = pool.voices;

    g_mixerMonoOrLeftBuffer = common;
    g_mixerRightBuffer = right;
    g_mixerSurroundBuffer = surround;
    g_mixerSamplesPerTick = 5;
    g_mixerBitsPerSample = 16;
    g_mixerFormatFlags = 1;
    g_mixerOutputBufferBytes = 0;
    g_mixerMaxVoices = 1;
    g_mixerSampleRate = 22050;
    pool.master_volume = 64;
    first[4] = second[6] = 0x5555;
    for (i = 0; i < 6; ++i)
        common[i] = right[i] = surround[i] = 37;

    /* An empty pool still clears all three buffers and fills both spans. */
    if (!Audio_MixPoolToOutput(&lock_info, &pool))
        ExitProcess(40);
    if (g_mixerLeftClearFlag != 1 || g_mixerRightClearFlag != 1 || g_mixerSurroundClearFlag != 1)
        ExitProcess(41);
    for (i = 0; i < 5; ++i) {
        if (common[i] || right[i] || surround[i])
            ExitProcess(42);
        if ((i < 2 ? first[2*i] : second[2*i-4]) != 0x8000)
            ExitProcess(43);
    }

    /* The real sample row replaces the low byte of the halfword index. */
    g_mixerVolumeTable = (int16_t *)(((uintptr_t)table_space + 511u) & ~511u);
    for (i = 0; i < 8; ++i)
        g_mixerVolumeTable[i] = (int16_t)values[i];
    sample.data = data;
    sample.length = 8;
    voice->sample = &sample;
    voice->frequency = 22050;
    voice->volume = 1;
    pool.active_head = voice;
    if (!Audio_MixPoolToOutput(&lock_info, &pool))
        ExitProcess(44);
    if (g_mixerLeftClearFlag || voice->position_int != 5 || g_mixerMasterVolume != 64)
        ExitProcess(45);
    for (i = 0; i < 5; ++i) {
        uint16_t *frame = i < 2 ? first + 2*i : second + 2*(i-2);
        if ((uint16_t)common[i] != values[i] || frame[0] != (values[i] ^ 0x8000u) || frame[0] != frame[1])
            ExitProcess(46);
    }
    if (common[5] != 37 || right[5] != 37 || surround[5] != 37 ||
        first[4] != 0x5555 || second[6] != 0x5555)
        ExitProcess(47);

    g_mixerMaxVoices = 0;
    g_mixerStepDivisor = 22050 * 32;
    sample.loop_start = 2;
    sample.loop_length = 3;
    voice->loop_remaining = 2;
    if (!Audio_MixPoolToOutput(&lock_info, &pool) || !g_mixerLeftClearFlag ||
        voice->position_int != 7 || voice->loop_remaining || voice->frequency != 22050)
        ExitProcess(48);
    /* A higher envelope score swaps the first two voices before mixing. */
    g_mixerMaxVoices = 1;
    sample.chunk_reciprocal = 0x80000000u;
    sample.envelope[0] = 1;
    sample.envelope[1] = 9;
    voice->position_int = 0;
    voice->volume = 1024;
    voice->next_active = voice + 1;
    voice[1].sample = &sample;
    voice[1].position_int = 2;
    voice[1].volume = 1024;
    voice[1].frequency = 22050;
    if (!Audio_MixPoolToOutput(&lock_info, &pool) || pool.active_head != voice + 1 ||
        voice[1].next_active != voice || voice->next_active ||
        voice[1].position_int != 7 || voice->position_int != 8 || voice->frequency)
        ExitProcess(49);
    return 0;
}
