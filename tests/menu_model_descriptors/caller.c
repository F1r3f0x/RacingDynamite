#include "menu.h"

static const uint32_t stream[] = {
    0x3030696c, 4, 0x1234,
    0x3130696c, 8, 0x1235, 0x1236,
    0x3030696c, 4, 0x1237,
    0x7878696c
};
static const uint32_t empty[] = {0};

int main(void)
{
    const volatile uint32_t *record;
    const unsigned char *site;
    uint32_t borrowed;

    if (Menu_LoadModelChunks(stream, empty, empty) != 2)
        ExitProcess(42);
    record = g_menuModelChunkTable;
    if (record[0] != (uint32_t)&stream[2] || record[3] != (uint32_t)&stream[9])
        ExitProcess(43);
    borrowed = record[1];
    if (borrowed != record[2] || !borrowed)
        ExitProcess(44);
    /* Both stale fields point immediately past the call to Mem_Alloc. */
    site = (const unsigned char *)borrowed;
    if (site[-5] != 0xe8 || borrowed + *(const uint32_t *)(site - 4) != (uint32_t)Mem_Alloc)
        ExitProcess(45);
    if (record[4] != (uint32_t)&stream[5] || record[5] != 2)
        ExitProcess(41);
    Mem_DestroyPool(g_menuMemoryPool);
    return 0;
}
