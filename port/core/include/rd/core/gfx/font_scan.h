#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// The original font records use 32-bit sprite handles. Linux stores atlas IDs.
typedef struct {
    int32_t in_use, alignment, field_08, is_proportional, extra_spacing, field_14;
    uint16_t field_18, height, spacing;
    uint8_t glyph_present[224];
    uint32_t glyph_handles[224];
    uint16_t widths[224];
} RdFontSlot;

typedef void (*RdGlyphDraw)(void *, uint32_t, int32_t, int32_t);
void rd_font_init(RdFontSlot *slots);
void rd_font_menu(RdFontSlot *slots);
int rd_font_width(const RdFontSlot *slots, int id, const char *text, size_t length, int *error);
int rd_font_draw(const RdFontSlot *slots, int id, const char *text, size_t length,
                 int x, int y, void *context, RdGlyphDraw draw);
#ifdef __cplusplus
}
#endif
