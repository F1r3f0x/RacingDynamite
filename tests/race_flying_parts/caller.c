/* Type 5 in slot 1 can publish into the already visited slot 0. */
#include "main.h"
#include "race_particle_random_sprite.h"
#include "race_particle_gateway.h"
#include "race_scene_init.h"
#include "race_vehicle_wreck.h"

extern int32_t g_CurrentTrackIndex;
extern int32_t g_raceRandomParticleFrames[7][4];
static LisaObjectDescriptor descriptors[2];
static LisaSpatialObject object, other;
static LisaSpatialObject *cells[2];
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static uint8_t racer[18508];

int main(void)
{
    SceneryParticle *part = &g_SceneryParticles[1];
    SceneryParticle *child = &g_SceneryParticles[0];
    RaceRandomParticleMesh *mesh = (RaceRandomParticleMesh *)&g_sceneryGeometryRecords[1];
    int i, next;

    g_pRaceNotifications = notices;
    g_CurrentTrackIndex = g_leaderVehicle4949A4 = g_IsSplitScreen = 0;
    g_pGameRacerStates = racer;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    g_lisaGridColumns = 2;
    g_lisaGridCells = cells;
    cells[1] = &other;
    descriptors[1].object = &object;
    g_pSceneryObjectDescriptors = descriptors;
    part->type = 5;
    part->pos_x = 300 * 1024 + 7;
    part->pos_y = -1030;
    part->pos_z = 1024;
    part->vel_x = 1024;
    part->vel_z = -3;
    part->gravity = -5;
    part->drag = 512;
    part->field_24 = 0x384000;
    part->rot_y = -1;
    part->field_3c = 197;
    part->field_44 = 1;
    part->field_4c = 2;
    g_raceParticleScratch.field_60 = 39;
    srand(1);
    for (i = 0; i < 8; ++i)
        rand();
    next = rand();
    srand(1);
    Race_UpdateSceneryParticles();
    if (cells[1] != &object || object.mesh != (const LisaObjectMesh *)mesh ||
        object.position_x != 300 || object.position_y != -1 || object.position_z != 1 ||
        descriptors[1].parameter_x != 3600 || descriptors[1].parameter_y != 3599)
        return 80;
    if (mesh->vertices[0].x != 8 || mesh->vertices[1].z != -5 ||
        mesh->vertices[2].x != -7 || mesh->faces[1].field_10 != 197 ||
        part->vel_x != 512 || part->vel_z != -1 || part->field_48 != 1)
        return 81;
    if (child->type != 1 || child->vel_y != 1741 || child->field_58 != 28 ||
        child->rot_z != (int32_t)g_raceRandomParticleFrames || child->field_60 != 39 ||
        memcmp(child, (const void *)&g_raceParticleScratch, 100))
        return 82;

    child->type = 0;
    part->field_44 = 2;
    Race_UpdateSceneryParticles();
    if (part->type || descriptors[1].runtime_state || cells[1] != &other)
        return 83;
    if (object.position_x != 301 || part->vel_y != -10 || part->pos_z != 1020)
        return 84;
    Race_UpdateSceneryParticles();
    return part->field_48 == 2 && !child->type && rand() == next ? 0 : 85;
}
