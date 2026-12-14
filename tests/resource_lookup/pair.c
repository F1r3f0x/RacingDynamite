#include "geputget.h"
#include <windows.h>

int32_t Gfx_FindNamedResource(const char *name);
int32_t Gfx_FindNamePair(uint32_t key, GfxPairStorageControl *control, uint32_t *found_index);

static uint32_t pairs[] = { 9, 10, 0xffffffffu, 1234, 5, 0, 'C', 5678 };

int main(void)
{
    char extended_name[2];
    GfxPairStorageControl table = { {4, 0}, 3, pairs };
    uint32_t index = 0x12345678;

    extended_name[0] = (char)0xff;
    extended_name[1] = 0;
    g_nativeNamedPairStorage = table;
    /* The signed first byte hashes to -1. Slot 3 collides, so the scan wraps. */
    if (Gfx_FindNamedResource(extended_name) != 1234)
        ExitProcess(42);
    if (Gfx_FindNamedResource("C") != 5678 || Gfx_FindNamedResource("B") != 0)
        ExitProcess(43);
    if (Gfx_FindNamePair(5, &table, &index) != 0 || index != 2)
        ExitProcess(44);
    if (Gfx_FindNamePair(0xffffffffu, &table, &pairs[3]) != 1 || pairs[3] != 1)
        ExitProcess(45);
    return 0;
}
