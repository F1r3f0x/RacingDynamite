#include "lisa_orthographic_cull.h"
#include <windows.h>

static LisaCamera camera;
static LisaSpatialObject head, stale, child;
static LisaSpatialObject *cells[4];
static void *visible[4];

int main(void)
{
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = visible;
    g_lisaGridCells = cells;
    g_lisaGridColumns = 4;
    g_lisaVisibilityOffsets[0] = g_lisaVisibilityOffsets[1] = 0;
    g_lisaVisibilityRowTemplate[1] = g_lisaVisibilityRowTemplate[2] = 0;
    g_lisaVisibilityRowTemplate[3] = 2;
    g_lisaVisibilityRowTemplate[4] = -2;
    g_lisaVisibilityRowTemplate[5] = -5000;
    cells[1] = &stale;
    cells[2] = head.self = &head;
    head.spatial_link = (uintptr_t)&stale;
    stale.spatial_link = (uintptr_t)&child;
    child.self = &child;
    head.option_c = 7;
    child.option_c = 0xffff;
    g_lisaVisibilityRegion = -1;
    if (Lisa_CollectOrthographicVisibleObjects() || camera.visible_object_count != 1 ||
        camera.unclassified_64 != 1 || visible[0] != &child)
        ExitProcess(46);
    g_lisaVisibilityRegion = 0;
    if (Lisa_CollectOrthographicVisibleObjects() || camera.visible_object_count != 2 ||
        camera.unclassified_64 != 2 || visible[0] != &head || visible[1] != &child)
        ExitProcess(47);
    return 0;
}
