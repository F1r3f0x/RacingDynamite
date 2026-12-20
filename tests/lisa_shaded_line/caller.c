#include "lisa3d.h"

static uint8_t g_fb[64 * 48];
static uint8_t g_lut[65536];

int main(void)
{
    LisaRasterShadedLineCommand cmd;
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
    g_lut[0x0302] = 0x55;

    cmd.opcode = 12u;
    cmd.endpoints[0].x8_8 = 2u << 8;
    cmd.endpoints[0].y8_8 = 2u << 8;
    cmd.endpoints[0].opaque_word = 0u;
    cmd.endpoints[1].x8_8 = 12u << 8;
    cmd.endpoints[1].y8_8 = 10u << 8;
    cmd.endpoints[1].opaque_word = 0u;
    cmd.color_index_word = 3u;
    cmd.shade_start = 0x0200u;
    cmd.shade_end = 0x0a00u;

    Lisa_DrawRasterShadedLine(&cmd);
    return (g_fb[2 * 64 + 2] == 0x55) ? 0 : 1;
}
