#include <windows.h>
#include "platform.h"
#include "race.h"
#include "race_state_reset.h"
#include "joystick.h"
#include "mem.h"

static void (*volatile stage)(void) = Race_LoadStage3;
static int32_t players[38];

int main(void)
{
    int i;
    if (stage != Race_LoadStage3 || !Mem_InitPools())
        return 40;
    g_variable55307C = Mem_CreatePool("Records");
    g_variable494980 = -17;
    g_gameMode527F6C = 2;
    g_pGamePlayers = (uint8_t *)players;
    g_NumRacers = 2;
    players[2] = 3;
    players[21] = 1;
    Race_ResetState();
    if (g_joystickDevices[0].enabled != 1 || g_joystickDevices[1].enabled != 1)
        return 41;
    if (g_RaceTimer != -1.0 || g_variable494980 != 0x49d40 - 17 ||
        !g_pRaceOrderingTrackRecords563D7C || g_resetEliminationCount527F24 != 2)
        return 42;
    for (i = 0; i < 20; ++i)
        if (g_resetHudTimers6192A0[i] != 100)
            return 43;
    g_gameMode527F6C = 3;
    players[2] = 2;
    Race_ResetState();
    if (g_resetRacePosition54F9D0 != 1 || g_joystickDevices[1].enabled)
        return 44;
    g_gameMode527F6C = 0;
    g_gameSavedSettings.unknown_4bf673 = 0;
    for (i = 0; i < 8; ++i)
        g_resetSavedPositions563D00[i] = 8;
    Race_ResetState();
    for (i = 0; i < 8; ++i)
        if (g_resetSavedPositions563D00[i] != (i < 2 ? 0 : 8))
            return 45;
    Mem_ShutdownPools();
    return 0;
}
