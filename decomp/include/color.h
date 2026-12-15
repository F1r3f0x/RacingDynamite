#ifndef IGNITION_COLOR_H
#define IGNITION_COLOR_H

#include <stdint.h>

extern int32_t * volatile g_tableOfSquares; /* VA 0x0047C67C, points to center of table of squares (0x0063ACD0) */
extern int32_t g_paletteBands[4][256]; /* VA 0x004BCD60..0x004BDD60: 4 brightness bands, -1 terminated */
extern int32_t g_paletteChromaticityGreen[256]; /* VA 0x004BDD60..0x004BE160: (G * 255) / (R + G + B) */
extern int32_t g_paletteChromaticityRed[256]; /* VA 0x004BE160..0x004BE560: (R * 255) / (R + G + B) */

void Color_InitTableOfSquares(void);
int32_t Color_AverageRGB(const uint8_t *rgb);
void Color_AverageRGBPair(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb);
void Color_InterpolateRGB(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb, int32_t alpha);
int32_t Color_FindNearestColor(const int32_t *target_rgb, const uint8_t *palette,
                               uint32_t);
/* Fills a writable 256-by-256 byte table in destination-first store order. */
void Color_GenerateTransparencyTable(uint8_t *table);
void Color_ClassifyPaletteBands(const uint8_t *palette);
void Color_BuildBlendTable(const uint8_t *palette, uint8_t *table, int32_t alpha);
int32_t Color_FindNearestColorBanded(const int32_t *target_rgb, const uint8_t *palette,
                                     uint32_t);
void Color_BuildShadingTableExact(const uint8_t *palette1, int32_t count1,
                                  const uint8_t *palette2, int32_t count2,
                                  uint8_t *table, const uint8_t *target_palette,
                                  uint32_t forwarded_word);
void Color_BuildShadingTableBanded(const uint8_t *palette1, int32_t count1,
                                   const uint8_t *palette2, int32_t count2,
                                   uint8_t *table, const uint8_t *target_palette,
                                   uint32_t forwarded_word);
int32_t Color_ComputeScanlineSteps(int32_t unused, int32_t start_stride, int32_t divisor);
void Color_StepPalette(const uint8_t *cur, const uint8_t *target, uint8_t *dst, int32_t step);
void Color_BlendPalette(const uint8_t *src, const uint8_t *target, uint8_t *dst, int32_t factor);

#endif /* IGNITION_COLOR_H */
