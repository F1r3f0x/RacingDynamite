/* Exercise the production transition parent, including the energy gate. */
#include "main.h"
#include "platform.h"
#include "race_vehicle_transition_parent.h"
#include "race_vehicle_wreck.h"

extern int32_t g_raceTransitionFramesB[4][4];
static uint8_t car[18508], camera[464], player[76];

int main(void)
{
    double energy = 102.5;
    int i, next;
    const SceneryParticle *particles = g_SceneryParticles;

    g_pGamePlayers = player;
    g_pGameRacerStates = car;
    g_pVehicleCameraStates = camera;
    g_ActiveVehicleIndex = g_leaderVehicle4949A4 = g_IsSplitScreen = 0;
    memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    memcpy(car + 0x534, &energy, 8);
    car[0x53c] = 2;
    car[0x54c] = 9;
    player[0] = 8;
    srand(1);
    for (i = 0; i < 8 + 50 + 12; ++i) rand();
    next = rand();
    srand(1);
    Race_UpdateVehicleTransitionParent();
    if (car[0x54c] != 10 || rand() != next || particles[16].type) return 71;
    for (i = 0; i < 16; ++i) {
        if (particles[i].type != 1 || particles[i].field_60 != 0x5a5a5a5a ||
            particles[i].field_24 != (i < 2 ? 2 : i < 12 ? 4 : 5)) return 72;
        if (particles[i].field_58 != (i < 2 ? 26 : 50)) return 73;
        if (i >= 12 && particles[i].field_44 != (i & 1 ? -22 : 22)) return 74;
    }
    player[0] = 3;
    car[0x53c] = 1;
    Race_UpdateVehicleTransitionParent();
    if (car[0x54c] != 11 || particles[18].rot_z != (int32_t)g_raceTransitionFramesB[1] ||
        particles[18].field_44 != 12 || particles[19].type) return 75;
    return 0;
}
