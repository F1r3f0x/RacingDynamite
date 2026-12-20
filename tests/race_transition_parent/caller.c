#include <stdint.h>
#include "platform.h"
#include "race.h"
#include "race_vehicle_transition_parent.h"

static uint8_t s_racers[0x484c];
static uint8_t s_cams[0x1d0];
static uint8_t s_players[76];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_cams); ++i) s_cams[i] = 0;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;

    g_ActiveVehicleIndex = 0;
    g_IsSplitScreen = 0;
    g_pGameRacerStates = s_racers;
    g_pVehicleCameraStates = s_cams;
    g_pGamePlayers = s_players;
    *(double *)(s_racers + 0x534) = 50.0;

    Race_UpdateVehicleTransitionParent();
    if (*(double *)(s_racers + 0x534) != 50.55) {
        return 86;
    }
    return 0;
}
