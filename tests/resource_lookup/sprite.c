#include "geputget.h"
#include <windows.h>

static GfxSpriteDescriptor live_record;
static uint32_t records[4];

int main(void)
{
    GfxSpriteDescriptor copy;
    int i;

    for (i = 0; i < 16; ++i) {
        live_record.words[i] = 100 + i;
        g_nativeSpriteDefault.words[i] = 200 + i;
    }
    records[2] = (uint32_t)&live_record;
    g_nativeImageControl.capacity = 4;
    g_nativeImageControl.records = records;

    if (Gfx_SpriteCopyDescriptorNative(&copy, 2) != 1)
        ExitProcess(41);
    for (i = 0; i < 16; ++i) {
        uint32_t expected = (i == 6 || i == 7) ? 0 : 100 + i;
        if (copy.words[i] != expected || live_record.words[i] != 100u + i)
            ExitProcess(42);
    }
    if (Gfx_SpriteCopyDescriptorNative(&copy, 1) != 1)
        ExitProcess(43);
    for (i = 0; i < 16; ++i)
        if (copy.words[i] != 200u + i)
            ExitProcess(44);
    if (Gfx_CopySpriteDescriptor(&copy, -7) != -7 || Gfx_CopySpriteDescriptor(&copy, 4) != 4)
        ExitProcess(45);
    if (Gfx_InitSpriteHandles() != 1)
        ExitProcess(46);
    for (i = 0; i < 16; ++i)
        if (g_nativeSpriteScratch.words[i] != 200u + i)
            ExitProcess(47);
    return 0;
}
