#include "menu.h"

static int32_t mesh[] = {
    3, 1,
    2, 0, 1,  7, 0, 4,  -2, 0, 9,
    0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0
};
#include "menu_spatial_raycast.h"

static LisaSpatialObject object;
static void *roots[] = { &object };

int main(void)
{
    MenuSpatialRaycastCell *cell;
    object.mesh = (const LisaObjectMesh *)mesh;
    object.position_x = 10;
    if (!Menu_BuildSpatialGrid(roots, 1, 1, 32, 32, 32))
        ExitProcess(42);
    cell = (MenuSpatialRaycastCell *)g_menuSpatialGridCells;
    if (g_menuSpatialGridCols != 2 || g_menuSpatialGridRows != 2 ||
        g_menuSpatialGridNodesCur != g_menuSpatialGridNodes + 12)
        ExitProcess(43);
    if (cell[0].positive_count != 1 || cell[0].negative_count != 1 ||
        cell[0].positive[0] != g_menuSpatialGridNodes ||
        cell[0].negative[0] != g_menuSpatialGridNodes + 6)
        ExitProcess(41);
    if (cell[1].positive_count || cell[1].negative_count ||
        cell[2].positive_count || cell[2].negative_count ||
        cell[3].positive_count || cell[3].negative_count)
        ExitProcess(44);
    return 0;
}
