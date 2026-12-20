#include "race_collision_coordinator.h"
#include "race.h"
#include "platform.h"
#include <string.h>

extern volatile uint32_t g_resetWords54F948[2];
extern volatile uint32_t g_resetWord5531B8;
extern volatile uint32_t g_resetWord563D44;
extern volatile int32_t g_gameMode527F6C;

static uint8_t s_racers[0x484c];
static uint8_t s_players[0x4c];
static uint8_t s_cams[0x1d0];
static uint8_t s_cfgs[0xc8];

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    double accum;

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_cams, 0, sizeof(s_cams));
    memset(s_cfgs, 0, sizeof(s_cfgs));
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pVehicleCameraStates = s_cams;
    g_pVehicleConfigs = s_cfgs;
    g_gameMode527F6C = 0;

    /* Early exit when accumulator + elapsed <= 0.5 */
    *(volatile double *)g_resetWords54F948 = 0.0;
    g_NumRacers = 0;
    g_resetWord5531B8 = 0;
    g_resetWord563D44 = 0;
    Race_StepPhysicsFrame(0.25);
    accum = *(volatile double *)g_resetWords54F948;
    if (accum != 0.25) return fail(1);
    if (g_resetWord5531B8 != 0) return fail(2);

    /* One full step with 0 racers: toggles parity and subtracts 0.5 */
    *(volatile double *)g_resetWords54F948 = 0.25;
    Race_StepPhysicsFrame(0.5);
    accum = *(volatile double *)g_resetWords54F948;
    if (accum != 0.25) return fail(3);
    if (g_resetWord5531B8 != 1) return fail(4);

    /* Two full steps: toggles twice (1 -> 0 -> 1) and leaves 0.4 */
    *(volatile double *)g_resetWords54F948 = 0.4;
    Race_StepPhysicsFrame(1.0);
    accum = *(volatile double *)g_resetWords54F948;
    if (accum < 0.399 || accum > 0.401) return fail(5);
    if (g_resetWord5531B8 != 1) return fail(6);

    return 0;
}
