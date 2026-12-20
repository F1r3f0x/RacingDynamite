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
    g_ghostDescriptors = descriptors;
    g_pRaceOrderingTrackRecords = (uint8_t *)sample;
    g_raceOrderingTrackIndex = 0;
    g_raceTrialLimitFlag = 2;
    g_raceOrderingElapsedTime = 0.0;
    g_ghostCarId = 3;
    g_ghostCarMesh[0] = 0;
    g_ghostCarMesh[1] = 2;
    wheel.vertex_count = wheel.polygon_count = 1;
    for (i = 0; i < 4; ++i)
        g_ghostWheelModels[3][i] = &wheel;
    for (i = 0; i < 5; ++i)
        descriptors[i].object = &objects[i];

    Race_UpdateGhostMotion();
    if (cell != &objects[4] || g_ghostCarMesh[11] != 49) return 1;
    for (i = 0; i < 5; ++i) {
        if (objects[i].position_x != 0) return 86;
        if (objects[i].position_y != -17 || objects[i].position_z != 0 ||
            descriptors[i].parameter_x != 572 || descriptors[i].parameter_y != -286 ||
            descriptors[i].runtime_state != 1) return 2;
        if (i && g_ghostWheelMeshes[i-1][9] != 49) return 3;
    }
    return 0;
}
