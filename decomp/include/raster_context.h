#ifndef IGNITION_RASTER_CONTEXT_H
#define IGNITION_RASTER_CONTEXT_H

#include <stdint.h>
#include <stddef.h>

typedef struct MenuRasterContext {
    int32_t command_list;
    uint8_t *framebuffer;
    uint8_t *secondary_buffer;
    uint8_t *lookup;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} MenuRasterContext;
typedef char MenuRasterContextSize[(sizeof(MenuRasterContext) == 32) ? 1 : -1];
typedef char MenuRasterContextFrameOffset[(offsetof(MenuRasterContext, framebuffer) == 4) ? 1 : -1];
typedef char MenuRasterContextBoundsOffset[(offsetof(MenuRasterContext, left) == 16) ? 1 : -1];
extern volatile MenuRasterContext g_menuRasterContext; /* VA 0x00498730 */

#endif
