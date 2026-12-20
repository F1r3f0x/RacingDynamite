#include <stdint.h>
#include "platform.h"
#include "race.h"

extern void Race_SpawnWaterSplashParticles(void);

static uint8_t s_racers[0x484c];
static uint8_t s_players[76];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;

    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    *(int32_t *)(s_racers + 0x5d8) = 0x5a;
    *(double *)(s_racers + 0x118) = 200.0;
    *(int32_t *)(s_racers + 0x270) = 0;
    *(int32_t *)(s_racers + 0x33c) = 0;

    Race_SpawnWaterSplashParticles();
    if (*(int32_t *)(s_racers + 0x33c) != 5) {
        return 86;
    }
    return 0;
}
