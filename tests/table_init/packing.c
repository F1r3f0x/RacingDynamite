#include "geputget.h"
#include <windows.h>

static GfxSpritePackingNode old_page;
static GfxSpritePackingBucket old_bucket;

int main(void)
{
    int i;
    g_spritePackingTemplate.previous = &old_page;
    g_spritePackingTemplate.next = &old_page;
    g_spritePackingTemplate.children = &old_page;
    g_spritePackingTemplate.range_start = 0x11223u;
    g_spritePackingTemplate.range_end = 0x99887u;
    g_spritePackingTemplate.pixels = (unsigned char *)&old_page;
    g_spritePackingPages = &old_page;
    for (i = 0; i < GFX_SPRITE_PACKING_BUCKET_COUNT; ++i)
        g_spritePackingBuckets[i] = &old_bucket;

    Gfx_InitPrimitiveState();
    for (i = 0; i < GFX_SPRITE_PACKING_BUCKET_COUNT; ++i)
        if (g_spritePackingBuckets[i]) ExitProcess(42);
    if (g_spritePackingTemplate.previous || g_spritePackingTemplate.next
            || g_spritePackingTemplate.children || g_spritePackingTemplate.range_start
            || g_spritePackingTemplate.range_end || g_spritePackingTemplate.pixels
            || g_spritePackingPages)
        ExitProcess(43);
    return 0;
}
