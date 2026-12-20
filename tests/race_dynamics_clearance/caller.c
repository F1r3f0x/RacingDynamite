#include <stddef.h>
#include <stdint.h>
#include "race_dynamics.h"
#include "lisa3d.h"

extern int32_t g_CurrentTrackIndex;

int main(void)
{
    LisaCamera cam;
    LisaSpatialObject objs[1];
    void *visible[1];
    int32_t mesh[2 + 3 * 4 + 11 * 2];
    double out[32];
    int32_t count, i;

    for (i = 0; i < (int32_t)sizeof(cam); ++i) ((uint8_t *)&cam)[i] = 0;
    for (i = 0; i < (int32_t)sizeof(objs); ++i) ((uint8_t *)&objs)[i] = 0;
    for (i = 0; i < (int32_t)(sizeof(mesh) / sizeof(mesh[0])); ++i) mesh[i] = 0;

    mesh[0] = 4;
    mesh[1] = 2;
    mesh[2] = 0; mesh[3] = 0; mesh[4] = 0;
    mesh[5] = 100; mesh[6] = 0; mesh[7] = 0;
    mesh[8] = 0; mesh[9] = 0; mesh[10] = 100;
    mesh[11] = 20; mesh[12] = 0; mesh[13] = 0;
    mesh[14] = 5 << 16; mesh[15] = 0; mesh[16] = 1; mesh[17] = 2;
    mesh[25] = 5 << 16; mesh[26] = 1; mesh[27] = 3; mesh[28] = 2;

    objs[0].self = &objs[0];
    objs[0].mesh = (const LisaObjectMesh *)mesh;
    objs[0].position_x = 0;
    objs[0].position_y = 0;
    objs[0].position_z = 0;
    objs[0].option_a = 0;

    visible[0] = &objs[0];
    cam.visible_object_count = 1;

    g_CurrentTrackIndex = 0;
    g_lisaCamera = &cam;
    g_lisaVisibleObjects = visible;

    count = Race_CollectClearanceEdges(out, 0, 0, 0, 0);
    if (count != 4) return 86;
    return 0;
}
