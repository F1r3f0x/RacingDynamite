/* Real dispatcher, wheel geometry, random stream and pool. */
#include "main.h"
#include "platform.h"
#include "race_object_state.h"
#include "race_vehicle_wreck.h"
#include "race_ghost_motion.h"

static uint8_t racer[18508], player[76];

int main(void)
{
    const SceneryParticle *p = g_SceneryParticles;
    int i, next;
    double speed = 15.0;

    g_pGameRacerStates = racer;
    g_pGamePlayers = player;
    g_ActiveVehicleIndex = g_leaderVehicle4949A4 = g_IsSplitScreen = 0;
    player[0] = 1;
    g_ghostWheelOffsetX5533B0[1][3] = 7;
    g_ghostWheelOffsetZ553300[1][3] = -3;
    racer[0x150] = 6;
    memcpy(racer + 0x118, &speed, 8);
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    srand(1);
    for (i = 0; i < 10; ++i)
        rand();
    next = rand();
    srand(1);
    Race_DispatchVehicleEffects();
    for (i = 0; i < 2; ++i) {
        if (p[i].type != 8 || p[i].pos_x != 7168 || p[i].pos_z != -3072 ||
            p[i].vel_y != 2048 || p[i].field_60 != 0x5a5a5a5a)
            return 86;
    }
    if (p[2].type || racer[0x360] || rand() != next ||
        memcmp(p + 1, (const void *)&g_raceParticleScratch, 100))
        return 87;
    return 0;
}
