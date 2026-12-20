#include "lisa3d.h"
#include <string.h>

static uint8_t s_tex[65536];
static uint8_t s_fb[64 * 64];
static void (*volatile s_keep_wrapped)(const LisaRasterTexturedCommand *) = Lisa_DrawRasterWrappedUvTriangle;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    LisaRasterTexturedCommand cmd;
    LisaRasterTexCoord uv[3];
    int i;
    int changed = 0;
    if (!s_keep_wrapped) return fail(1);
    if (Lisa_InitRasterizerBridge(64, 64, 8) != 1) return fail(2);

    for (i = 0; i < 65536; ++i) s_tex[i] = (uint8_t)((i * 29 + 7) & 0xff);
    memset(s_fb, 0x55, sizeof(s_fb));

    cmd.opcode = 22;
    cmd.vertices[0].x8_8 = 2 * 256;  cmd.vertices[0].y8_8 = 2 * 256;
    cmd.vertices[1].x8_8 = 28 * 256; cmd.vertices[1].y8_8 = 8 * 256;
    cmd.vertices[2].x8_8 = 10 * 256; cmd.vertices[2].y8_8 = 26 * 256;
    uv[0].u = 0; uv[0].v = 0;
    uv[1].u = 16000; uv[1].v = 2000;
    uv[2].u = 3000; uv[2].v = 16000;
    cmd.uv = uv;
    cmd.texture_page = s_tex;

    g_lisaRasterCommandFrame = s_fb;
    g_lisaRasterizerWidth = 64;
    g_lisaRasterClipLeftBound = 0;
    g_lisaRasterClipTopRow = 0;
    g_lisaRasterClipBottomRow = 64;
    g_lisaRasterClipLeftFixed = 0;
    g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = 64 * 256;
    g_lisaRasterClipBottomBound = 64 * 256;

    Lisa_DrawRasterWrappedUvTriangle(&cmd);
    for (i = 0; i < (int)sizeof(s_fb); ++i) {
        if (s_fb[i] != 0x55) ++changed;
    }
    if (changed < 100) return fail(3);
    if (s_fb[0] != 0x55 || s_fb[63 * 64 + 63] != 0x55) return fail(4);
    if (g_lisaRasterTriangle.x0 != 2 * 256) return fail(5);
    return 0;
}
