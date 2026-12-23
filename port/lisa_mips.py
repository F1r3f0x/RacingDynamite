"""Use Lisa's texture loops with per-sheet storage and a per-instance color cube."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_FilterTexture2x2', 'Lisa_FilterTextureBlock',
             'Lisa_GenerateTextureSpanTable', 'Lisa_GenerateMipmaps', 'Lisa_LoadOrCreateShadingTable',
             'Lisa_ConvertPaletteRGB24ToRGB32', 'Lisa_SelectTextureFilter')


def generate(source, palette_filters_source):
    output = '''#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t channels[3]; uint8_t opaque; } LisaTexturePaletteColor;
typedef struct { uint32_t key; struct { uint8_t pixels[4][4]; } pattern; } LisaTexturePatternCacheEntry;
enum { PC_COLORS = 256, PC_INPUT_STRIDE = 3 };
'''
    for name in FUNCTIONS[:2]:
        start = source.index('void ' + name + '(')
        body = source[start:source.index('\n}', start)+2]
        body = body.replace('uint32_t unused', 'const uint8_t *g_lisaRgbPaletteLookup').replace('    (void)unused;\n', '')
        # Do not form pointers past the allocation on the last tile row.
        body = body.replace('        destination += stride;', '        if (y + 1 < height) destination += stride;')
        body = body.replace('        source += stride;', '        if (y + 1 < height) source += stride;')
        output += '\nstatic ' + body + '\n'

    # Reuse palette conversion and filter dispatch directly from lisa_palette_filters.c.
    for name, sig_prefix in (('Lisa_ConvertPaletteRGB24ToRGB32', 'int32_t '), ('Lisa_SelectTextureFilter', 'void ')):
        start = palette_filters_source.index(sig_prefix + name + '(')
        body = palette_filters_source[start:palette_filters_source.index('\n}', start)+2]
        if name == 'Lisa_SelectTextureFilter':
            body = body.replace('uint32_t unused', 'const uint8_t *g_lisaRgbPaletteLookup')
            body = body.replace('const volatile uint8_t *source,\n    volatile uint8_t *destination',
                                'const uint8_t *source,\n    uint8_t *destination')
            body = body.replace('const volatile LisaTexturePaletteColor *palette',
                                'const LisaTexturePaletteColor *palette')
            body = body.replace('unused', 'g_lisaRgbPaletteLookup')
        output += '\n' + body + '\n'

    span = source.split('void Lisa_GenerateTextureSpanTable(', 1)[1].split('\n}', 1)[0]
    output += '''
static int Lisa_GenerateTextureSpanTable(const uint8_t *source,
    const LisaTexturePaletteColor *palette, const uint8_t *g_lisaRgbPaletteLookup,
    int32_t height, uint8_t **strips)
{
    LisaTexturePatternCacheEntry *cache, *entry;
    uint32_t key, bucket, index;
    int32_t strip, x, y, u, v, channel, i;
    int32_t color[4][3], left[3], right[3], sum[3], error[3];
    const uint8_t *top, *bottom;
    uint8_t *dst, *plane, texel[4], chosen;
    cache = calloc(65536, sizeof(*cache));
    if (!cache) return 0;
    for (strip = 0; strip < 4; ++strip) {
        plane = strips[strip];
''' + span[span.index('        for (y = 0;'):span.index('                /* Two cached rows')] + '''
                for (v = 0; v < 4; ++v)
                    memcpy(dst + v*256, entry->pattern.pixels[v], 4);
            }
        }
    }
    free(cache);
    return 1;
}
'''
    mip = source.split('int32_t Lisa_GenerateMipmaps(', 1)[1].split('\n}', 1)[0]
    # Keep palette packing and tile traversal. Linux preallocates the planes
    # and resolves repeated bindings at lookup. No Windows progress busy loop.
    output += '''
int rd_lisa_mips(uint8_t **planes, uint8_t **strips, int32_t levels,
    int32_t tile_width, int32_t tile_height, int32_t sheet_height,
    const uint8_t *option, const uint8_t *rgb_palette)
{
    LisaTexturePaletteColor palette[256];
    int32_t x, y, columns, rows, level, limit;
    uint32_t offset;
    uint8_t *source = planes[0], *plane;
    Lisa_ConvertPaletteRGB24ToRGB32(rgb_palette, palette);
    limit = levels - 1;
    rows = sheet_height / tile_height;
    for (level = 0; level < limit; ++level) {
        plane = planes[level+1];
        if (rows > 0) {
            columns = 256 / tile_width;
            for (y = 0; y < rows; ++y) {
                offset = (uint32_t)y * (uint32_t)tile_height * 256u;
                for (x = 0; x < columns; ++x) {
                    Lisa_SelectTextureFilter(source+offset, plane+offset,
                        tile_width, tile_height, 256, palette, option, level);
                    offset += (uint32_t)tile_width;
                }
            }
        }
        source = plane;
    }
    return !strips || Lisa_GenerateTextureSpanTable(planes[0], palette, option, sheet_height, strips);
}
'''
    shading = source.split('void Lisa_LoadOrCreateShadingTable(', 1)[1].split('\n}', 1)[0]
    output += '''
uint32_t rd_lisa_cache_key(const uint8_t *rgb_palette)
{
    uint32_t checksum = 0;
    int32_t i;
''' + shading[shading.index('    for (i = 0;'):shading.index('    path[0]')] + '''    return checksum & 0xffff;
}
'''
    return output


if __name__ == '__main__':
    palette_filters = Path(sys.argv[2]) if len(sys.argv) == 4 else Path(sys.argv[1]).with_name('lisa_palette_filters.c')
    out_path = Path(sys.argv[3]) if len(sys.argv) == 4 else Path(sys.argv[2])
    out_path.write_text(generate(Path(sys.argv[1]).read_text(), palette_filters.read_text()))
