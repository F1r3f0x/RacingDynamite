#include "menu.h"
#include "menu_spatial_raycast.h"

static LisaSpatialObject objects[2];
static int32_t mesh[2][15] = {
    {3, 1, 0, -7, 0, 4, -9, 0, 0, -11, 4, 7 << 16, 0, 1, 2},
    {3, 1, 0, -3, 0, 4, -3, 0, 0, -3, 4, 8 << 16, 0, 1, 2}
};
static int32_t rows[2][6];
static const void *positive[2], *negative[2];
static MenuSpatialRaycastCell cell;

int main(void)
{
    int i;
    volatile MenuSpatialRaycastResult *hit;
    for (i = 0; i < 2; ++i) {
        objects[i].self = objects + i;
        objects[i].mesh = (const LisaObjectMesh *)mesh[i];
        /* Z = 0 lies in both inclusive spans. Triangle starts at mesh word 11. */
        rows[i][4] = (11 << 16) | (i ? 0xfffc : 4);
        rows[i][5] = (int32_t)&objects[i];
    }
    positive[0] = rows[0];
    negative[0] = rows[1];
    cell.positive = positive;
    cell.negative = negative;
    cell.negative_count = cell.positive_count = 1;
    g_menuSpatialGridCells = (int32_t *)&cell;
    g_menuSpatialGridCellH = g_menuSpatialGridCellW = 32;
    g_menuSpatialGridCols = 1;

    hit = Menu_RaycastSpatialGrid(0, 9, 0);
    if (hit != &g_menuSpatialRayResult || g_menuSpatialRayEnd != g_menuSpatialRayCandidates + 16)
        ExitProcess(42);
    if (hit->kind != 7 || hit->owner != &objects[0] || hit->vertices[2].y != -11)
        ExitProcess(41);
    if (g_menuSpatialRayScratch.score != 6)
        ExitProcess(43);
    hit = Menu_RaycastSpatialGrid(0, 3, 0);
    if (hit->kind != 8 || hit->owner != &objects[1] || g_menuSpatialRayScratch.score)
        ExitProcess(44);
    return 0;
}
