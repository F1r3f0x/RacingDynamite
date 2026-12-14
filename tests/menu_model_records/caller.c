#include "menu.h"

static const uint32_t stream[] = {
    0x3130696c, 4, 0,
    0x3030696c, 4, 0,
    0x3230696c, 32,
    0xffff8000, 0x7fff0004, 0x80010009, 30,
    0x00020001, 0x00040003, 0x00060005, 31,
    0x3330696c, 16,
    0xffff8000, 0x7fff8001, 0xfffe0009, 0x0001001e,
    0x7878696c
};
static const uint32_t sprites[] = {0x98, 0x99, 0};
static uint32_t lookup[31];

int main(void)
{
    uint32_t *a, *b;
    lookup[0] = 0x1111;
    lookup[30] = 0x2222;
    if (Menu_LoadModelChunks(stream, lookup, sprites) != 1)
        ExitProcess(43);
    a = g_menuModelChunkLi02Table;
    b = g_menuModelChunkLi03Table;
    if (!a || !b)
        ExitProcess(44);
    if (a[0] != 0x8000 || a[1] != 0xffff || a[5] != 0x8001 ||
            a[6] != 0x2222 || a[7] != 1 || a[13] != 0x1111)
        ExitProcess(41);
    if (b[0] != 0xff800000 || b[1] != 0xffffff00 || b[2] != 0x800100 ||
            b[5] != 0xfffe00 || b[6] != 0x2222 || b[7] != 0x99)
        ExitProcess(42);
    Mem_DestroyPool(g_menuMemoryPool);
    return 0;
}
