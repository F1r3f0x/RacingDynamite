"""Use Lisa's texture loops with per-sheet storage and a per-instance color cube."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_FilterTexture2x2', 'Lisa_FilterTextureBlock',
             'Lisa_GenerateTextureSpanTable', 'Lisa_GenerateMipmaps', 'Lisa_LoadOrCreateShadingTable')


def generate(source):
    output = '''#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t channels[3]; } LisaTexturePaletteColor;
typedef struct { uint32_t key; struct { uint8_t pixels[4][4]; } pattern; } LisaTexturePatternCacheEntry;
'''
    for name in FUNCTIONS[:2]:
        start = source.index('void ' + name + '(')
        body = source[start:source.index('\n}', start)+2]
        body = body.replace('uint32_t unused', 'const uint8_t *g_lisaRgbPaletteLookup').replace('    (void)unused;\n', '')
        # Do not form pointers past the allocation on the last tile row.
        body = body.replace('        destination += stride;', '        if (y + 1 < height) destination += stride;')
        body = body.replace('        source += stride;', '        if (y + 1 < height) source += stride;')
        output += '\nstatic ' + body + '\n'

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
    int32_t i, x, y, columns, rows, level, limit;
    uint32_t offset;
    uint8_t *source = planes[0], *plane;
''' + mip[mip.index('    for (i = 0; i < 256;'):mip.index('    binding = calloc')] + '''
    limit = levels - 1;
    rows = sheet_height / tile_height;
    for (level = 0; level < limit; ++level) {
        plane = planes[level+1];
''' + mip[mip.index('            if (rows > 0)'):mip.index('            next = estimate')].replace('\n    ', '\n')[4:] + '''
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
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
