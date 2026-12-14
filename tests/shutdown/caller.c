#include "menu.h"
#include "log.h"
#include <stdlib.h>

static int calls, restores;

static int palette(const unsigned char *rgb)
{
    if (rgb != g_gamePaletteBuffer553470)
        ExitProcess(50);
    ++restores;
    return 1;
}

static GfxSpriteHandle *release(const GfxSpriteDescriptor *descriptor, GfxSpriteHandle *handle)
{
    if (descriptor || (uintptr_t)handle != (unsigned)(calls == 2 ? 0 : calls + 1))
        ExitProcess(51);
    ++calls;
    return NULL;
}

int main(void)
{
    int i, id;
    void **list = (void **)malloc(3 * sizeof(void *));
    if (!list)
        return 52;
    list[0] = malloc(17);
    list[1] = NULL;
    list[2] = malloc(81);
    if (!list[0] || !list[2])
        return 52;
    id = Mem_CreatePool(NULL);
    if (id < 0)
        return 53;
    g_menuMemoryPool = id;
    g_soundInitialized = -1;
    g_surfaceSetPalette = palette;
    g_lisaOwnedAllocations = list;
    g_lisaOwnedAllocationCount = 3;
    g_lisaMemoryTouchWordCount = 11;
    g_lisaMemoryTouchIteration = 88;
    g_lisaSceneResetState = -4;
    if (Menu_Shutdown() != 1 || restores != 1 || g_memPools[id])
        ExitProcess(54);
    if (g_lisaOwnedAllocations || g_lisaOwnedAllocationCount || g_lisaMemoryTouchWordCount ||
        g_lisaMemoryTouchIteration != 1 || g_lisaSceneResetState)
        ExitProcess(55);

    id = Mem_CreatePool(NULL);
    if (id < 0)
        return 56;
    g_gameMainPoolId = id;
    g_spriteHandleOp = release;
    for (i = 0; i < 4; ++i)
        g_gameSysGfxHandles[i] = i == 2 ? 0 : i + 1;
    g_gameMouseCursorHandle = 5;
    g_frameRateSampleCount = 0;
    g_frameRateEstimateSum = 100;
    g_logWriteToFile = 0;
    g_logEchoToStdout = 1;
    if (!Log_Init())
        return 59;
    if (Game_ShutdownGame() || g_logActive || calls != 5 || g_memPools[id])
        ExitProcess(57);
    if (g_frameRateSampleCount != 1 || g_frameRateEstimateSum != 100)
        ExitProcess(58);
    return 0;
}
