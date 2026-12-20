#include "lisa3d.h"
#include <string.h>

static uint8_t s_tex[65536];
static uint8_t s_fb[256];
static int32_t s_left[4];
static LisaOpaqueSpanPacket s_pkts[4];
static void (*volatile s_keep_opaque)(LisaOpaqueSpanCursor *) = Lisa_DrawOpaqueSpanRows;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    LisaOpaqueSpanCursor cur;
    int i;
    if (!s_keep_opaque) return fail(1);

    for (i = 0; i < 65536; ++i) {
        s_tex[i] = (uint8_t)((i * 37 + (i >> 8) * 13) & 0xff);
    }
    memset(s_fb, 0xaa, sizeof(s_fb));
    memset(s_pkts, 0, sizeof(s_pkts));

    s_left[0] = 2;
    s_pkts[0].right_x = 15;
    s_pkts[0].fraction_low = 0x10;
    s_pkts[0].fraction_high = 0x20;
    s_pkts[0].sampling.packed = 0x0304;
    s_left[1] = 1;
    s_pkts[1].right_x = 4;
    s_pkts[1].fraction_low = 0x00;
    s_pkts[1].fraction_high = 0x10;
    s_pkts[1].sampling.packed = 0x0102;

    g_lisaOpaqueTexturePage = s_tex;
    g_lisaOpaqueColumnStep = 1;
    g_lisaOpaqueFractionStep = 0x00000100u;
    g_lisaRasterizerWidth = 32;

    cur.left_edges = s_left;
    cur.packets = s_pkts;
    cur.frame_row = s_fb;
    cur.row_counter = 2;
    cur.texture_cursor = 0;
    cur.fraction = 0;

    Lisa_DrawOpaqueSpanRows(&cur);
    if (cur.left_edges != s_left + 2) return fail(2);
    if (cur.packets != s_pkts + 2) return fail(3);
    if (cur.frame_row != s_fb + 64) return fail(4);
    /* Row 0 drew 13 pixels starting at col 2; pixel 1 must differ from sentinel 0xaa. */
    if (s_fb[2] == 0xaa || s_fb[14] == 0xaa || s_fb[1] != 0xaa || s_fb[15] != 0xaa)
        return fail(5);
    /* Row 1 drew 3 pixels at cols 1..3. */
    if (s_fb[32 + 1] == 0xaa || s_fb[32 + 3] == 0xaa || s_fb[32 + 0] != 0xaa || s_fb[32 + 4] != 0xaa)
        return fail(6);
    return 0;
}
