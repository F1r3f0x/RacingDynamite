/* Caller-owned graphics resource ID arrays; original source unit unknown. */
#include "geputget.h"
#include "graphics_id_list.h"

/* @original Gfx_AppendResourceId (IGN_WIN.EXE @ 0x004636B0, original source unknown)
 * Capture old storage, keep count live and publish only after freeing old storage.
 * The 32-bit allocation/store/count wrap and unchecked failures are intentional.
 */
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id)
{
    volatile int32_t *live_count = count;
    uint32_t * volatile *live_records = records;
    uint32_t *old_records, *new_records, *source, *destination;
    int32_t length, index;

    length = *live_count;
    old_records = *live_records;
    if (length % 50 == 0) {
        destination = Gfx_AllocBytes((uint32_t)length * 4u + 200u);
        new_records = destination;
        index = 0;
        if (index < *live_count) {
            source = old_records;
            do {
                *destination++ = *source++;
                ++index;
            } while (index < *live_count);
        }
        Gfx_FreeBytes(old_records);
        *live_records = new_records;
    }
    length = *live_count;
    destination = *live_records;
    destination[(uint32_t)length] = id;
    ++*(volatile uint32_t *)count;
}
