#include "lisa3d.h"

static uint8_t g_fb[64 * 48];
static uint8_t g_lut[131072];

int main(void)
{
    LisaRasterLookupLineCommand cmd;
    uint8_t *base = (uint8_t *)(((uintptr_t)g_lut + 0xffffu) & ~0xffffu);
    int y;

    g_lisaRasterizerWidth = 64;
    for (y = 0; y < 48; ++y) {
        g_lisaRowOffsets[y] = (uint32_t)(y * 64);
    }
    g_lisaRasterCommandFrame = g_fb;
    g_lisaRasterCommandLookup = base;
    g_lisaRasterCommandClip.left = 0;
    g_lisaRasterCommandClip.top = 0;
    g_lisaRasterCommandClip.right = 63;
    g_lisaRasterCommandClip.bottom = 47;
    g_fb[2 * 64 + 2] = 0x11;
    base[0x0211] = 0x77;

    cmd.opcode = 13u;
    cmd.endpoints[0].x8_8 = 2u << 8;
    cmd.endpoints[0].y8_8 = 2u << 8;
    cmd.endpoints[0].opaque_word = 0u;
    cmd.endpoints[1].x8_8 = 12u << 8;
    cmd.endpoints[1].y8_8 = 10u << 8;
    cmd.endpoints[1].opaque_word = 0u;
    cmd.lookup_base = base;
    cmd.shade_start = 0x0200u;
    cmd.shade_end = 0x0a00u;

    Lisa_DrawRasterLookupLine(&cmd);
    return (g_fb[2 * 64 + 2] == 0x77) ? 0 : 1;
}
