#include "platform.h"
#include "mem.h"
#include "race.h"
#include "race_vehicle_setup.h"
#include "track_placements.h"
#include "track_spline_load.h"
#include "input_joystick_controls.h"
#include <string.h>

static int32_t players[3][19];
static uint32_t empty_placements;

/* The first missing mesh ends vehicle setup after the real AI call. */
static void check_setup(void)
{
    if (!g_pGameRacerStates || players[0][0] != 1 || players[2][0] != 6)
        ExitProcess(42);
    if (players[1][0] != 9)
        ExitProcess(47);
    if (strcmp((char *)&players[1][15], "VEG") ||
        *(int32_t *)(g_pGameRacerStates + 0x484c + 0x524) != -8 ||
        g_trackSplineModelTuning[9].values[5].value != 0.4)
        ExitProcess(43);
    ExitProcess(0);
}

int main(void)
{
    g_logEchoToStdout = 1;
    if (!Mem_InitPools() || !Log_Init())
        return 40;
    g_variable55307C = Mem_CreatePool("AI");
    g_pGamePlayers = (uint8_t *)players;
    g_NumRacers = 3;
    g_raceTrackStyle563CE8 = 0;
    players[0][0] = 1;
    players[1][1] = 1;
    players[2][0] = 6;
    players[2][1] = 2;
    g_trackCarsPlacements = &empty_placements;
    if (atexit(check_setup))
        return 41;
    Race_SetupVehicles();
    ExitProcess(44);
    return 44;
}
