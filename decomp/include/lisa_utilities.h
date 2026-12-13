#ifndef IGNITION_LISA_UTILITIES_H
#define IGNITION_LISA_UTILITIES_H

#include "lisa3d.h"

/* Original filenames unknown; both complete native entries are cdecl. */
int32_t Lisa_FindNearestRGB24(const volatile int32_t *color,
    const volatile uint8_t *palette);
void Lisa_TouchRandomMemory(int32_t iterations);

#endif
