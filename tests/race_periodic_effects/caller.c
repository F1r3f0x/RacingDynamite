#include <stdint.h>
#include "race_object_state.h"
#include "race.h"

extern volatile SceneryParticle g_raceParticleScratch;

static uint8_t s_racers[0x484c];
static uint8_t s_cams[0x200];

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_cams); ++i) s_cams[i] = 0;
    for (i = 0; i < (int)sizeof(g_raceParticleScratch); ++i) ((uint8_t *)&g_raceParticleScratch)[i] = 0;

    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = s_racers;
    g_pVehicleCameraStates = s_cams;
    g_raceOrderingElapsedTime5285D8 = 3.0;
    *(double *)(s_cams + 0x98) = 0.0;
    *(int32_t *)(s_racers + 0x5a8) = 1;

    Race_SpawnPeriodicExhaustParticles();
    if (g_raceParticleScratch.field_58 != 50) {
        return 86;
    }
    return 0;
}
