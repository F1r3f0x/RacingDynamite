#include "geputget.h"
#include "mem.h"
#include "surface.h"
#include <windows.h>
#include <limits.h>

static int unused_surface(void)
{
    return -1;
}

static int unused_sprite(void)
{
    return -2;
}

int main(void)
{
    GfxSpriteWorkspaceBuffer *workspace_a, *workspace_b;

    g_surfaceOpen = unused_surface;
    g_spriteOpen = unused_sprite;
    g_spriteWorkspaceACount = 23;
    g_spriteWorkspaceBCount = 29;
    if (!Mem_InitSystem() || g_surfaceOpen != Gfx_SurfaceOpenNative
            || g_surfaceClear != Gfx_SurfaceClearNative || g_surfaceRestore != Gfx_SurfaceRestoreNative
            || g_spriteOpen != Gfx_SpriteOpenNative || g_spriteDraw != Gfx_DrawSpriteNative
            || g_spriteGetState != Gfx_SpriteGetStateNative
            || g_spriteWorkspaceAAllocated != 1 || g_spriteWorkspaceBAllocated != 1
            || g_spriteWorkspaceACount != 0 || g_spriteWorkspaceBCount != 0
            || !g_spriteWorkspaceABuffer0 || !g_spriteWorkspaceABuffer1 || !g_spriteWorkspaceABuffer2
            || !g_spriteWorkspaceBBuffer0 || !g_spriteWorkspaceBBuffer1 || !g_spriteWorkspaceBBuffer2)
        ExitProcess(42);

    workspace_a = g_spriteWorkspaceABuffer0;
    workspace_b = g_spriteWorkspaceBBuffer0;
    g_surfaceOpen = unused_surface;
    g_spriteOpen = unused_sprite;
    g_spriteWorkspaceACount = 41;
    g_spriteWorkspaceBCount = 43;
    if (Gfx_SelectBackend(INT_MIN) != 2 || Gfx_SelectBackend(1) != 2
            || g_surfaceOpen != unused_surface || g_spriteOpen != unused_sprite
            || g_spriteWorkspaceACount != 41 || g_spriteWorkspaceBCount != 43)
        ExitProcess(43);
    if (Gfx_SelectBackend(0) != 1 || g_surfaceOpen != Gfx_SurfaceOpenNative
            || g_spriteOpen != Gfx_SpriteOpenNative || g_spriteOpen() != 1
            || g_spriteWorkspaceABuffer0 != workspace_a || g_spriteWorkspaceBBuffer0 != workspace_b
            || g_spriteWorkspaceACount != 0 || g_spriteWorkspaceBCount != 0)
        ExitProcess(44);
    return 0;
}
