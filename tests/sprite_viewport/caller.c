#include "renderer.h"
#include "platform.h"

static unsigned char pixels[512];
static GfxSpriteState state = {24, 16, 0xdead, 2, 4, 23, 15, 32, 99, pixels};

int main(void)
{
    GfxSpriteState output;
    if (Gfx_SpriteSetStateNative(&state) != 1)
        ExitProcess(43);
    if (g_triangleViewportState.row_stride != 32 || g_triangleViewportHeight != 16 ||
        g_triangleViewportFramebuffer != pixels || g_spritePixels != pixels)
        ExitProcess(41);
    if (g_triangleViewportState.clip_bottom_integer != 15 ||
        g_triangleViewportState.clip_right_fixed != 23 * 256 ||
        g_spriteClipTopFixed != 4 * 256 || g_spriteClipLeft != 2)
        ExitProcess(42);
    if (!Gfx_SpriteGetStateNative(&output) || output.format != 3 ||
        output.option != 0xdead || output.stride != 32 || output.clip_bottom != 15)
        ExitProcess(44);

    /* A rejected clip leaves the newly configured full surface in effect. */
    state.clip_right = 25;
    if (Gfx_SpriteSetStateNative(&state) != 1 || g_spriteClipLeft ||
        g_spriteClipTop || g_spriteClipRight != 24 || g_spriteClipBottom != 16 ||
        g_triangleViewportState.clip_bottom_integer != 16)
        ExitProcess(45);
    return 0;
}