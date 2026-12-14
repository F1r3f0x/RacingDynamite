#include <windows.h>
#include <stdio.h>
#include "mem.h"
#include "menu.h"
#include "race.h"

static void (*volatile stage)(void) = Race_LoadStage3;

int main(void)
{
    static const uint32_t data[] = {
        640, 480, 480, 320, 2, 1, 2, 1, 2,
        0, 0, 0x76543210, 4, 0, 15,
        1, 2, 3, 4, 5, 42, 6, 7, 8, 9, 10, 84,
        0, 24, 0
    };
    int32_t *raw;
    FILE *stream;
    if (stage != Race_LoadStage3 || !Mem_InitPools())
        return 40;
    stream = fopen("TEST.SRF", "wb");
    if (!stream || fwrite(data, 1, sizeof(data), stream) != sizeof(data) || fclose(stream))
        return 41;
    if (Menu_LoadSpatialGrid("TEST.SRF", 0x10000) != 1)
        return 42;
    raw = g_menuSpatialGridBuffer;
    if (g_menuSpatialGridCells != raw+9 || g_menuSpatialGridNodes != raw+15 ||
        g_menuSpatialGridPtrsA != raw+27 || g_menuSpatialGridPtrsB != raw+28 ||
        g_menuSpatialGridCellH != 480 || g_menuSpatialGridCellW != 320)
        return 43;
    if (raw[20] != 0x1002a || raw[26] != 0x10054)
        return 44;
    if (raw[9] != (int32_t)(raw+28) || raw[10] != (int32_t)(raw+27) ||
        raw[11] != 0x76543210 || raw[12] != (int32_t)(raw+29) ||
        raw[13] != (int32_t)(raw+27) || raw[14] != 15 ||
        raw[27] != (int32_t)(raw+15) || raw[28] != (int32_t)(raw+21) || raw[29] != raw[27])
        return 45;
    Menu_FreeSpatialGrid();
    Mem_ShutdownPools();
    return g_menuSpatialGridBuffer != NULL;
}
