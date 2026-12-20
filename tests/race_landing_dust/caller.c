/* Run the four real effects through the vehicle dispatcher at zero speed. */
#include "main.h"
#include "platform.h"
#include "race_object_state.h"
#include "race_vehicle_wreck.h"
#include <float.h>

extern int32_t g_raceSmokeFrames[18][4];
static uint8_t racer[18508], player[76];
static RaceWheelModelGeometry wheels[8];

int main(void)
{
    unsigned int saved = _controlfp(0, 0);
    int i, mode, next;
    const SceneryParticle *p = g_SceneryParticles;
    double first[2] = {10.25, -3.5}, second[2] = {-12.5, 8.25};
    double y = -2.125, heading = -1.5707963267949;

    g_pGameRacerStates = racer;
    g_pGamePlayers = player;
    player[0] = 1;
    g_pRaceWheelModelGeometry563DA4 = wheels;
    wheels[4].unclassified_08 = 3;
    g_ActiveVehicleIndex = g_leaderVehicle4949A4 = g_IsSplitScreen = 0;
    memcpy(racer + 0x68, first, 16);
    memcpy(racer + 0x48, second, 16);
    memcpy(racer + 8, &y, 8);
    memcpy(racer + 0xf8, &heading, 8);
    racer[0x158] = 40;
    racer[0x15c] = 21;
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    srand(1);
    for (i = 0; i < 16; ++i)
        rand();
    next = rand();
    srand(1);
    Race_DispatchVehicleEffects();
    if (p->type || g_raceParticleScratch.type != 0x5a5a5a5a)
        return 85;
    racer[0x278] = 1;
    Race_DispatchVehicleEffects();
    if (p[0].pos_x != 13568 || p[1].pos_x != 7424 ||
        p[2].pos_x != -9728 || p[3].pos_x != -15872)
        return 86;
    for (i = 0; i < 4; ++i) {
        if (p[i].type != 1 || p[i].pos_y != -2176 ||
            p[i].pos_z != (i < 2 ? -3584 : 8448) || p[i].vel_y != -1024 ||
            p[i].field_58 != 40 || p[i].rot_z != (int32_t)g_raceSmokeFrames ||
            p[i].field_5c != 0x5a5a5a5a || p[i].field_60 != 0x5a5a5a5a)
            return 87;
    }
    if (p[4].type || memcmp(p + 3, (const void *)&g_raceParticleScratch, 100) || rand() != next)
        return 88;

    /* At 64 bits the heading changes the cosine enough to cross 1024.
     * Rounding the angle to binary64 early loses that difference. */
    heading = 3.0 / 36028797018963968.0;
    first[0] = 1.0 + 1.0 / 281474976710656.0;
    memcpy(racer + 0x68, first, 8);
    memcpy(racer + 0xf8, &heading, 8);
    wheels[4].unclassified_08 = 1;
    for (mode = 0; mode < 2; ++mode) {
        unsigned int control = mode ? _PC_53 : _PC_64;
        memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
        _controlfp(control, _MCW_PC | _MCW_RC);
        Race_DispatchVehicleEffects();
        if (p->pos_x != (mode ? 1024 : 1023) ||
            (_controlfp(0, 0) & (_MCW_PC | _MCW_RC)) != control)
            return 89 + mode;
    }
    _controlfp(saved, _MCW_PC | _MCW_RC);
    return 0;
}
