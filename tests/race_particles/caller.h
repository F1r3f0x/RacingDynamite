/* Two active frames and an inactive one through the real race dispatcher. */
#include <windows.h>
#include "race_particle_shapes.h"
#include "race_particle_billboards.h"
#include "race_particle_gateway.h"
#include "race_scene_init.h"

static LisaObjectDescriptor descriptors[2];
static LisaSpatialObject object, other;
static LisaSpatialObject *cells[2];
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static int32_t frames[8] = { 1, 2, 3, 4, -5, 6, 7, 8 };
extern int32_t g_CurrentTrackIndex;

int main(void)
{
    SceneryParticle *p = &g_SceneryParticles[1];
#if KIND == 8
    RaceBillboardPointMesh *mesh = (RaceBillboardPointMesh *)&g_sceneryGeometryRecords[1];
#else
    RaceSpriteParticleMesh *mesh = (RaceSpriteParticleMesh *)&g_sceneryGeometryRecords[1];
#endif
    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = 0;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    g_lisaGridColumns = 2;
    g_lisaGridCells = cells;
    cells[1] = &other;
    descriptors[1].object = &object;
    g_pSceneryObjectDescriptors = descriptors;
    p->type = KIND;
    p->pos_x = 300 * 1024 + 7;
    p->pos_y = -7 * 1024 - 23;
    p->pos_z = 1024;
    p->vel_x = 1024;
    p->vel_z = -3;
    p->gravity = -5;
    p->drag = 512;
#if KIND == 8
    p->field_24 = 4096;
    p->field_28 = 1024;
    p->field_2c = 1;
    p->rot_x = 2100;
    p->field_3c = -1024;
    p->field_4c = 2;
#else
    g_raceProjectionWidth552D80 = 320;
    g_raceProjectionHeight552F5C = 200;
    p->field_24 = 19;
    p->field_2c = 1024;
    p->rot_x = 64;
    p->rot_y = 32;
    p->rot_z = (int32_t)frames;
#if KIND == 1
    p->field_3c = 10;
    p->field_48 = 12;
    p->field_58 = 2;
#else
    p->field_40 = 2;
#endif
#endif
    Race_UpdateSceneryParticles();
    if (descriptors[1].runtime_state != 1 || cells[1] != &object ||
        object.spatial_link != (uint32_t)&other || object.position_x != 300 ||
        object.position_y != -7 || object.position_z != 1 || object.option_a != 200 ||
        object.mesh != (const LisaObjectMesh *)mesh || p->vel_x != 512 || p->vel_z != -1)
        ExitProcess(41);
#if KIND == 8
    if (mesh->faces[2].size != 4 || mesh->faces[3].field_00 != 2 ||
        descriptors[1].parameter_x != 2 || object.radius != 0)
        ExitProcess(42);
#else
    if (mesh->width != 20 || mesh->height != 12 || mesh->u0 != 256 ||
        mesh->vertex.x != (KIND == 1 ? 10 : 0) || object.radius != 20 ||
        descriptors[1].parameter_x != (KIND == 1 ? 12 : 0) || object.auxiliary != (void *)19)
        ExitProcess(42);
#endif
    Race_UpdateSceneryParticles();
    if (p->type || descriptors[1].runtime_state || cells[1] != &other)
        ExitProcess(43);
    if (object.position_x != 301 || p->vel_y != -10 || p->pos_z != 1020)
        ExitProcess(44);
#if KIND == 8
    if (mesh->faces[0].size != 5 || p->field_24 != 6144 || p->rot_x != 52)
        ExitProcess(45);
#else
    if (mesh->u0 != -1280 || mesh->v1 != 2048 || mesh->width != 30 || p->field_28 != 2048)
        ExitProcess(45);
#endif
    Race_UpdateSceneryParticles();
    return p->vel_y == -10 && cells[1] == &other ? 0 : 46;
}
