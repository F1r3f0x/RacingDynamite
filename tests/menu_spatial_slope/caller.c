#include "menu.h"

static int32_t mesh[] = {
    3, 1,
    2, 0, 1,  7, 0, 4,  -2, 0, 9,
    0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0
};
static int32_t rows[12];

int main(void)
{
    g_menuSpatialGridNodesCur = rows;
    Menu_EmitSpatialTreeNodeTriangles((int32_t)mesh, 10, 100, 20, mesh);
    if (g_menuSpatialGridNodesCur != rows + 12 ||
        rows[0] != 12 || rows[1] != 21 || rows[6] != 8 || rows[7] != 29 ||
        rows[4] != 0xb0003 || rows[10] != 0xbfffb ||
        rows[5] != (int32_t)mesh || rows[11] != (int32_t)mesh)
        ExitProcess(42);
    /* Sorted 16.16 slopes of -4/8, 5/3 and -9/5. */
    if (rows[2] != -32768 || rows[3] != 109226 ||
        rows[8] != -32768 || rows[9] != -117964)
        ExitProcess(41);
    return 0;
}
