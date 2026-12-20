#include "lisa3d.h"

static uint8_t g_fb[64 * 48];
static uint8_t g_lut[65536];

int main(void)
{
    LisaRasterFlatLineCommand cmd;
    int y;

    g_lisaRasterizerWidth = 64;
    for (y = 0; y < 48; ++y) {
        g_lisaRowOffsets[y] = (uint32_t)(y * 64);
    }
    g_lisaRasterCommandFrame = g_fb;
    g_lisaRasterCommandLookup = g_lut;
    g_lisaRasterCommandClip.left = 0;
    g_lisaRasterCommandClip.top = 0;
    g_lisaRasterCommandClip.right = 63;
    g_lisaRasterCommandClip.bottom = 47;
    g_lut[0x0305] = 0x42;

    /* dx=11 (2..12), dy=4 (2..5): major_per_minor=2, fraction=0xc000.
     * With err=0x7fffu, row 0 carries (0x7fff+0xc000 > 0xffff -> 3 px: x=2,3,4).
     * With err=0x0000u, row 0 does not carry (0x0000+0xc000 <= 0xffff -> 2 px: x=2,3). */
    cmd.opcode = 11u;
    cmd.endpoints[0].x8_8 = 2u << 8;
    cmd.endpoints[0].y8_8 = 2u << 8;
    cmd.endpoints[0].opaque_word = 0u;
    cmd.endpoints[1].x8_8 = 12u << 8;
    cmd.endpoints[1].y8_8 = 5u << 8;
    cmd.endpoints[1].opaque_word = 0u;
    cmd.color_index_word = 3u;
    cmd.shading_word = 5u << 8;

    Lisa_DrawRasterFlatLine(&cmd);
    if (g_fb[2 * 64 + 2] != 0x42 || g_fb[2 * 64 + 4] != 0x42 || g_fb[5 * 64 + 12] != 0x42) {
        return 1;
    }
    return 0;
}
