/* Run the last two ticks through the real type-6 dispatcher and spatial grid. */
#include <windows.h>
#include "race_particle_gateway.h"
#include "race_scene_init.h"
#include "race_state_reset.h"

static LisaObjectDescriptor descriptors[2];
static LisaSpatialObject object;
static LisaSpatialObject *cells[2];
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
extern int32_t g_CurrentTrackIndex;

int main(void)
{
    SceneryParticle *p = &g_SceneryParticles[1];
    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = 0;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    g_lisaGridColumns = 2;
    g_lisaGridCells = cells;
    descriptors[1].object = &object;
    g_pSceneryObjectDescriptors = descriptors;
    g_WeatherViewportCount = 2;
    g_raceEventPendingFlag = 1;
    p->type = 6;
    p->pos_x = 300 * 1024 + 7;
    p->pos_y = -7 * 1024 - 23;
    p->pos_z = 1024;
    p->vel_y = 1;
    p->vel_z = 3;
    Race_UpdateSceneryParticles();
    if (descriptors[1].runtime_state != 1 || cells[1] != &object ||
        object.position_x != 300 || object.position_y != -7 || object.position_z != 1 ||
        p->type != 6 || p->vel_y != 2 || g_raceEventPendingFlag != 1)
        ExitProcess(46);
    Race_UpdateSceneryParticles();
    if (p->type || descriptors[1].runtime_state || cells[1] || g_raceEventPendingFlag)
        ExitProcess(47);
    return p->vel_y == 3 ? 0 : 48;
}
