#include "lisa3d.h"
#include <windows.h>

static LisaCamera camera;
static LisaSpatialObject head, child;
static LisaSpatialObject *cells[4];
static void *visible[4];

int main(void)
{
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = visible;
    g_lisaGridCells = cells;
    g_lisaGridColumns = 2;
    camera.projection_mode = 1;
    camera.depth_bias = 32;
    camera.projection_scale_x = camera.projection_scale_y = 64;
    g_lisaRasterClipLeftFixed = g_lisaRasterClipTopBound = -10 * 256;
    g_lisaRasterClipRightBound = g_lisaRasterClipBottomBound = 10 * 256;
    cells[0] = head.self = &head;
    head.spatial_link = (uintptr_t)&child;
    child.self = &child;
    head.position_y = 12;
    child.position_x = 100;
    if (Lisa_CollectVisibleObjects() || camera.unclassified_64 != 2)
        ExitProcess(46);
    if (camera.visible_object_count != 1 || visible[0] != &child)
        ExitProcess(47);

    camera.projection_mode = 0;
    g_lisaVisibilityOffsets[0] = g_lisaVisibilityOffsets[1] = 0;
    g_lisaVisibilityRowTemplate[1] = g_lisaVisibilityRowTemplate[2] = 0;
    g_lisaVisibilityRowTemplate[3] = 1;
    g_lisaVisibilityRowTemplate[5] = -5000;
    cells[1] = &head;
    child.option_c = 7;
    g_lisaVisibilityRegion = -1;
    head.position_y = 10;
    if (Lisa_CollectVisibleObjects() || camera.unclassified_64 != 1 ||
        camera.visible_object_count != 1 || visible[0] != &head)
        ExitProcess(48);
    return 0;
}
