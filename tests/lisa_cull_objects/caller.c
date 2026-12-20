#include "lisa3d.h"
#include "lisa_orthographic_cull.h"
#include <math.h>
#include <string.h>

extern volatile int32_t g_lisaCullClipDirty;
extern volatile int32_t g_lisaVisibilityRegion;

static uint8_t cam_buf[0xb0];
static void *grid_cells[64];
static void *vis_objs[16];
static uint8_t obj_buf[0x40];

int main(void)
{
    double pitch = 300.0 * 0.0017453292519943333;
    double yaw = 450.0 * 0.0017453292519943333;
    float expected_m2 = (float)(sin(pitch) * sin(yaw));
    float diff;

    memset(cam_buf, 0, sizeof(cam_buf));
    memset(grid_cells, 0, sizeof(grid_cells));
    memset(vis_objs, 0, sizeof(vis_objs));
    memset(obj_buf, 0, sizeof(obj_buf));

    g_lisaCamera = (LisaCamera *)cam_buf;
    g_lisaGridCells = grid_cells;
    g_lisaGridColumns = 8;
    g_lisaVisibleObjects = vis_objs;
    g_lisaVisibilityRegion = 0;
    g_lisaRasterClipLeftFixed = 0;
    g_lisaRasterClipRightBound = 320 << 8;
    g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipBottomBound = 200 << 8;
    g_lisaCullClipDirty = 1;

    *(double *)(cam_buf + 0x00) = 512.0;
    *(double *)(cam_buf + 0x08) = 0.0;
    *(double *)(cam_buf + 0x10) = 512.0;
    *(double *)(cam_buf + 0x18) = 300.0;
    *(double *)(cam_buf + 0x20) = 450.0;
    *(double *)(cam_buf + 0x28) = 150.0;
    *(int32_t *)(cam_buf + 0x80) = 200;
    *(int32_t *)(cam_buf + 0x84) = 180;
    *(int32_t *)(cam_buf + 0x9c) = 160;
    *(int32_t *)(cam_buf + 0xa0) = 100;
    *(int32_t *)(cam_buf + 0xa4) = 2;

    *(void **)(obj_buf + 0x00) = obj_buf;
    *(int32_t *)(obj_buf + 0x0c) = 512;
    *(int32_t *)(obj_buf + 0x10) = 0;
    *(int32_t *)(obj_buf + 0x14) = 512;
    *(int16_t *)(obj_buf + 0x22) = 100;
    grid_cells[2 * 8 + 2] = obj_buf;

    if (Lisa_CullObjects() != 0)
        return 86;
    diff = g_lisaSceneCameraMatrix[2] - expected_m2;
    if (diff < 0.0f) diff = -diff;
    if (diff > 1e-6f)
        return 86;
    return 0;
}
