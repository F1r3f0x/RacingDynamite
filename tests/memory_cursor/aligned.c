#include "geputget.h"
#include <windows.h>

static void check_page(GfxSpritePackingNode *page)
{
    uint32_t raw;
    if (!page || !page->pixels || ((uintptr_t)page->pixels & 0xffffu) != 0)
        ExitProcess(42);
    raw = *(const uint32_t *)(page->pixels - 4);
    if (!raw || (uintptr_t)page->pixels != raw + 4u + 65536u - ((raw + 4u) % 65536u))
        ExitProcess(43);
    if (page->range_start != 0x11223u || page->range_end != 0x44556u || page->children)
        ExitProcess(44);
    page->pixels[0] = 0xa5;
    page->pixels[65535] = 0x5a;
}

int main(void)
{
    GfxSpritePackingNode *first, *second;
    void *result;
    if (Gfx_InitSpritePackingState() != 0) ExitProcess(11);
    g_spritePackingTemplate.range_start = 0x11223u;
    g_spritePackingTemplate.range_end = 0x44556u;
    result = Gfx_AddSpritePackingPage();
    first = g_spritePackingPages;
    check_page(first);
    if (result != first->pixels || first->previous || first->next) ExitProcess(45);
    result = Gfx_AddSpritePackingPage();
    second = g_spritePackingPages;
    check_page(second);
    if (result != first || second == first || second->next != first || first->previous != second
            || second->previous || first->next || first->pixels == second->pixels
            || first->pixels[0] != 0xa5 || first->pixels[65535] != 0x5a)
        ExitProcess(46);
    Gfx_FreeAlignedBytes(second->pixels);
    Gfx_FreeAlignedBytes(first->pixels);
    Gfx_FreeBytes(second);
    Gfx_FreeBytes(first);
    g_spritePackingPages = 0;
    return 0;
}
