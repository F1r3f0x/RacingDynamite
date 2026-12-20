/* Exercise the actual elimination emitter, including repeated full-pool scans. */
#include "race_elimination_effect.h"
#include "race_vehicle_wreck.h"
#include <stdlib.h>
#include <string.h>

static uint8_t racers[2 * 18508];

int main(void)
{
    int mode, i, initial, count;
    double far_x = 4000.0;

    g_pGameRacerStates = racers;
    g_leaderVehicle = 0;
    g_RaceTimer = 0.0;
    g_raceConfirmDialogActive = 0;
    for (mode = 0; mode < 5; ++mode) {
        memset(racers, 0, sizeof(racers));
        if (mode >= 3)
            memcpy(racers + 18508, &far_x, sizeof(far_x));
        g_IsSplitScreen = mode == 4;
        initial = mode == 1 ? 2 : mode == 2 ? 9 : 0;
        memset((void *)&g_raceParticleScratch, 0x5a, 100);
        memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
        for (i = 0; i < 200; ++i)
            g_SceneryParticles[i].type = initial;

        srand(mode == 4 ? 47 : 1);
        Race_SpawnEliminationParticles(1);

        count = mode == 4 ? 3 : mode >= 2 ? 0 : 2;
        for (i = 0; i < 200; ++i) {
            const SceneryParticle *p = &g_SceneryParticles[i];
            if (p->type != (i < count ? 1 : initial))
                return mode == 1 ? 73 : 74;
            if (i < count && (p->field_58 != (i == 2 ? 25 : 14) ||
                              p->field_60 != 0x5a5a5a5a))
                return 75;
        }
        if (count && memcmp(&g_SceneryParticles[count - 1],
                            (const void *)&g_raceParticleScratch, 100))
            return 76;
    }
    return 0;
}
