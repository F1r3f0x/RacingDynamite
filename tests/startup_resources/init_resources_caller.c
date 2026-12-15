#include <stdlib.h>
#include <string.h>
#include "mem.h"
#include "platform.h"
#include "renderer.h"
#include "surface.h"

static int rebuild_calls;

static int rebuild(void)
{
    int offset;
    uint8_t *expected;

    ++rebuild_calls;
    if (g_gameMainState != 2 || g_gameMainPoolId != 1 ||
        g_nativeBackbufferCount != 1 || g_nativeSurfaceBitDepth != 8)
        ExitProcess(40);
    if (rebuild_calls == 1) {
        if (g_nativeSurfaceWidth != 640)
            ExitProcess(47);
        if (g_nativeSurfaceHeight != 480)
            ExitProcess(41);
        expected = (uint8_t *)(((uintptr_t)g_gameColorLookupBuffer + 0x10000u) & (uintptr_t)~0xFFFFu);
        if (g_pGameColorLookup != expected || g_spriteRenderLookup != expected)
            ExitProcess(42);
        for (offset = 0; offset < 65536; ++offset) {
            if (expected[offset] != (uint8_t)(offset >> 8))
                ExitProcess(43);
        }
        return -1;
    }
    if (rebuild_calls != 2 || g_nativeSurfaceWidth != 320 || g_nativeSurfaceHeight != 200)
        ExitProcess(44);
    return 0;
}

static void check_exit(void)
{
    if (rebuild_calls != 2 || g_gameGraphicsInitErrorFlag != 1 ||
        strcmp(g_gameErrorMessage, "Cannot set graphics mode.\n") != 0)
        ExitProcess(45);
    Mem_DestroyPool(g_gameMainPoolId);
}

int main(void)
{
    if (!Mem_InitPools() || atexit(check_exit) != 0)
        return 46;
    g_surfaceRebuild = rebuild;
    Game_InitGame();
    return 48;
}
