#include "geputget.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>

void Gfx_CopyPrimitiveKind3Parameters(const void *source, void **destination);
void Gfx_CopyParameterChainSlots(const void *source, void *destination);

int main(void)
{
    uint32_t parent[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    uint32_t second[4] = { 13, 0x11223344, 0, 0x5a };
    uint32_t first[4] = { 15, 0x55667788, 0, 0xfedcba };
    uint32_t slots[6];
    void *copy;

    /* This caller reserves only the first output word. */
    Gfx_CopyPrimitiveKind3Parameters(parent, &copy);
    if (!copy || memcmp(copy, parent, sizeof(parent)))
        ExitProcess(42);
    free(copy);

    /* Use a full-size destination for nonempty chains. */
    first[2] = (uint32_t)second;
    memset(slots, 0xa5, sizeof(slots));
    Gfx_CopyParameterChainSlots(first, slots);
    if (!slots[0] || !slots[2] || slots[4] ||
        slots[1] != 0xa5a5a5a5u || slots[3] != slots[1] || slots[5] != slots[1] ||
        memcmp((void *)slots[0], first, 15) || memcmp((void *)slots[2], second, 13))
        ExitProcess(43);
    free((void *)slots[0]);
    free((void *)slots[2]);
    return 0;
}
