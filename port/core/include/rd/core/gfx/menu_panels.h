#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct { int x, cell, width, offset, alternate; } RdMenuPanel;
int rd_draw_panels(uint8_t *dest, ptrdiff_t bytes, int pitch, const uint8_t *tiles,
                   const RdMenuPanel *panels, size_t count);

#ifdef __cplusplus
}
#endif
