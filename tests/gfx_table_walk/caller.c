#include "geputget.h"
#include <stdlib.h>
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

#ifdef TEST_FREE
int main(void)
{
    uint32_t slots[8];
    uint32_t pointer_word;
    int32_t cursors[8] = {0, 1, 2, 3, 9, -1, (int32_t)0x80000000u, 0x7FFFFFFF};
    unsigned i, j;
    void *pointer;
    for (i = 0; i != 8; ++i) {
        pointer = malloc(16);
        if (!pointer) ExitProcess(11);
        for (j = 0; j != 8; ++j) slots[j] = 0;
        pointer_word = (uint32_t)(uintptr_t)pointer;
        slots[2] = slots[5] = pointer_word;
        g_nativePrimitiveRecordControl.opaque_prefix[0] = (uint32_t)cursors[i];
        g_nativePrimitiveRecordControl.opaque_prefix[1] = 0x11223344u;
        g_nativePrimitiveRecordControl.capacity = 8;
        g_nativePrimitiveRecordControl.records = slots;
        Gfx_FreeTrackedBytes(pointer);
        if (slots[2] != 0) ExitProcess(42);
        if (slots[5] != pointer_word ||
            (int32_t)g_nativePrimitiveRecordControl.opaque_prefix[0] != (cursors[i] > 2 ? 2 : cursors[i]) ||
            g_nativePrimitiveRecordControl.opaque_prefix[1] != 0x11223344u ||
            g_nativePrimitiveRecordControl.capacity != 8 ||
            g_nativePrimitiveRecordControl.records != slots) ExitProcess(43);
    }
    for (i = 0; i != 8; ++i) slots[i] = 0;
    pointer = malloc(16);
    if (!pointer) ExitProcess(12);
    Gfx_FreeTrackedBytes(pointer); /* Unknown pointer is not freed. */
    Gfx_FreeTrackedBytes(0);
    free(pointer);
    for (i = 0; i != 2; ++i) {
        pointer = malloc(16);
        if (!pointer) ExitProcess(13);
        slots[0] = (uint32_t)(uintptr_t)pointer;
        g_nativePrimitiveRecordControl.capacity = -(int32_t)i;
        Gfx_FreeTrackedBytes(pointer);
        if (slots[0] != (uint32_t)(uintptr_t)pointer) ExitProcess(44);
        free(pointer);
    }
    return 0;
}
#else
static int32_t expected(int32_t current, int32_t capacity, const uint32_t *slots)
{
    if (current < 0 || current >= capacity) return -1;
    for (++current; current < capacity; ++current)
        if (slots[current] != 0) return current;
    return -1;
}

int main(void)
{
    GfxPointerTable control;
    uint32_t slots[8];
    int32_t capacities[5] = {-1, 0, 1, 4, 8};
    int32_t current, want;
    unsigned mask, i, j;
    for (i = 0; i != 5; ++i) {
        control.opaque_prefix[0] = 0x11223344u;
        control.opaque_prefix[1] = 0x55667788u;
        control.capacity = capacities[i];
        control.records = slots;
        for (mask = 0; mask != 256; ++mask) {
            for (j = 0; j != 8; ++j) slots[j] = mask & (1u << j) ? 0xFFFFFFFFu-j : 0;
            for (current = -2; current != 10; ++current) {
                want = expected(current, capacities[i], slots);
                if (Gfx_NextOccupiedResourceId(current, &control) != want) ExitProcess(42);
                if (control.capacity != capacities[i] || control.records != slots ||
                    control.opaque_prefix[0] != 0x11223344u || control.opaque_prefix[1] != 0x55667788u)
                    ExitProcess(43);
                for (j = 0; j != 8; ++j)
                    if (slots[j] != (mask & (1u << j) ? 0xFFFFFFFFu-j : 0)) ExitProcess(44);
            }
        }
    }
    control.capacity = 1; control.records = 0;
    if (Gfx_NextOccupiedResourceId(0, &control) != -1) ExitProcess(45);
    for (i = 0; i != 8; ++i) slots[i] = 0;
    slots[3] = 0xFFFFFFFFu;
    control.capacity = 8; control.records = slots;
    g_nativeSecondaryControl = control; g_nativeLineControl = control;
    g_nativeNamedControl = control; g_nativeImageControl = control;
    if (Gfx_NextSecondaryResourceId(0) != 3 || Gfx_NextLineResourceId(0) != 3 ||
        Gfx_NextNamedResourceId(0) != 3 || Gfx_NextImageResourceId(0) != 3) ExitProcess(46);
    return 0;
}
#endif
