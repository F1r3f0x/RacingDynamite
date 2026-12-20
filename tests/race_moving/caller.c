/* Exercise the last slot through the production particle gateway. */
#include <stdlib.h>
#include "platform.h"
#include "race_particle_gateway.h"
#include "race_vehicle_wreck.h"
#include "input_race_hotkeys.h"

extern volatile float g_racePathTimer563D64;
extern int32_t g_TrackSplineCount;
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static uint8_t racer[0x484c], player[76];
static LisaObjectDescriptor body, wheels[4], shadow;
static RaceMovingRoadPair road[3];
static uint32_t placement[] = {0, 0, 0, -25500, 0, -25300};
static uint32_t mesh[] = {3, 1, 1, 0, 3, 4, 0, 6, 7, 0, 9,
                          0x27ffff, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0};

int main(void)
{
    SceneryParticle *p = &g_SceneryParticles[199];
    int i, next;
    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = g_gameMode527F6C = g_IsSplitScreen = 0;
    g_racePathTimer563D64 = -1000.0f;
    g_pGamePlayers = player;
    g_pGameRacerStates = racer;
    g_NumRacers = 1;
    g_TrackSplineCount = 3;
    g_pTrackRoadSequence = road;
    g_pActivePLC = placement;
    g_pActiveMSH = mesh;
    g_pRaceCarDescriptors5DB02C = &body;
    g_pRaceShadowDescriptors552F20 = &shadow;
    g_pRaceWheelDescriptors552FBC = wheels;
    body.runtime_state = shadow.runtime_state = 1;
    for (i = 0; i < 4; ++i)
        wheels[i].runtime_state = 1;

    *(double *)(racer + 0x384) = 104;
    *(double *)(racer + 0x394) = 306;
    *(int32_t *)(racer + 0x528) = 1;
    *(int32_t *)(racer + 0x354) = 1;
    p->type = 3;
    p->pos_z = -33;
    p->vel_y = 59;
    p->vel_z = 60;
    srand(1);
    rand();
    rand();
    next = rand();
    srand(1);
    Race_UpdateSceneryParticles();
    if (*(double *)(racer + 8) != 243.75)
        return 86;
    if (p->type != 3 || p->vel_y != 59 || *(double *)(racer + 0x534) != 100 ||
        *(double *)racer != 104 || *(double *)(racer + 16) != 306)
        return 87;
    *(int32_t *)(racer + 0x604) = 1;
    Race_UpdateSceneryParticles();
    if (p->type || p->vel_y != 60 || p->pos_z != -33 || rand() != next ||
        *(int32_t *)(racer + 0x350) != 1 || *(int32_t *)(racer + 0x354) != 0)
        return 88;
    return 0;
}
