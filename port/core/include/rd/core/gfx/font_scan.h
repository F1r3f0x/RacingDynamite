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
typedef struct {
    RdFontSlot *slots;
    int32_t *initialized, *error;
    void *context;
    uint32_t (*create)(void *, int32_t width, int32_t height, int32_t stride, const uint8_t *pixels);
    void (*release)(void *, uint32_t);
} RdFontRuntime;
int rd_font_init(RdFontRuntime *);
int rd_font_unload(RdFontRuntime *, int id);
int rd_font_shutdown(RdFontRuntime *);
int rd_font_parse(RdFontRuntime *, const uint8_t *data, size_t size);
int rd_font_load(RdFontRuntime *, const uint8_t *data, size_t size);
enum RdSystemFile { RD_SYSTEM_SHEET, RD_SYSTEM_PODIUM, RD_SYSTEM_PALETTE, RD_SYSTEM_FONT };
typedef int32_t (*RdSystemLoad)(void *, enum RdSystemFile, const char *path);
typedef struct {
    int32_t width, height, stride, field_18, field_1c;
    const uint8_t *pixels;
} RdSystemSprite;
int rd_system_fonts(RdFontSlot *slots, int32_t ids[8], RdSystemLoad load, void *context);
void rd_system_art(uint8_t *lookup, const uint8_t *picture, RdSystemSprite sprites[5]);
void rd_font_menu(RdFontSlot *slots);
int rd_font_width(const RdFontSlot *slots, int id, const char *text, size_t length, int *error);
int rd_font_draw(const RdFontSlot *slots, int id, const char *text, size_t length,
                 int x, int y, void *context, RdGlyphDraw draw);
#ifdef __cplusplus
}
#endif
