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

static LisaSpatialObject ground;
static int32_t mesh[] = {
    3, 1,  0, 0, 0,  512, 0, 0,  0, 0, 512,
    7 << 16, 0, 1, 2
};
static int32_t row[] = {300, 7, 0, 0, 0xb0004, 0};
static const void *positive[] = {row, NULL};

int main(void)
{
    g_menuSpatialGridCellW = g_menuSpatialGridCellH = 512;
    g_menuSpatialGridCols = 1;
    g_menuSpatialGridCells = (int32_t *)&cell;
    ground.self = &ground;
    ground.mesh = (const LisaObjectMesh *)mesh;
    row[5] = (int32_t)&ground;
    cell.positive_count = 1;
    cell.positive = positive;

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
    if (g_menuSpatialRayResult.kind != 7 || g_menuSpatialRayResult.owner != &ground ||
        g_menuSpatialRayResult.normal_y != 262144)
        ExitProcess(41);
    if (descriptor.position_x != 300 ||
        object.position_x != 300 || object.position_y != descriptor.position_y ||
        object.position_z != 7 || object.parameter_y != 23)
        ExitProcess(42);
    if (columns[0] != &before || before.spatial_link != (uint32_t)&after ||
        columns[1] != &object || object.spatial_link != (uint32_t)&other)
        ExitProcess(43);
    return 0;
}
