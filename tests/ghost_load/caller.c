#include "mem.h"
#include "race.h"
#include "race_ghost_motion.h"

extern char g_raceTrackDisplayName[12];

int main(void)
{
    if (!Mem_InitPools())
        return 41;
    g_gameMode = 2;
    g_raceOrderingModeFlag = 0;
    g_ghostBestTime = -1;
    Race_LoadGhostData();
    if (g_memPools[1] || g_ghostBestTime != -1)
        return 42;

    /* The isolated link directory has no GHOSTS subdirectory. */
    g_raceTrackDisplayName[0] = 'X';
    g_raceTrackDisplayName[1] = 0;
    g_raceOrderingModeFlag = 1;
    Race_LoadGhostData();
    if (g_memPools[1] || g_raceOrderingModeFlag)
        return 43;
    Mem_ShutdownPools();
    return g_ghostBestTime == 3000000 ? 0 : 47;
}
