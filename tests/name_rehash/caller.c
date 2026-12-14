#include "geputget.h"
#include <stdlib.h>
#include <windows.h>

void Gfx_InsertNamePair(uint32_t key, int32_t id, GfxPairStorageControl *control);

int main(void)
{
    GfxPairStorageControl table = { {4, 2}, 3, 0 };
    unsigned int key;

    table.storage = (uint32_t *)calloc(8, sizeof(uint32_t));
    if (!table.storage)
        ExitProcess(41);
    table.storage[0] = 7;
    table.storage[1] = 107;
    table.storage[6] = 3;
    table.storage[7] = 103;
    Gfx_InsertNamePair(11, 111, &table);
    if (table.opaque_prefix[0] != 16 || table.opaque_prefix[1] != 8 || table.limit != 15)
        ExitProcess(42);
    for (key = 3; key <= 11; key += 4)
        if (table.storage[2 * key] != key || table.storage[2 * key + 1] != 100 + key)
            ExitProcess(43);
    free(table.storage);
    return 0;
}
