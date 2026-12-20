#include "lisa3d.h"

int main(void)
{
    uint8_t fb[16 * 16];
    uint8_t tex[16];
    uint8_t lut[16];
    LisaRasterQuadSource src;
    LisaRasterQuadMatrix mat;
    LisaRasterQuadCommand cmd;

    g_lisaRasterizerWidth = 16;
    g_lisaRasterCommandFrame = fb;
    g_lisaRasterClipLeftBound = 0;
    g_lisaRasterClipTopRow = 0;
    g_lisaRasterClipRightEnd = 16;
    g_lisaRasterClipBottomRow = 16;
    g_lisaRasterClipLeftFixed = 0;
    g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = 16 << 8;
    g_lisaRasterClipBottomBound = 16 << 8;

    src.origin_x = 0;
    src.origin_y = 0;
    src.u_left = 0;
    src.v_top = 0;
    src.u_right = 0;
    src.v_bottom = 0;
    src.texture_page = tex;
    src.lookup_page = lut;

    mat.u_axis_x16_16 = 0x10000u;
    mat.u_axis_y16_16 = 0u;
    mat.v_axis_x16_16 = 0u;
    mat.v_axis_y16_16 = 0x10000u;

    /* Translate outside the clip rect so Lisa_DrawRasterCompositedTriangle culls safely
     * without requiring full rasterizer table/workspace initialization. */
    cmd.opcode = 7u;
    cmd.source = &src;
    cmd.matrix = &mat;
    cmd.translate_x8_8 = 100u << 8;
    cmd.translate_y8_8 = 100u << 8;

    Lisa_DrawRasterTransformedQuad(&cmd);
    if (g_lisaRasterQuadWork.vertices[0].x8_8 != (100u << 8) ||
        g_lisaRasterQuadWork.vertices[0].y8_8 != (100u << 8)) {
        return 1;
    }
    return 0;
}
