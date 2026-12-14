#include "lisa3d.h"
#include <stdlib.h>

/* The two writable arrays share one production symbol. */
typedef struct LisaRasterCommandTables {
    void (*commands[23])(void);
    LisaRasterizerCallbackFn initializers[10];
} LisaRasterCommandTables;
extern LisaRasterCommandTables g_lisaRasterCommandTables;

static int check_dispatch(void)
{
    static const int offsets[12] = {225, 196, 214, 202, 0, 0, 0, 0, 142, 90, 118, 105};
    int i;
    for (i = 0; i < 12; ++i) {
        uintptr_t expected = offsets[i] ? (uintptr_t)Lisa_DrawOpaqueSpanRows + offsets[i] : 0xabad0000u + i;
        if (g_lisaRasterizerDispatch[i] != expected)
            return 64;
    }
    return 0;
}

static void release(void)
{
    free(g_lisaRasterizerWorkspaceA);
    free(g_lisaRasterizerWorkspaceB);
    g_lisaRasterizerWorkspaceAllocated = 0;
    g_lisaRasterizerWorkspaceA = g_lisaRasterizerWorkspaceB = NULL;
}

int main(void)
{
    int i;
    void *first, *second;
    LisaRasterizerCallbackFn *slots = g_lisaRasterCommandTables.initializers;
    uintptr_t encoded = (uintptr_t)g_lisaReciprocalTable >> 2;

    if (g_lisaRasterizerWorkspaceAllocated || g_lisaRasterizerWorkspaceA || g_lisaRasterizerWorkspaceB ||
        g_lisaReciprocalTableAddressA || g_lisaReciprocalTableAddressB)
        return 59;
    for (i = 0; i < 12; ++i) {
        if (g_lisaRasterizerDispatch[i])
            return 60;
        g_lisaRasterizerDispatch[i] = 0xabad0000u + i;
    }
    if (Lisa_InitRasterizerBridge(320, 200, 8) != 1)
        return 66;
    if (g_lisaReciprocalTableAddressA != encoded)
        return 61;
    if (g_lisaReciprocalTableAddressB != encoded)
        return 62;
    first = g_lisaRasterizerWorkspaceA;
    second = g_lisaRasterizerWorkspaceB;
    if (!first || !second || first == second || g_lisaRasterizerWorkspaceAllocated != 1)
        return 63;
    if (check_dispatch())
        return 64;
    g_lisaRasterizerDispatch[11] = 0;
    if (Lisa_InitRasterizerBridge(800, 600, 0) != 1 || g_lisaRowOffsets[599] != 599*800 ||
        g_lisaRasterizerWorkspaceA != first || g_lisaRasterizerWorkspaceB != second || check_dispatch())
        return 67;
    release();

    /* Give each normally guarded callback the first allocation opportunity. */
    slots[1] = NULL;
    for (i = 5; i <= 6; ++i) {
        slots[0] = slots[i];
        g_lisaRasterizerDispatch[0] = 0;
        if (Lisa_InitRasterizerBridge(640, 480, -1) != 1 ||
            !g_lisaRasterizerWorkspaceA || !g_lisaRasterizerWorkspaceB ||
            g_lisaRasterizerWorkspaceAllocated != 1)
            return i == 6 ? 65 : 68;
        if (i == 5 ? check_dispatch() : g_lisaRasterizerDispatch[0] != 0)
            return 69;
        release();
    }
    return 0;
}
