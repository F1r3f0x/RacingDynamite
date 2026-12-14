#include "geputget.h"
#include <windows.h>

static unsigned char rows[] = "ABC--DEF--GHI--";
static char name[] = "abcde";
static uint32_t slots[4];
static GfxSpriteDescriptor source;

static void check_copy(int image_id, int live)
{
    GfxSpriteDescriptor result;
    const unsigned char *pixels;
    const char *copy;
    unsigned int i;
    int width = live ? 3 : 2;
    const char *expected = live ? "ABCDEF" : "DE";

    if (Gfx_SpriteCreateDescriptorNative(&result, image_id) != 1)
        ExitProcess(41);
    copy = (const char *)result.words[0];
    pixels = (const unsigned char *)result.words[4];
    if (!copy || copy == name || result.words[6] != result.words[0])
        ExitProcess(42);
    for (i = 0; i < sizeof(name); ++i)
        if (copy[i] != name[i])
            ExitProcess(42);
    if (!pixels || result.words[7] != result.words[4] || result.words[5] != (uint32_t)width)
        ExitProcess(43);
    for (i = 0; expected[i]; ++i)
        if (pixels[i] != expected[i])
            ExitProcess(44);
    Gfx_FreeSpriteDescriptor(&result);
}

int main(void)
{
    source.words[0] = (uint32_t)name;
    source.words[1] = 3;
    source.words[2] = 2;
    source.words[4] = (uint32_t)rows;
    source.words[5] = 5;
    g_nativeSpriteDefault = source;
    g_nativeSpriteDefault.words[1] = 2;
    g_nativeSpriteDefault.words[2] = 1;
    g_nativeSpriteDefault.words[4] = (uint32_t)(rows + 5);
    slots[0] = slots[2] = (uint32_t)&source;
    g_nativeImageControl.capacity = 4;
    g_nativeImageControl.records = slots;

    check_copy(2, 1);
    check_copy(0, 0);
    check_copy(1, 0);
    check_copy(-1, 0);
    check_copy(4, 0);
    return 0;
}
