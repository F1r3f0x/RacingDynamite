#include <windows.h>
#include "race_particle_integrators.h"
#include "race_particle_gateway.h"
#include "race_scene_init.h"

static LisaObjectDescriptor descriptors[2];
static LisaSpatialObject point, other;
static LisaSpatialObject *cells[2];
extern int32_t g_CurrentTrackIndex;
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];

int main(void)
{
    SceneryParticle *particle = &g_SceneryParticles[1];
    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = 0;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    g_lisaGridColumns = 2;
    g_lisaGridCells = cells;
    cells[1] = &other;
    descriptors[1].object = &point;
    g_pSceneryObjectDescriptors = descriptors;
    particle->type = 2;
    particle->pos_x = 300 * 1024 + 7;
    particle->pos_y = -7 * 1024 - 23;
    particle->pos_z = 1024;
    particle->vel_x = 1024;
    particle->vel_z = -3;
    particle->gravity = -5;
    particle->drag = 1024;
    particle->rot_y = 2;
    particle->field_24 = 4096;
    particle->field_28 = 512;

    Race_UpdateSceneryParticles();
    if (descriptors[1].runtime_state != 1 || cells[1] != &point ||
        point.spatial_link != (uint32_t)&other || point.position_x != 300 ||
        point.position_y != -7 || point.position_z != 1)
        ExitProcess(41);
    if (point.option_a != 200 || !point.mesh || point.mesh->vertex_count != 1)
        ExitProcess(43);

    Race_UpdateSceneryParticles();
    if (descriptors[1].runtime_state || cells[1] != &other || particle->type ||
        descriptors[1].object != &point || point.spatial_link != (uint32_t)&other ||
        point.position_x != 301 || particle->vel_y != -10 || particle->pos_z != 1018 ||
        particle->field_24 != 5120 || particle->rot_x != 2)
        ExitProcess(42);
    return 0;
}
