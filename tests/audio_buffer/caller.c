#include "audio.h"

static AudioDSBufferVtbl methods;
static AudioDSBuffer primary = {&methods}, secondary = {&methods}, replacement = {&methods};
static AudioDSBuffer *expected;
static uint16_t first[3], second[3];
static int calls, lost;

static int32_t __stdcall play(void *self, uint32_t a, uint32_t b, uint32_t flags)
{
    if (self != expected || a || b || flags != 1 || (calls != 0 && calls != 4))
        ExitProcess(40);
    ++calls;
    return -1;
}

static int32_t __stdcall position(void *self, uint32_t *p, uint32_t *w)
{
    if (self != expected || p != (uint32_t *)&g_dsPlayCursor || w != (uint32_t *)&g_dsWriteCursor ||
        (calls != 1 && calls != 4))
        ExitProcess(41);
    *p = 4;
    *w = 99;
    ++calls;
    return -1;
}

static int32_t __stdcall lock(void *self, uint32_t offset, uint32_t bytes, void **a,
                              uint32_t *na, void **b, uint32_t *nb, uint32_t flags)
{
    if (self != expected || offset || flags || calls != 2 || bytes != 8)
        ExitProcess(42);
    ++calls;
    if (lost)
        return (int32_t)0x88780096u;
    *a = first;
    *na = 5;
    *b = second;
    *nb = 4;
    return 0;
}

static int32_t __stdcall restore(void *self)
{
    if (self != expected || !lost || calls != 3)
        ExitProcess(43);
    ++calls;
    g_dsSecondaryBuffer = expected = &replacement;
    return -1;
}

static int32_t __stdcall unlock(void *self, void *a, uint32_t na, void *b, uint32_t nb)
{
    if (self != expected || a != first || na != 5 || b != second || nb != 4 || calls != 3)
        ExitProcess(44);
    ++calls;
    return -1;
}

int main(void)
{
    methods.GetCurrentPosition = position;
    methods.Play = play;
    methods.Lock = lock;
    methods.Unlock = unlock;
    methods.Restore = restore;
    g_soundInitialized = 1;
    g_soundDisabled = 0;
    g_dsInitialized = 1;
    g_dsUsePrimaryOnly = 1;
    g_dsPrimaryBuffer = expected = &primary;
    g_dsSecondaryBuffer = &secondary;
    g_dsBufferByteSize = 32;
    g_dsLeadBytes = 4;
    g_dsBlockAlign = 2;
    g_dsSamplesPerTick = 4;
    g_mixerBitsPerSample = 16;

    if (Audio_MixCallback() != 1 || calls != 5 || g_dsNextWriteOffset != 8)
        ExitProcess(45);
    if (first[0] != 0x8000 || first[1] != 0x8000 || first[2] ||
        second[0] != 0x8000 || second[1] != 0x8000 || second[2])
        ExitProcess(46);

    calls = 0;
    lost = 1;
    expected = &secondary;
    g_dsUsePrimaryOnly = 0;
    g_dsIsPlaying = 0;
    g_dsNextWriteOffset = 0;
    if (Audio_MixCallback() != 1 || calls != 5 || g_dsNextWriteOffset ||
        (uint32_t)g_dsLastError != 0x88780096u || expected != &replacement)
        ExitProcess(47);
    return 0;
}
