#include "geputget.h"
#include <windows.h>
#include <stdlib.h>

static GfxSpriteHandle handle;
static unsigned char pixels[] = "abc-def-";
static GfxSpriteDescriptor image;

static void check_image(unsigned char first)
{
    GfxSpriteDescriptor *stored = g_nativeImageRecords[1];
    unsigned char *packed;

    if (!stored || stored->words[0] || stored->words[5] != 256)
        ExitProcess(43);
    packed = (unsigned char *)stored->words[4];
    if (!packed || packed == pixels || packed[0] != first || packed[2] != 'c' ||
            packed[256] != 'd' || packed[258] != 'f')
        ExitProcess(44);
}

int main(void)
{
    GfxSpriteDescriptor *record;

    Gfx_InitSpritePackingState();
    g_nativeSpriteFreeList[0] = &handle;
    g_nativeSpriteFreeCursor = g_nativeSpriteFreeList + 1;
    g_nativeNextImageId = 1;
    image.words[1] = 3;
    image.words[2] = 2;
    image.words[4] = (uint32_t)pixels;
    image.words[5] = 4;
    image.words[6] = 123;
    image.words[7] = 456;
    if (Gfx_SpriteHandleOpNative(&image, 0) != &handle || handle.image_id != 1 ||
            handle.origin_x != 123 || handle.origin_y != 456 || g_nativeImageCapacity != 1000)
        ExitProcess(41);
    if (g_nativeNextImageId != 2)
        ExitProcess(42);
    check_image('a');
    record = g_nativeImageRecords[1];
    pixels[0] = 'X';
    if (Gfx_SpriteHandleOpNative(&image, &handle) != &handle || handle.image_id != 1 ||
            g_nativeImageRecords[1] != record)
        ExitProcess(45);
    check_image('X');
    if (Gfx_SpriteHandleOpNative(0, &handle) || handle.image_id || g_nativeImageRecords[1] ||
            g_nativeNextImageId != 1 || g_nativeSpriteFreeCursor != g_nativeSpriteFreeList + 1 ||
            g_nativeSpriteFreeList[0] != &handle)
        ExitProcess(46);
    free(g_nativeImageControl.records);
    return 0;
}
