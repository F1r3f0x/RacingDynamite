/* Follow the real particle gateway into both drop emitters and smoke. */
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "race_particle_gateway.h"
#include "race_vehicle_wreck.h"
#include "input_race_hotkeys.h"
#include "pos_animation.h"

typedef struct RaceEnvironmentalSource { int32_t descriptor, kind, timer; } RaceEnvironmentalSource;
extern volatile RaceEnvironmentalSource * volatile g_raceEnvironmentalSources;
extern volatile int32_t g_raceEnvironmentalCount563D78, g_raceSetting563BE0, g_raceSetting553084;
extern volatile float g_racePathTimer563D64;
extern int32_t g_raceSmokeFrames[18][4];

static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static uint8_t racer[18508];
static LisaObjectDescriptor objects[2];
static RaceEnvironmentalSource rows[] = {
    {1, 8, 31}, {1, 9, 31}, {1, 1, 31}, {1, 6, 31}, {1, 3, 31}, {1, 8, 0}, {1, 2, 31}
};

int main(void)
{
    int i, next;
    const SceneryParticle *p = g_SceneryParticles;
    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = g_gameMode527F6C = g_IsSplitScreen = 0;
    g_racePathTimer563D64 = -1000.0f;
    g_pGameRacerStates = racer;
    g_leaderVehicle4949A4 = 0;
    g_posAnimatedDescriptors = objects;
    objects[1].position_x = -10;
    objects[1].position_y = 7;
    objects[1].position_z = 20;
    g_raceEnvironmentalSources = rows;
    g_raceSetting563BE0 = g_raceSetting553084 = 1;
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    srand(1);
    for (i = 0; i < 33; ++i)
        rand();
    next = rand();
    srand(1);
    g_raceEnvironmentalCount563D78 = 0;
    Race_UpdateSceneryParticles();
    if (rows[0].timer != 31 || p->type || g_raceParticleScratch.type != 0x5a5a5a5a)
        return 85;
    g_raceEnvironmentalCount563D78 = 7;
    Race_UpdateSceneryParticles();
    if (p->field_2c != 53)
        return 86;
    if (p->pos_x != -5032 || p->pos_y != 11126 || p->pos_z != 45770 ||
        p[1].field_2c != 40 || p[1].field_24 != 5 || p[2].field_24 != 5 ||
        p[3].field_24 != 4 || p[4].gravity != -102 || p[4].drag != 1013)
        return 87;
    for (i = 0; i < 5; ++i) {
        if (rows[i].timer || p[i].type != 1 ||
            p[i].rot_z != (int32_t)&g_raceSmokeFrames[i == 1 || i == 2 ? 0 : 9] ||
            p[i].field_58 != (i < 2 ? 150 : i < 4 ? 50 : 100) ||
            p[i].field_5c != 0x5a5a5a5a || p[i].field_60 != 0x5a5a5a5a)
            return 88;
    }
    if (rows[5].timer != 1 || rows[6].timer != 31 || p[5].type ||
        memcmp(p + 4, (const void *)&g_raceParticleScratch, 100) || rand() != next)
        return 89;
    return 0;
}
