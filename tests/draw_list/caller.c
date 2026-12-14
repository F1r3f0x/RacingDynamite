#include "renderer.h"
#include "geputget.h"
#include "platform.h"

static int vertices[][2] = {{11, -30}, {22, -20}, {33, -10}};
static unsigned int attrs[8] = {0x45678, 0x98765, 100, 101, 102, 103, 104, 105};

int main(void)
{
    unsigned int batch[5], list[4];
    int i;

    if (g_triangleDrawListStride != 4 || g_triangleWorkspacePacket[0] != 18)
        ExitProcess(43);
    for (i = 0; i < 3; ++i)
        batch[i] = (unsigned int)vertices[i];
    batch[3] = (unsigned int)attrs;
    batch[4] = 0;
    list[0] = 7;
    list[1] = (unsigned int)batch;
    list[2] = list[3] = 0;

    /* Exercise real raster setup with all three vertices above the clip. */
    g_triangleViewportState.clip_top_fixed = 0;
    if (!Gfx_InstallSpriteDispatch() || Gfx_DrawListDispatch(list) != 1)
        ExitProcess(44);
    if (g_triangleWorkspacePacket[13] != attrs[0] ||
        (unsigned int)g_triangleWorkspaceARasterTexture != attrs[0])
        ExitProcess(41);
    if (g_triangleWorkspacePacket[0] != 18 || (void *)g_activeSpriteRequest != batch + 4 ||
        g_triangleVertices.x0 != 11 || g_triangleVertices.y2 != -10 ||
        g_triangleVertices.texture_u1 != 102 || g_triangleVertices.texture_v2 != 105)
        ExitProcess(42);
    for (i = 0; i < 6; ++i)
        if (g_triangleWorkspacePacket[i + 7] != attrs[i + 2])
            ExitProcess(45);
    return 0;
}