#include "menu.h"

static int32_t mesh[] = {
    3, 1,
    2, 0, 1,  7, 0, 4,  -2, 0, 9,
    0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0
};
static int32_t rows[12];
static LisaSpatialObject parent, child;

int main(void)
{
    g_menuSpatialGridNodesCur = rows;
    parent.spatial_link = (uint32_t)&child;
    parent.option_a = 100;
    child.mesh = (const LisaObjectMesh *)mesh;
    child.position_x = 10;
    child.position_y = 100;
    child.position_z = 20;
    child.option_a = 99;
    Menu_RegisterSpatialTreeNodes(&parent);
    if (g_menuSpatialGridNodesCur != rows + 12 ||
        rows[0] != 12 || rows[1] != 21 || rows[6] != 8 || rows[7] != 29 ||
        rows[4] != 0xb0003 || rows[10] != 0xbfffb ||
        rows[5] != (int32_t)&child || rows[11] != (int32_t)&child)
        ExitProcess(41);
    /* Sorted 16.16 slopes of -4/8, 5/3 and -9/5. */
    if (rows[2] != -32768 || rows[3] != 109226 ||
        rows[8] != -32768 || rows[9] != -117964)
        ExitProcess(42);
    return 0;
}
