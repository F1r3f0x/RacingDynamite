#include "mem.h"
#include "race.h"
#include "race_ghost_motion.h"

extern char g_raceTrackDisplayName5532A0[12];

int main(void)
{
    if (!Mem_InitPools())
        return 41;
    g_gameMode527F6C = 2;
    g_raceOrderingModeFlag553068 = 0;
    g_ghostBestTime525E44 = -1;
    Race_LoadGhostData();
    if (g_memPools[1] || g_ghostBestTime525E44 != -1)
        return 42;

    /* The isolated link directory has no GHOSTS subdirectory. */
    g_raceTrackDisplayName5532A0[0] = 'X';
    g_raceTrackDisplayName5532A0[1] = 0;
    g_raceOrderingModeFlag553068 = 1;
    Race_LoadGhostData();
    if (g_memPools[1] || g_raceOrderingModeFlag553068)
        return 43;
    Mem_ShutdownPools();
    return g_ghostBestTime525E44 == 3000000 ? 0 : 47;
}
