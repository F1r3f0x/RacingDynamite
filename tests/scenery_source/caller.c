/* Exercise smoke, spark and burst through the particle gateway. */
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "race_particle_gateway.h"
#include "race_vehicle_wreck.h"
#include "input_race_hotkeys.h"
#include "pos_animation.h"

typedef struct RaceSceneryParticleSource {
    int32_t descriptor, kind, timer, phase;
} RaceSceneryParticleSource;
extern volatile RaceSceneryParticleSource * volatile g_raceSceneryParticleSources;
extern volatile int32_t g_raceWeatherParticleCount552F78;
extern volatile float g_racePathTimer563D64;
extern int32_t g_raceSmokeFrames[18][4];

static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static uint8_t racer[18508];
static LisaObjectDescriptor objects[2];
static RaceSceneryParticleSource rows[] = {{1, 302, 2, 0}, {1, 305, 50, 2}};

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
    g_raceSceneryParticleSources = rows;
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    srand(219);
    for (i = 0; i < 24; ++i)
        rand();
    next = rand();
    srand(219);
    g_raceWeatherParticleCount552F78 = 2;
    Race_UpdateSceneryParticles();
    if (p[2].field_2c != 399)
        return 86;
    if (p->type != 1 || p->field_2c != 271 || p->pos_x != -63*1024 ||
        p->rot_z != (int32_t)g_raceSmokeFrames || p[1].type != 5 ||
        p[1].gravity != -460 || p[1].field_58 != 30 || p[2].type != 1 ||
        p[2].rot_z != (int32_t)&g_raceSmokeFrames[9] || p[2].vel_y != 10240 ||
        p[2].field_60 != 0x5a5a5a5a || rows[0].timer || rows[1].phase != 3 ||
        p[3].type || rand() != next)
        return 87;
    return 0;
}
