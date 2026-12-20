#include "lisa3d.h"
#include <string.h>

static uint8_t lookup_raw[256 * 256 + 256];

int main(void)
{
    uint8_t fb[32 * 32];
    uint8_t *lookup = (uint8_t *)(((uintptr_t)lookup_raw + 255u) & ~255u);
    int i;

    memset(fb, 0xaa, sizeof(fb));
    for (i = 0; i < 256 * 256; ++i) {
        lookup[i] = (uint8_t)((i ^ (i >> 8) ^ 0x35) & 0xff);
    }

    g_lisaRasterCommandFrame = fb;
    g_lisaRasterCommandLookup = lookup;
    g_lisaRasterizerWidth = 32;
    g_lisaRasterCommandClip.left = 2;
    g_lisaRasterCommandClip.top = 1;
    g_lisaRasterCommandClip.right = 14;
    g_lisaRasterCommandClip.bottom = 8;

    memset((void *)&g_lisaShadedTrianglePacket, 0, sizeof(g_lisaShadedTrianglePacket));
    g_lisaShadedTrianglePacket.color_index_word = 3;

    memset((void *)&g_lisaShadedTriangleWork, 0, sizeof(g_lisaShadedTriangleWork));
    g_lisaShadedTriangleWork.top_y = 0;
    g_lisaShadedTriangleWork.rows_remaining = 4;
    g_lisaShadedTriangleWork.left.parts.integer_word = 4;
    g_lisaShadedTriangleWork.right.parts.integer_word = 10;
    g_lisaShadedTriangleWork.left_step = 0x00010000u;
    g_lisaShadedTriangleWork.right_step = 0x00020000u;
    g_lisaShadedTriangleWork.left_shade = 0x00100000u;
    g_lisaShadedTriangleWork.right_shade = 0x00800000u;
    g_lisaShadedTriangleWork.left_shade_step = 0x00020000u;
    g_lisaShadedTriangleWork.right_shade_step = 0x00040000u;

    Lisa_DrawShadedTriangleRows(&g_lisaShadedTrianglePacket);

    if (g_lisaShadedTriangleRows[0].right_shade != 0x00840000u) return 86;
    if (g_lisaShadedTriangleRows[0].width_difference != 7u) return 86;
    if (g_lisaShadedTriangleRows[0].frame_delta != 37u) return 86;
    if (fb[1 * 32 + 12] != lookup[(3 << 8) | 0x84]) return 86;
    if (fb[1 * 32 + 5] != lookup[(3 << 8) | 0x11]) return 86;
    if (fb[0 * 32 + 4] != 0xaa) return 86;
    return 0;
}
