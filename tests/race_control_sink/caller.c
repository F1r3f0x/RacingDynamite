#include <stdint.h>
#include "platform.h"
#include "race.h"
#include "input_joystick_controls.h"

extern volatile int32_t g_racePowertrainBoostEnabled;
extern void Race_ApplyVehicleControlSink(uint32_t first, uint32_t second, int32_t steering, int32_t action);

static uint8_t s_racers[0x484c];
static uint8_t s_cams[0x1d0];
static uint8_t s_players[76];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_cams); ++i) s_cams[i] = 0;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < 176; ++i) g_variable5531D0[i] = 0;

    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = s_racers;
    g_pVehicleCameraStates = s_cams;
    g_pGamePlayers = s_players;
    g_raceTrackStyle563CE8 = 0;
    g_racePowertrainBoostEnabled = 0;
    g_RaceTimer_P2 = -1.0;
    *(int32_t *)(s_players + 4) = 1;
    *(int32_t *)(s_racers + 0x27c) = 1;
    *(int32_t *)(s_racers + 0x5a8) = 0;

    Race_ApplyVehicleControlSink(60, 0, 0, 0);
    if (*(int32_t *)(s_racers + 0x5a8) != 1 || *(uint32_t *)(g_variable5531D0) != 60) {
        return 86;
    }
    return 0;
}
