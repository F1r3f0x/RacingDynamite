#include "lisa3d.h"
#include <string.h>

extern volatile LisaRasterPerspectiveVertexWork g_lisaPerspectiveCurrentVertex;
extern volatile float g_lisaPerspectiveScale;
extern volatile float g_lisaPerspectiveReciprocals[17];

static uint8_t tex_buf[65536];
static uint8_t lookup_raw[65536 + 256];

int main(void)
{
    uint8_t fb[128 * 64];
    uint8_t *lookup = (uint8_t *)(((uintptr_t)lookup_raw + 255u) & ~255u);
    int i, drawn = 0;

    memset(fb, 0xaa, sizeof(fb));
    for (i = 0; i < 65536; ++i) {
        tex_buf[i] = (uint8_t)((i * 13 + (i >> 8) * 7 + 0x21) & 0xff);
        lookup[i] = (uint8_t)((i ^ (i >> 8) ^ 0x5a) & 0xff);
    }
    Lisa_InitRasterizerPerspectiveTables(128, 64, 0);

    g_lisaRasterCommandFrame = fb;
    g_lisaRasterizerWidth = 128;
    g_lisaRasterClipLeftFixed = 0;
    g_lisaRasterClipRightBound = 127 << 8;

    memset((void *)&g_lisaPerspectiveGradientWork, 0, sizeof(g_lisaPerspectiveGradientWork));
    g_lisaPerspectiveGradientWork.long_x_slope = 0.25f;
    g_lisaPerspectiveGradientWork.upper_x_slope.real = 1.5f;
    g_lisaPerspectiveGradientWork.long_depth_length = 1.0f;
    g_lisaPerspectiveGradientWork.long_depth_delta = 0.1f;
    g_lisaPerspectiveGradientWork.upper_depth_length.real = 1.0f;
    g_lisaPerspectiveGradientWork.upper_depth_delta.real = 0.2f;
    g_lisaPerspectiveGradientWork.long_u_delta = 1000;
    g_lisaPerspectiveGradientWork.long_v_delta = 800;
    g_lisaPerspectiveGradientWork.upper_u_delta = 1200;
    g_lisaPerspectiveGradientWork.upper_v_delta = 900;
    g_lisaPerspectiveGradientWork.long_z_delta = 200;
    g_lisaPerspectiveGradientWork.upper_z_delta = 300;
    g_lisaPerspectiveGradientWork.upper_is_left = 0;

    g_lisaPerspectiveCurrentVertex.x8_8 = 10 << 8;
    g_lisaPerspectiveCurrentVertex.y8_8 = 4 << 8;
    g_lisaPerspectiveCurrentVertex.depth_word = 4096;
    g_lisaPerspectiveCurrentVertex.u_word = 512;
    g_lisaPerspectiveCurrentVertex.v_word = 512;

    g_lisaPerspectiveShortEdge.x8_8 = 45 << 8;
    g_lisaPerspectiveShortEdge.y8_8 = 4 << 8;
    g_lisaPerspectiveShortEdge.depth_word = 4096;
    g_lisaPerspectiveShortEdge.u_word = 8192;
    g_lisaPerspectiveShortEdge.v_word = 4096;

    g_lisaPerspectiveRowProgress.last_y8_8 = 6 << 8;
    g_lisaPerspectiveRowProgress.long_y8_8 = 1 << 8;
    g_lisaPerspectiveRowProgress.long_fraction = 0.1f;
    g_lisaPerspectiveLongEdgeScale = 1.0f / (float)(10 << 8);
    g_lisaPerspectiveUpperEdgeScale.real = 1.0f / (float)(10 << 8);
    g_lisaPerspectiveShortY = 1 << 8;
    g_lisaPerspectiveShortFraction = 0.1f;

    g_lisaPerspectiveTextureContext.page = tex_buf;
    g_lisaPerspectiveTextureContext.lookup = lookup;
    g_lisaPerspectiveTextureContext.flags = 0;

    Lisa_DrawPerspectiveRows();

    for (i = 0; i < (int)sizeof(fb); ++i) {
        if (fb[i] != 0xaa) ++drawn;
    }
    if (drawn == 0) return 86;
    if (g_lisaPerspectiveRowWork.pixels != 43u) return 86;
    return 0;
}
