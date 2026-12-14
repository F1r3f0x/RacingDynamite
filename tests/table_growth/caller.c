#include "geputget.h"
#include <windows.h>
#include <stdlib.h>

void *Gfx_AllocTrackedBytes(uint32_t size);

int main(void)
{
    uint32_t *old = (uint32_t *)malloc(3 * sizeof(uint32_t));
    uint32_t *records;
    void *block;
    int i;

    if (!old)
        ExitProcess(41);
    old[0] = 731;
    old[1] = 197;
    old[2] = 283;
    g_nativePrimitiveRecordControl.opaque_prefix[0] = 3;
    g_nativePrimitiveRecordControl.capacity = 3;
    g_nativePrimitiveRecordControl.records = old;
    block = Gfx_AllocTrackedBytes(31);
    records = g_nativePrimitiveRecordControl.records;
    if (!block || !records || g_nativePrimitiveRecordControl.capacity != 1003 ||
            g_nativePrimitiveRecordControl.opaque_prefix[0] != 3)
        ExitProcess(42);
    if (records[0] != 731 || records[1] != 197 || records[2] != 283)
        ExitProcess(43);
    for (i = 3; i < 1003; ++i)
        if (records[i] != 0)
            ExitProcess(44);
    free(block);
    free(records);
    return 0;
}
