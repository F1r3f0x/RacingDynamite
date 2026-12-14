#include "geputget.h"
#include <windows.h>
#include <stdlib.h>

static unsigned char rows[] = "abc-def-";
static GfxSpriteDescriptor image;

static void check_pixels(int id, int offset)
{
    GfxSpriteDescriptor *record = g_nativeImageRecords[id];
    unsigned char *dst = (unsigned char *)record->words[4];

    if (record->words[5] != 256 || dst != g_spritePackingPages->pixels + offset ||
            dst[0] != 'a' || dst[2] != 'c' || dst[256] != 'd' || dst[258] != 'f')
        ExitProcess(43);
}

int main(void)
{
    GfxSpritePackingBucket *bucket;
    GfxSpritePackingNode *first;
    uint32_t *slots = (uint32_t *)calloc(4, sizeof(uint32_t));

    if (!slots)
        ExitProcess(41);
    Gfx_InitSpritePackingState();
    g_nativeImageControl.capacity = 4;
    g_nativeImageControl.records = slots;
    image.words[1] = 3;
    image.words[2] = 2;
    image.words[4] = (uint32_t)rows;
    image.words[5] = 4;

    if (Gfx_SpriteImageOpNative(&image, 1) != 1)
        ExitProcess(41);
    bucket = g_spritePackingBuckets[2];
    if (!bucket || bucket->node != g_spritePackingPages->children || bucket->node->range_end != 2)
        ExitProcess(42);
    check_pixels(1, 0);
    first = bucket->node->children;
    if (Gfx_SpriteImageOpNative(&image, 2) != 2 || !first->next || first->next->previous != first)
        ExitProcess(45);
    check_pixels(2, 3);
    Gfx_SpriteImageOpNative(0, 1);
    if (bucket->node->children->previous || bucket->node->children->range_start != 3)
        ExitProcess(46);
    if (Gfx_SpriteImageOpNative(&image, 3) != 3)
        ExitProcess(47);
    check_pixels(3, 0);
    Gfx_SpriteImageOpNative(0, 2);
    Gfx_SpriteImageOpNative(0, 3);
    if (g_spritePackingBuckets[2] || g_spritePackingPages || slots[1] || slots[2] || slots[3])
        ExitProcess(44);
    free(slots);
    return 0;
}
