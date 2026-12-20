#include "lisa3d.h"
#include <string.h>

extern volatile LisaRasterPerspectiveVertexWork g_lisaPerspectiveCurrentVertex;
extern volatile LisaRasterPerspectiveSortWork g_lisaPerspectiveSortWork;

static uint8_t tex_buf[65536];
static uint8_t lookup_raw[65536 + 256];

int main(void)
{
    uint8_t fb[128 * 64];
    uint8_t *lookup = (uint8_t *)(((uintptr_t)lookup_raw + 255u) & ~255u);
    int i, drawn = 0;

    memset(fb, 0xaa, sizeof(fb));
    for (i = 0; i < 65536; ++i) {
        tex_buf[i] = (uint8_t)((i * 11 + (i >> 8) * 5 + 0x17) & 0xff);
        lookup[i] = (uint8_t)((i ^ (i >> 8) ^ 0x42) & 0xff);
    }
    Lisa_InitRasterizerPerspectiveTables(128, 64, 0);

    g_lisaRasterCommandFrame = fb;
    g_lisaRasterizerWidth = 128;
    g_lisaRasterClipLeftFixed = 0;
    g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = 127 << 8;
    g_lisaRasterClipBottomBound = 63 << 8;

    memset((void *)&g_lisaPerspectiveSortWork, 0, sizeof(g_lisaPerspectiveSortWork));
    g_lisaPerspectiveSortWork.vertices[0].x8_8 = 20 << 8;
    g_lisaPerspectiveSortWork.vertices[0].y8_8 = 4 << 8;
    g_lisaPerspectiveSortWork.vertices[0].depth_word = 4096;
    g_lisaPerspectiveSortWork.vertices[0].u_word = 1024;
    g_lisaPerspectiveSortWork.vertices[0].v_word = 1024;

    g_lisaPerspectiveSortWork.vertices[1].x8_8 = 60 << 8;
    g_lisaPerspectiveSortWork.vertices[1].y8_8 = 12 << 8;
    g_lisaPerspectiveSortWork.vertices[1].depth_word = 4096;
    g_lisaPerspectiveSortWork.vertices[1].u_word = 8192;
    g_lisaPerspectiveSortWork.vertices[1].v_word = 2048;

    g_lisaPerspectiveSortWork.vertices[2].x8_8 = 28 << 8;
    g_lisaPerspectiveSortWork.vertices[2].y8_8 = 22 << 8;
    g_lisaPerspectiveSortWork.vertices[2].depth_word = 4096;
    g_lisaPerspectiveSortWork.vertices[2].u_word = 2048;
    g_lisaPerspectiveSortWork.vertices[2].v_word = 8192;

    g_lisaPerspectiveCurrentVertex.x8_8 = 20 << 8;
    g_lisaPerspectiveCurrentVertex.y8_8 = 4 << 8;
    g_lisaPerspectiveCurrentVertex.depth_word = 4096;
    g_lisaPerspectiveCurrentVertex.u_word = 1024;
    g_lisaPerspectiveCurrentVertex.v_word = 1024;

    memset((void *)&g_lisaPerspectiveEdgeSetup, 0, sizeof(g_lisaPerspectiveEdgeSetup));
    g_lisaPerspectiveEdgeSetup.upper_delta_y8_8 = 8 << 8;
    g_lisaPerspectiveEdgeSetup.lower_delta_y8_8 = 10 << 8;
    g_lisaPerspectiveEdgeSetup.upper_rows = 8;
    g_lisaPerspectiveEdgeSetup.lower_rows = 10;

    memset((void *)&g_lisaPerspectiveGradientWork, 0, sizeof(g_lisaPerspectiveGradientWork));
    g_lisaPerspectiveGradientWork.long_x_slope = 0.44f;
    g_lisaPerspectiveGradientWork.upper_x_slope.real = 5.0f;
    g_lisaPerspectiveGradientWork.long_depth_length = 1.0f;
    g_lisaPerspectiveGradientWork.upper_depth_length.real = 1.0f;
    g_lisaPerspectiveGradientWork.upper_is_left = 0;

    memset((void *)&g_lisaPerspectiveLowerGradients, 0, sizeof(g_lisaPerspectiveLowerGradients));
    g_lisaPerspectiveLowerGradients.x_slope.real = -3.2f;
    g_lisaPerspectiveLowerGradients.length_scale.real = 1.0f / (float)(10 << 8);
    g_lisaPerspectiveLowerGradients.depth_length.real = 1.0f;

    g_lisaPerspectiveLongEdgeScale = 1.0f / (float)(18 << 8);
    g_lisaPerspectiveUpperEdgeScale.real = 1.0f / (float)(8 << 8);

    g_lisaPerspectiveTextureContext.page = tex_buf;
    g_lisaPerspectiveTextureContext.lookup = lookup;
    g_lisaPerspectiveTextureContext.flags = 0;

    Lisa_DrawPerspectiveTrianglePhases();

    if (g_lisaPerspectiveClipWork.top_skip8_8 != 0u) return 86;
    if (g_lisaPerspectiveEdgeSetup.lower_delta_y8_8 != (uint32_t)(10 << 8)) return 86;
    for (i = 0; i < (int)sizeof(fb); ++i) {
        if (fb[i] != 0xaa) ++drawn;
    }
    if (drawn == 0) return 86;
    return 0;
}
