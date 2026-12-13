#include "geputget.h"
#include "graphics_id_list.h"
#include <stdlib.h>

__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

static uint32_t word(unsigned i)
{
    return 0xFFFFFFFFu - i * 0x1020305u;
}

int main(void)
{
    uint32_t *records = 0;
    uint32_t *buffer;
    uint32_t *slot;
    int32_t count = 0;
    int32_t extremes[5] = {-1, -49, -51, (int32_t)0x80000000u, 0x7FFFFFFF};
    unsigned i, j;

    /* Real production allocation/free and the loader's repeated cdecl call. */
    for (i = 0; i != 161; ++i) {
        Gfx_AppendResourceId(&records, &count, word(i));
        if ((uint32_t)count != i + 1u) ExitProcess(42);
        for (j = 0; j <= i; ++j)
            if (records[j] != word(j)) ExitProcess(43);
    }
    Gfx_FreeBytes(records);

    buffer = (uint32_t *)Gfx_AllocBytes(512u * 4u);
    if (!buffer) ExitProcess(11);
    for (i = 0; i != 512; ++i) buffer[i] = 0xA5A5A5A5u;

    /* The ID store can overwrite count; INC reads that overwritten word. */
    records = buffer;
    buffer[7] = 7u;
    Gfx_AppendResourceId(&records, (int32_t *)&buffer[7], 0xFFFFFFFFu);
    if (buffer[7] != 0 || buffer[6] != 0xA5A5A5A5u || buffer[8] != 0xA5A5A5A5u)
        ExitProcess(44);

    /* The output slot can overwrite the pointer cell itself. */
    count = 5;
    buffer[5] = (uint32_t)(uintptr_t)buffer;
    Gfx_AppendResourceId((uint32_t **)&buffer[5], &count, 0xF00D1234u);
    if (count != 6 || buffer[5] != 0xF00D1234u) ExitProcess(45);

    /* Preserve the original x86 word-address wrap and counter wrap. */
    for (i = 0; i != 5; ++i) {
        records = buffer + 128;
        count = extremes[i];
        slot = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)records + (uint32_t)count * 4u);
        Gfx_AppendResourceId(&records, &count, word(i));
        if (*slot != word(i) || (uint32_t)count != (uint32_t)extremes[i] + 1u)
            ExitProcess(46);
    }
    Gfx_FreeBytes(buffer);
    return 0;
}
