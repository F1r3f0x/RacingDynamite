#include "lisa3d.h"
#include <string.h>

static uint8_t lookup_raw[256 * 256 + 256];

int main(void)
{
    uint8_t fb[64 * 64];
    uint8_t *lookup = (uint8_t *)(((uintptr_t)lookup_raw + 255u) & ~255u);
    LisaRasterShadedTriangleCommand cmd;
    int i, drawn = 0;

    memset(fb, 0xaa, sizeof(fb));
    for (i = 0; i < 256 * 256; ++i) {
        lookup[i] = (uint8_t)((i * 7 + (i >> 8) * 13 + 0x11) & 0xff);
    }
    for (i = 1; i < 1024; ++i) {
        g_lisaReciprocalTable[i] = (uint32_t)(0x10000 / i);
    }
    g_lisaReciprocalTable[0] = 0;
    g_lisaReciprocalTableAddressB = ((uintptr_t)g_lisaReciprocalTable) >> 2;

    g_lisaRasterCommandFrame = fb;
    g_lisaRasterCommandLookup = lookup;
    g_lisaRasterizerWidth = 64;
    g_lisaRasterCommandClip.left = 0;
    g_lisaRasterCommandClip.top = 0;
    g_lisaRasterCommandClip.right = 63;
    g_lisaRasterCommandClip.bottom = 63;

    memset(&cmd, 0, sizeof(cmd));
    cmd.opcode = 16;
    cmd.vertices[0].x8_8 = 10 << 8;
    cmd.vertices[0].y8_8 = 5 << 8;
    cmd.vertices[0].shade8_8 = 0x1000;
    cmd.vertices[1].x8_8 = 30 << 8;
    cmd.vertices[1].y8_8 = 15 << 8;
    cmd.vertices[1].shade8_8 = 0x8000;
    cmd.vertices[2].x8_8 = 12 << 8;
    cmd.vertices[2].y8_8 = 28 << 8;
    cmd.vertices[2].shade8_8 = 0xe000;
    cmd.color_index_word = 4;

    Lisa_DrawRasterShadedTriangle(&cmd);

    if (g_lisaShadedTrianglePacket.color_index_word != 4u) return 86;
    for (i = 0; i < (int)sizeof(fb); ++i) {
        if (fb[i] != 0xaa) ++drawn;
    }
    if (drawn == 0) return 86;
    return 0;
}
