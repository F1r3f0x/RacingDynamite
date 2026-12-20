/* Run all four production effects through the vehicle dispatcher. */
#include "main.h"
#include "race_vehicle_wreck.h"

extern int32_t g_raceSmokeFrames[18][4];
static uint8_t racer[18508];

int main(void)
{
    int mode, surface, draws, next;
    double speed = 300.0, x = -2.5, y = 1.25, z = 3.125;
    const SceneryParticle *p = &g_SceneryParticles[0];

    g_pGameRacerStates = racer;
    g_ActiveVehicleIndex = g_leaderVehicle4949A4 = 0;
    g_IsSplitScreen = 0;
    for (mode = 0; mode < 4; ++mode) {
        memset(racer, 0, sizeof(racer));
        memset((void *)&g_raceParticleScratch, 0x5a, 100);
        memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
        surface = mode == 0 ? 24 : mode == 1 ? -1 : mode == 2 ? 3 : 4;
        memcpy(racer + 0x158, &surface, 4);
        racer[0x15c] = 14;
        racer[0x354] = mode == 3;
        memcpy(racer + 0x118, &speed, 8);
        memcpy(racer + 0x48, &x, 8);
        memcpy(racer + 8, &y, 8);
        memcpy(racer + 0x50, &z, 8);

        srand(1);
        for (draws = 0; draws < (mode < 2 ? 4 : 0); ++draws)
            rand();
        next = rand();
        srand(1);
        Race_DispatchVehicleEffects();
        if (mode < 2) {
            if (p->type != 1 || p->pos_x != -2560 || p->pos_y != 1280 || p->pos_z != 3200)
                return 73;
            if (p->vel_y != -958 || p->rot_x != 212981 || p->rot_y != 12784 ||
                p->rot_z != (int32_t)g_raceSmokeFrames || p->field_58 != 100 ||
                p->field_5c != 0x5a5a5a5a || p->field_60 != 0x5a5a5a5a ||
                memcmp(p, (const void *)&g_raceParticleScratch, 100))
                return 74;
        } else if (p->type || g_raceParticleScratch.type != 0x5a5a5a5a)
            return 75;
        if (rand() != next || g_SceneryParticles[1].type)
            return 76;
    }
    return 0;
}
