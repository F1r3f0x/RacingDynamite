#ifndef IGNITION_LISA_PALETTE_FILTERS_H
#define IGNITION_LISA_PALETTE_FILTERS_H

#include "lisa3d.h"

/* Original fourth output bytes are untouched; observed successful EAX is zero. */
int32_t Lisa_ConvertPaletteRGB24ToRGB32(const volatile uint8_t *source,
    volatile LisaTexturePaletteColor *destination);
void Lisa_SelectTextureFilter(const volatile uint8_t *source,
    volatile uint8_t *destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t distance);

#endif
