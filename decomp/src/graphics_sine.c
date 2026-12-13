/* Windows sine table initializer; x87 compilation contract. */
#include <math.h>
#include "geputget.h"

/*
 * @original Gfx_InitSineTable (IGN_WIN.EXE @ 0x00460740, inferred geputget.c)
 * @fidelity EXACT
 */
int32_t Gfx_InitSineTable(void) {
    int32_t index;
    int32_t result;
    double phase;

    for (index = 0; index < 4096; index++) {
        /* Separate expressions retain the original ordered x87 multiplications. */
        phase = (double)index * g_nativeSineStep;
        phase *= g_nativeSineFullCircle;
        result = (int32_t)(sin(phase) * g_nativeSineAmplitude);
        g_nativeSineTable[index] = result;
    }
    return result;
}

/* @original Gfx_SineFixedAngle (IGN_WIN.EXE @ 0x00460780, original source unknown) */
int32_t Gfx_SineFixedAngle(uint32_t phase)
{
    uint32_t offset = (phase & 0xfff3ffffu) >> 18;
    return *(volatile int32_t *)((unsigned char *)g_nativeSineTable + offset);
}

/* @original Gfx_CosineFixedAngle (IGN_WIN.EXE @ 0x004607A0, original source unknown) */
int32_t Gfx_CosineFixedAngle(uint32_t phase)
{
    uint32_t offset = ((phase + 0x40000000u) & 0xfff3ffffu) >> 18;
    return *(volatile int32_t *)((unsigned char *)g_nativeSineTable + offset);
}
