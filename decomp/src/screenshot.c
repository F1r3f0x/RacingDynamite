#include "screenshot.h"

#include <stdint.h>
#include <stdio.h>

#include "file.h"
#include "mem.h"
/* Preserve the pinned compiler's original width-first multiply operands.
 * These declarations agree with platform.h; see the schedule evidence. */
extern int32_t g_gameHeight563C10;
extern int32_t g_gameWidth553000;
#include "platform.h"
#include "race.h"

typedef char Screenshot_PointerMustBe32Bits[(sizeof(void *) == 4) ? 1 : -1];
typedef char Screenshot_IntMustBe32Bits[(sizeof(int) == 4) ? 1 : -1];
typedef char Screenshot_WordMustBe16Bits[(sizeof(uint16_t) == 2) ? 1 : -1];

volatile uint32_t g_screenshotSequence4949C8 = 0; /* VA 0x004949C8 */

/* @original Screenshot_SaveTGA (IGN_WIN.EXE @ 0x00446040, original source unknown)
 * @fidelity EXACT
 * The CRT formatting routine and the four validated subsystem interfaces are
 * external boundaries. Their return values and the original lack of guards
 * are preserved; the screenshot routine itself returns no meaningful value.
 */
void Screenshot_SaveTGA(void)
{
    char filename[16];
    uint32_t previous_sequence;
    uint32_t frame_bytes;
    uint32_t allocation_size;
    int32_t index;
    uint32_t header_width;
    uint32_t header_height;
    int pool_id;
    uint8_t *allocation;
    volatile uint8_t *output;
    volatile uint8_t *framebuffer;
    volatile uint8_t *palette_output;

    pool_id = Mem_CreatePool((const char *)0);
    previous_sequence = g_screenshotSequence4949C8;
    g_screenshotSequence4949C8 = previous_sequence + 1U;
    sprintf(filename, "IGN%d.TGA", (int32_t)previous_sequence);

    frame_bytes = (uint32_t)(g_gameWidth553000) * (uint32_t)(g_gameHeight563C10);
    allocation_size = frame_bytes + 0x312U;
    allocation = (uint8_t *)Mem_Calloc(pool_id, allocation_size);
    output = (volatile uint8_t *)allocation;

    output[0] = 0;
    output[1] = 1;
    output[2] = 1;
    output[3] = 0;
    output[4] = 0;
    output[5] = 0;
    output[6] = 1;
    output[7] = 0x18;
    output[8] = 0;
    output[9] = 0;
    output[10] = 0;
    output[11] = 0;
    /* The original clears these bytes before the later WORD replacements. */
    output[12] = 0;
    output[13] = 0;
    output[14] = 0;
    output[15] = 0;
    output[16] = 8;
    output[17] = 0x20;
    header_width = (uint32_t)g_gameWidth553000;
    *(volatile uint16_t *)(output + 12) = (uint16_t)header_width;
    header_height = (uint32_t)g_gameHeight563C10;
    *(volatile uint16_t *)(output + 14) = (uint16_t)header_height;

    palette_output = output + 0x14;
    for (index = 0; index < 0x300; index += 3) {
        palette_output[0] = ((volatile uint8_t *)g_pTrackCOL)[8 + index];
        palette_output[-1] = ((volatile uint8_t *)g_pTrackCOL)[9 + index];
        palette_output[-2] = ((volatile uint8_t *)g_pTrackCOL)[10 + index];
        palette_output += 3;
    }

    framebuffer = (volatile uint8_t *)g_gameSurfaceBuffer563DB0;
    for (index = 0; (int32_t)((uint32_t)(g_gameWidth553000) * (uint32_t)(g_gameHeight563C10)) > index; ++index)
        /* Explicit checked-width address arithmetic retains the original SIB. */
        *(volatile uint8_t *)((uint32_t)output + (uint32_t)index + 0x312) = framebuffer[index];

    frame_bytes = (uint32_t)(g_gameWidth553000) * (uint32_t)(g_gameHeight563C10);
    allocation_size = frame_bytes + 0x312U;
    File_Write(filename, (const void *)output, allocation_size);
    Mem_DestroyPool(pool_id);
}
