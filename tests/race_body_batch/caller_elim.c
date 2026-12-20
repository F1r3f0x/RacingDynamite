/* Native caller for Race_UpdateElimination (race elimination check). */
#include <stdint.h>
#include <string.h>
#include "platform.h"
#include "race_particle_gateway.h"

extern void Race_UpdateElimination(void);
extern int32_t g_NumRacers;
extern int32_t g_resetEliminationCount527F24;
extern int32_t g_variable553280;
extern int32_t g_CinematicCameraAngleState;
extern int32_t g_leaderDebounceTimer4949A8;
extern int32_t g_resetShake527F40[6];
extern int32_t g_soundDisabled;

static uint8_t s_racers[18508 * 2];
static uint8_t s_players[76 * 2];
static RaceNotification s_notices[RACE_MAX_NOTIFICATIONS];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_notices, 0, sizeof(s_notices));
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pRaceNotifications = s_notices;
    g_soundDisabled = 1;
    g_NumRacers = 2;
    g_IsSplitScreen = 0;
    g_raceNetworkState[0] = 0;
    g_gameNetworkEventCode = 0;
    g_resetEliminationCount527F24 = 2;
    g_variable553280 = 0;
    g_RaceTimer = 5.0;

    /* Racer 0 is ahead (score 10), racer 1 is behind (score 5) -> eliminate 1 */
    *(int32_t *)(s_racers + 0x374) = 10;
    *(int32_t *)(s_racers + 18508 + 0x374) = 5;
    *(int32_t *)(s_racers + 18508 + 0x39c) = 1234;
    strcpy((char *)(s_players + 76 + 0x3c), "COOP");

    Race_UpdateElimination();
    if (*(int32_t *)(s_racers + 18508 + 0x528) != 1 ||
        *(int32_t *)(s_racers + 18508 + 0x354) != 1 ||
        *(int32_t *)(s_racers + 18508 + 0x3a0) != 1234)
        return 86;
    if (*(int32_t *)(s_racers + 0x528) != 1 || g_resetEliminationCount527F24 != 1)
        return 87;

    return 0;
}
