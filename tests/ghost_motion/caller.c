#include "race.h"
#include "race_countdown.h"
#include "race_ghost_motion.h"

int main(void)
{
    static int16_t sample[7] = {-25600, -17, -25600, 1024, -512, 0, 99};
    static LisaObjectDescriptor descriptors[5];
    static LisaSpatialObject objects[5];
    static LisaSpatialObject *cell;
    static LisaObjectMesh wheel;
    int i;

    g_lisaGridCells = &cell;
    g_lisaGridColumns = 1;
    g_ghostDescriptors525E40 = descriptors;
    g_pRaceOrderingTrackRecords563D7C = (uint8_t *)sample;
    g_raceOrderingTrackIndex552F54 = 0;
    g_raceTrialLimitFlag563C60 = 2;
    g_raceOrderingElapsedTime5285D8 = 0.0;
    g_ghostCarId563D30 = 3;
    g_ghostCarMesh6016A0[0] = 0;
    g_ghostCarMesh6016A0[1] = 2;
    wheel.vertex_count = wheel.polygon_count = 1;
    for (i = 0; i < 4; ++i)
        g_ghostWheelModels552E60[3][i] = &wheel;
    for (i = 0; i < 5; ++i)
        descriptors[i].object = &objects[i];

    Race_UpdateGhostMotion();
    if (cell != &objects[4] || g_ghostCarMesh6016A0[11] != 49) return 1;
    for (i = 0; i < 5; ++i) {
        if (objects[i].position_x != 0) return 86;
        if (objects[i].position_y != -17 || objects[i].position_z != 0 ||
            descriptors[i].parameter_x != 572 || descriptors[i].parameter_y != -286 ||
            descriptors[i].runtime_state != 1) return 2;
        if (i && g_ghostWheelMeshes525EA0[i-1][9] != 49) return 3;
    }
    return 0;
}
