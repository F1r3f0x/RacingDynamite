/* Native caller for Race_ClampBodyAcceleration (body acceleration projection). */
#include <stdint.h>
#include <string.h>
#include "platform.h"

extern void Race_ClampBodyAcceleration(int32_t index);
extern int32_t g_raceBodyProjection[];

static uint8_t s_racers[18508];
static uint8_t s_players[76];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_raceProjectionWidth552D80 = 6;
    g_raceProjectionHeight552F5C = 4;

    /* Player type 7 writes projection table entries */
    *(int32_t *)(s_players + 0x00) = 7;
    *(double *)(s_racers + 0x18) = 1.0;  /* vx -> clamped to +0.5 */
    *(double *)(s_racers + 0x30) = 0.0;
    *(double *)(s_racers + 0x28) = -1.0; /* vz -> clamped to -0.5 */
    *(double *)(s_racers + 0x40) = 0.0;
    *(double *)(s_racers + 0xc8) = 1.0;
    *(double *)(s_racers + 0xd0) = 1.0;
    *(double *)(s_racers + 0xd8) = 10.0;
    *(double *)(s_racers + 0xe0) = 10.0;
    *(double *)(s_racers + 0xf8) = 0.0;

    Race_ClampBodyAcceleration(0);
    if (g_raceBodyProjection[28] != 300 || g_raceBodyProjection[29] != 200)
        return 86;
    if (*(double *)(s_racers + 0xb8) <= 0.0 || *(double *)(s_racers + 0xc0) >= 0.0)
        return 87;

    return 0;
}
