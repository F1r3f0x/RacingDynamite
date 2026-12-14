#include "color.h"
#include "mem.h"
#include "race.h"
#include <windows.h>

static uint8_t shade;

int main(void)
{
    uint8_t *table, *raw;
    MemAllocationRecord *records;
    int pool;
    unsigned src, dst, i, table_offset;

    if (Mem_InitPools() != 1) ExitProcess(11);
    pool = Mem_CreatePool("Transparency contract");
    if (pool < 0) ExitProcess(12);
    g_variable55307C = pool;
    g_variable494980 = 0x300;
    g_pShadeTable5DFE64 = &shade;

    Race_InitTransparencyTable();
    records = g_memPools[pool]->pages[0]->blocks[0];
    raw = records[0].pointer;
    table = g_pLisaTransparencyLUT;
    if (!raw || records[0].size != 0x20000 || !table
            || table != g_variable563CF8 || g_pLisaShadeTable63C5F4 != &shade
            || (uintptr_t)table != (((uintptr_t)raw + 0xFFFFu) & ~0xFFFFu)
            || g_variable494980 != 0x20300)
        ExitProcess(13);

    for (src = 0; src < 256; ++src)
        for (dst = 0; dst < 256; ++dst)
            if (table[src * 256 + dst] != (src != 0 ? src : dst))
                ExitProcess(42);
    table_offset = (unsigned)(table - raw);
    for (i = 0; i < 0x20000u; ++i)
        if ((i < table_offset || i >= table_offset + 0x10000u) && raw[i] != 0)
            ExitProcess(14);

    if (Mem_DestroyPool(pool) != 1 || g_memPools[pool] != NULL) ExitProcess(15);
    return 0;
}
