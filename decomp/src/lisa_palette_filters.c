/* Adjacent original LISA palette/filter entries; original filename unknown. */
#include "lisa_palette_filters.h"
#include <stddef.h>

/* Borrowed stack view after the sole EBX save; no runtime storage. */
typedef struct LisaPaletteConversionFrame {
    uint32_t saved_ebx;
    void *return_address;
    const volatile uint8_t *source;
    volatile LisaTexturePaletteColor *destination;
} LisaPaletteConversionFrame;
enum {
    PC_WORD = sizeof(uint32_t),
    PC_SOURCE = offsetof(LisaPaletteConversionFrame,source),
    PC_DESTINATION = offsetof(LisaPaletteConversionFrame,destination),
    PC_COLORS = 256,
    PC_INPUT_STRIDE = sizeof(((LisaTexturePaletteColor *)0)->channels),
    PC_OUTPUT_STRIDE = sizeof(LisaTexturePaletteColor)
};
typedef char LisaPaletteConversionLayout[(sizeof(LisaPaletteConversionFrame)==16 &&
    sizeof(void *)==4 && PC_WORD==4 &&
    offsetof(LisaPaletteConversionFrame,saved_ebx)==0 &&
    offsetof(LisaPaletteConversionFrame,return_address)==4 &&
    PC_SOURCE==8 && PC_DESTINATION==12 &&
    PC_INPUT_STRIDE==3 && PC_OUTPUT_STRIDE==4 &&
    offsetof(LisaTexturePaletteColor,channels)==0 &&
    offsetof(LisaTexturePaletteColor,opaque)==3) ? 1 : -1];

/* @original Lisa_ConvertPaletteRGB24ToRGB32 (IGN_WIN.EXE @ 0x00447F10, original source unknown)
 * Leave the fourth output byte alone and preserve the interleaved accesses
 * when the input and output overlap. */
int32_t Lisa_ConvertPaletteRGB24ToRGB32(const volatile uint8_t *source,
    volatile LisaTexturePaletteColor *destination)
{
    int32_t remaining;
    volatile LisaTexturePaletteColor *output;
    const volatile uint8_t *rgb;

    rgb = source;
    output = destination;
    remaining = PC_COLORS;

    do {
        output->channels[0] = rgb[0];
        output->channels[1] = rgb[1];
        output->channels[2] = rgb[2];
        rgb += PC_INPUT_STRIDE;
        ++output;
        --remaining;
    } while (remaining != 0);
    return remaining;
}

/* @original Lisa_SelectTextureFilter (IGN_WIN.EXE @ 0x00447F40, original source unknown) */
void Lisa_SelectTextureFilter(const volatile uint8_t *source,
    volatile uint8_t *destination, int32_t width, int32_t height, int32_t stride,
    const volatile LisaTexturePaletteColor *palette, uint32_t unused,
    int32_t distance)
{
    if (distance == 0) {
        Lisa_FilterTexture2x2(source,destination,width,height,stride,palette,unused);
    } else {
        Lisa_FilterTextureBlock(source,destination,width,height,stride,palette,unused,distance);
    }
}
