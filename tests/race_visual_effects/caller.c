#include <stdint.h>
#include "race.h"
#include "race_state_reset.h"

static uint8_t s_racers[0x484c];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < 20; ++i) g_resetHudTimers6192A0[i] = 0;
    g_pGameRacerStates = s_racers;
    g_WeatherType = 0;
    g_NumRacers = 0;
    g_IsSplitScreen = 0;
    g_PlayerCarChoice = 1;
    g_resetTurbo5DB038 = 0;

    Race_UpdateVehicleVisualEffects();
    if (g_resetHudTimers6192A0[0] != 1 || g_resetHudTimers6192A0[19] != 1) {
        return 86;
    }
    return 0;
}
