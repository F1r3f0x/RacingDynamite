#include "lisa3d.h"
#include <math.h>
#include <string.h>

static float sine_buf[9000];
static uint8_t cam_buf[0xb0];
static uint8_t obj_buf[0x30];
static int32_t vert_buf[32];

int main(void)
{
    int32_t mesh[2 + 3 * 2];
    int i;
    double scale = 3.14159265358979323846 / 1800.0;
    int32_t dx;

    for (i = 0; i < 9000; ++i)
        sine_buf[i] = (float)sin((double)i * scale);
    g_lisaSineBacking = sine_buf;
    g_lisaCosineBacking = sine_buf + 900;
    g_lisaCamera = (LisaCamera *)cam_buf;
    g_lisaVertexStorage = (uint8_t *)vert_buf;
    memset(cam_buf, 0, sizeof(cam_buf));
    memset(obj_buf, 0, sizeof(obj_buf));
    memset(vert_buf, 0, sizeof(vert_buf));

    for (i = 0; i < 9; ++i) {
        g_lisaSceneTranslationMatrix[i] = (i % 4 == 0) ? 4096 : 0;
        g_lisaSceneCameraMatrix[i] = (i % 4 == 0) ? 4096.0f : 0.0f;
    }
    g_lisaSceneOriginX = 0;
    g_lisaSceneOriginY = 0;
    g_lisaSceneOriginZ = 0;
    g_lisaSceneProjectionDepth = 400;
    g_lisaSceneScreenX = 160 << 8;
    g_lisaSceneScreenY = 100 << 8;

    mesh[0] = 2; mesh[1] = 0;
    mesh[2] = 10; mesh[3] = 5; mesh[4] = 2;
    mesh[5] = -8; mesh[6] = 12; mesh[7] = 6;

    if (Lisa_TransformObjectVerticesPanorama(10, 0, 20,
            (volatile LisaSpatialObject *)obj_buf,
            (const volatile LisaObjectMesh *)mesh) != 0)
        return 86;
    if (*(int32_t *)(cam_buf + 0x5c) != 2)
        return 86;
    dx = vert_buf[0] - (160 << 8);
    if (dx <= 0 || dx != ((10 * 4096 + 10 * 4096) / 401) * 4)
        return 86;
    return 0;
}
