/* Table release and signed resource-table traversal.
 * C++ is the selected reconstruction frontend; historical language and
 * translation-unit boundaries remain unknown. The public ABI stays C.
 * See docs/ghidra/windows_graphics_table_walk_cpp.md.
 */
#ifdef __cplusplus
extern "C" {
#endif
#include "geputget.h"
extern void free(void *pointer);

/* @original Gfx_FreeTrackedBytes (IGN_WIN.EXE @ 0x0045F5F0, original source unknown)
 * Clear the first matching slot before free, then read the live cursor.
 * Preserve NULL/unknown pointers and duplicate entries; no new guards.
 */
void Gfx_FreeTrackedBytes(void *pointer)
{
    int32_t index;
    const volatile uint32_t *slot;
    uint32_t storage;

    if (pointer == 0) return;
    index = 0;
    if (g_nativePrimitiveRecordControl.capacity <= index) return;
    slot = (const volatile uint32_t *)g_nativePrimitiveRecordControl.records;
    do {
        if (*slot == (uint32_t)pointer) {
            storage = (uint32_t)g_nativePrimitiveRecordControl.records;
            *(volatile uint32_t *)(storage + (uint32_t)index * 4u) = 0;
            free(pointer);
            if (index < (int32_t)g_nativePrimitiveRecordControl.opaque_prefix[0]) {
                g_nativePrimitiveRecordControl.opaque_prefix[0] = (uint32_t)index;
            }
            return;
        }
        ++slot;
        ++index;
    } while (index < g_nativePrimitiveRecordControl.capacity);
}

/* @original Gfx_NextOccupiedResourceId (IGN_WIN.EXE @ 0x0045F770, original source unknown) */
/* Read the signed capacity even for a negative ID. The record table is
 * needed only when a subsequent slot lies inside that cached limit. */
int32_t Gfx_NextOccupiedResourceId(int32_t current, const volatile GfxPointerTable *control)
{
    const volatile uint32_t *slot;
    int32_t capacity;

    capacity = control->capacity;
    if (current >= capacity) return -1;
    if (current < 0) return -1;
    ++current;
    if (current < capacity) {
        slot = (const volatile uint32_t *)control->records + current;
        do {
            if (*slot != 0) return current;
            ++slot;
            ++current;
        } while (current < capacity);
    }
    return -1;
}

#ifdef __cplusplus
}
#endif
