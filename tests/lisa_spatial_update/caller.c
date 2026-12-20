#include "menu.h"
#include "menu_spatial_raycast.h"
#include "pos_animation.h"
#include "race_checkpoint_collision.h"
#include "race_particle_gateway.h"

extern volatile int32_t g_raceCheckpointCount54F954;

static LisaSpatialObject object, before, after, other;
static LisaSpatialObject *columns[2];
static LisaObjectDescriptor descriptor;
static RaceCheckpointRecord checkpoint;
static MenuSpatialRaycastCell cell;

int main(void)
{
    g_menuSpatialGridCellW = g_menuSpatialGridCellH = 512;
    g_menuSpatialGridCols = 1;
    g_menuSpatialGridCells = (int32_t *)&cell;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    g_lisaGridColumns = 2;
    g_lisaGridCells = columns;
    columns[0] = &before;
    columns[1] = &other;
    before.spatial_link = (uint32_t)&object;
    object.spatial_link = (uint32_t)&after;
    descriptor.object = &object;
    descriptor.runtime_state = 1;
    g_posAnimatedDescriptors = &descriptor;
    checkpoint.active_state = 1;
    checkpoint.position[0] = 300.25;
    checkpoint.position[1] = 400;
    checkpoint.position[2] = 7;
    checkpoint.angles[1] = 23;
    g_raceCheckpointRecords = &checkpoint;
    g_raceCheckpointCount54F954 = 1;

    Race_UpdateCheckpointCollisions();
    if (g_menuSpatialRayResult.kind != -1 || descriptor.position_x != 300 ||
        object.position_x != 300 || object.position_y != descriptor.position_y ||
        object.position_z != 7 || object.parameter_y != 23)
        ExitProcess(42);
    if (columns[0] != &before || before.spatial_link != (uint32_t)&after ||
        columns[1] != &object || object.spatial_link != (uint32_t)&other)
        ExitProcess(41);
    return 0;
}
