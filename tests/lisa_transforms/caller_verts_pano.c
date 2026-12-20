#include "lisa3d.h"
#include <math.h>
#include <string.h>

static float sine_buf[9000];
static uint8_t cam_buf[0xb0];
static uint8_t obj_buf[0x30];
static int32_t vert_buf[32];
static void *vis_objs[4];
static void *vis_subs[8];

int main(void)
{
    int32_t mesh[2 + 3];
    int i;
    double scale = 3.14159265358979323846 / 1800.0;

    for (i = 0; i < 9000; ++i)
        sine_buf[i] = (float)sin((double)i * scale);
    g_lisaSineBacking = sine_buf;
    g_lisaCosineBacking = sine_buf + 900;
    g_lisaCamera = (LisaCamera *)cam_buf;
    g_lisaVertexStorage = (uint8_t *)vert_buf;
    g_lisaVisibleObjects = vis_objs;
    g_lisaVisibleSubmeshes = vis_subs;
    memset(cam_buf, 0, sizeof(cam_buf));
    memset(obj_buf, 0, sizeof(obj_buf));
    memset(vert_buf, 0, sizeof(vert_buf));

    *(double *)(cam_buf + 0x30) = 1.0;
    *(int32_t *)(cam_buf + 0x60) = 1;
    *(int32_t *)(cam_buf + 0x80) = 320;
    *(int32_t *)(cam_buf + 0x84) = 240;
    *(int32_t *)(cam_buf + 0x88) = 100;
    *(int32_t *)(cam_buf + 0x9c) = 160;
    *(int32_t *)(cam_buf + 0xa0) = 100;

    mesh[0] = 1; mesh[1] = 0;
    mesh[2] = 5; mesh[3] = 2; mesh[4] = 3;
    *(void **)(obj_buf + 0x04) = mesh;
    *(int32_t *)(obj_buf + 0x0c) = 10;
    *(int32_t *)(obj_buf + 0x10) = 4;
    *(int32_t *)(obj_buf + 0x14) = 20;
    vis_objs[0] = obj_buf;

    if (Lisa_TransformVerticesPanorama() != 0)
        return 86;
    if (g_lisaSceneTranslationMatrix[0] != -320 * 256)
        return 86;
    if (*(int32_t *)(cam_buf + 0x5c) != 1)
        return 86;
    return 0;
}
