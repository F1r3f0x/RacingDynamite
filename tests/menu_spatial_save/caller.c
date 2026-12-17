#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "menu_spatial_raycast.h"

static int32_t mesh[] = {
    3, 1,
    2, 0, 1,  7, 0, 4,  -2, 0, 9,
    0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0
};
static LisaSpatialObject object;
static void *roots[] = { &object };

int main(void)
{
    static const char path[] = "grid.bin";
    uint32_t expected[] = {
        1, 1, 32, 32, 2, 2, 2, 1, 1,
        0, 0, 0x10001,  0, 0, 0,  0, 0, 0,  0, 0, 0,
        12, 1, (uint32_t)-32768, 109226, 0x000b0003, 0x1234,
        8, 9, (uint32_t)-32768, (uint32_t)-117964, 0x000bfffb, 0x1234,
        24, 0
    };
    uint32_t actual[sizeof(expected) / sizeof(expected[0])];
    int32_t base = (int32_t)((uintptr_t)&object - 0x1234u);
    FILE *stream;
    int i;

    object.mesh = (const LisaObjectMesh *)mesh;
    object.position_x = 10;
    if (!Menu_BuildSpatialGrid(roots, 1, 1, 32, 32, 32))
        return 42;
    for (i = 12; i < 21; i += 3) {
        expected[i] = 0u - (uintptr_t)g_menuSpatialGridPtrsB;
        expected[i + 1] = 0u - (uintptr_t)g_menuSpatialGridPtrsA;
    }
    if (Menu_SaveSpatialGrid(path, base) != 1)
        return 43;
    stream = fopen(path, "rb");
    if (!stream)
        return 44;
    if (fread(actual, 1, sizeof(actual), stream) != sizeof(actual) || fgetc(stream) != EOF)
        return 45;
    if (fclose(stream) || memcmp(actual, expected, sizeof(actual)))
        return 41;

    /* A regular file cannot be opened as a directory. The writer's error
     * still leaves the serializer's return value at one. */
    if (Menu_SaveSpatialGrid("grid.bin\\child", base) != 1)
        return 46;
    if (g_menuSpatialGridCells[0] != (int32_t)g_menuSpatialGridPtrsB ||
        g_menuSpatialGridCells[1] != (int32_t)g_menuSpatialGridPtrsA ||
        g_menuSpatialGridNodes[5] != (int32_t)&object ||
        g_menuSpatialGridNodes[11] != (int32_t)&object ||
        g_menuSpatialGridPtrsA[0] != (int32_t)(g_menuSpatialGridNodes + 6) ||
        g_menuSpatialGridPtrsB[0] != (int32_t)g_menuSpatialGridNodes)
        return 47;
    free(g_menuSpatialGridPtrsB);
    free(g_menuSpatialGridPtrsA);
    free(g_menuSpatialGridNodes);
    free(g_menuSpatialGridCells);
    return 0;
}
