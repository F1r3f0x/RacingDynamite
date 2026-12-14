#include "audio.h"
#include <string.h>

static SoundVoicePool pool;
static SoundSample sample;

/* Independent base-65536 reference, with no wide multiplication or shift. */
static uint32_t reference(uint32_t a, uint32_t b)
{
    uint32_t al = a & 0xFFFFu, ah = a >> 16;
    uint32_t bl = b & 0xFFFFu, bh = b >> 16;
    uint32_t cross = (al * bl >> 16) + ah * bl;
    uint32_t middle = (cross & 0xFFFFu) + al * bh;
    return ah * bh + (cross >> 16) + (middle >> 16);
}

int main(void)
{
    static const uint32_t edges[] = {0, 1, 2, 3, 0x7FFFu, 0x8000u, 0xFFFFu,
        0x10000u, 0x10001u, 0x7FFFFFFFu, 0x80000000u, 0x80000001u,
        0xFFFF0000u, 0xFFFFFFFEu, 0xFFFFFFFFu};
    uint32_t state = 0x65DC0u, a, b;
    unsigned i, j;
    if (sizeof(unsigned __int64) != 8) ExitProcess(11);
    memset(&pool, 0, sizeof(pool)); memset(&sample, 0, sizeof(sample));
    sample.chunk_reciprocal = 0x80000000u;
    sample.envelope[0] = 1; sample.envelope[1] = 9; sample.envelope[2] = 3;
    for (i = 0; i != 3; ++i) {
        pool.voices[i].sample = &sample;
        pool.voices[i].position_int = 1 + 2 * i;
        pool.voices[i].volume = 1024; pool.voices[i].frequency = 256;
        pool.voices[i].next_active = i == 2 ? 0 : &pool.voices[i+1];
    }
    pool.active_head = &pool.voices[0]; g_mixerMaxVoices = 1;
    /* Execute the real game caller before the scalar tests, including controls. */
    if (Audio_SortVoicesByPriority(&pool) != 1 || pool.active_head != &pool.voices[1] ||
        pool.voices[1].next_active != &pool.voices[0] ||
        pool.voices[0].next_active != &pool.voices[2] || pool.voices[2].next_active != 0)
        ExitProcess(42);
    for (i = 0; i != sizeof(edges)/sizeof(edges[0]); ++i)
        for (j = 0; j != sizeof(edges)/sizeof(edges[0]); ++j)
            if (Audio_MulHighU32(edges[i], edges[j]) != reference(edges[i], edges[j])) ExitProcess(43);
    for (i = 0; i != 32; ++i) {
        a = 1u << i;
        if (Audio_MulHighU32(a, 0xFFFFFFFFu) != reference(a, 0xFFFFFFFFu) ||
            Audio_MulHighU32(0xFFFFFFFFu, a) != reference(0xFFFFFFFFu, a)) ExitProcess(44);
    }
    for (i = 0; i != 10000; ++i) {
        state = state * 1664525u + 1013904223u; a = state;
        state = state * 1664525u + 1013904223u; b = state;
        if (Audio_MulHighU32(a, b) != reference(a, b)) ExitProcess(45);
    }
    return 0;
}
