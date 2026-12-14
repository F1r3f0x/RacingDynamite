#include "audio.h"
#include <string.h>

static SoundSample sample;
static uint8_t pcm8[64 * 7 + 1];
static int16_t pcm16[64 * 7 + 1];

static int divide_fault(DWORD code)
{
    return code == EXCEPTION_INT_DIVIDE_BY_ZERO
        ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

static void check_short_sample(int32_t length)
{
    SoundSample before;
    memset(&sample, 0xA5, sizeof(sample));
    sample.length = length;
    sample.bits_per_sample = 8;
    sample.data = NULL;
    before = sample;

    __try {
        Audio_BuildSampleEnvelope(&sample);
        ExitProcess(43);
    } __except(divide_fault(GetExceptionCode())) {
        if (memcmp(&sample, &before, sizeof(sample)) != 0)
            ExitProcess(44);
    }
}

static void check_envelope(int width, int chunk, uint32_t reciprocal)
{
    SoundSample expected;
    int i, length = 64 * chunk + 1;
    memset(&sample, 0xA5, sizeof(sample));
    sample.length = length;
    sample.bits_per_sample = width;
    sample.data = width == 8 ? pcm8 : (uint8_t *)pcm16;
    expected = sample;
    expected.chunk_reciprocal = reciprocal;
    expected.envelope_shift = width == 8 ? 1 : 6;
    memset(expected.envelope, width == 8 ? 200 : 250, sizeof(expected.envelope));

    /* Signed PCM alternates across zero, giving a constant energy per bin. */
    for (i = 0; i < length; ++i) {
        pcm8[i] = i & 1 ? 50 : (uint8_t)-50;
        pcm16[i] = i & 1 ? 500 : -500;
    }
    if (Audio_BuildSampleEnvelope(&sample) != 1)
        ExitProcess(45);
    if (sample.chunk_reciprocal != reciprocal)
        ExitProcess(42);
    if (memcmp(&sample, &expected, sizeof(sample)) != 0)
        ExitProcess(46);
}

int main(void)
{
    check_short_sample(0);
    check_short_sample(64);
    check_envelope(8, 2, 0x80000000u);  /* Fails first for the omitted carry. */
    check_envelope(16, 1, 0);
    check_envelope(8, 7, 0x24924924u);
    check_envelope(16, 4, 0x40000000u);
    return 0;
}
