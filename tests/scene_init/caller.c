#include "race_scene_init.h"
#include "race_vehicle_object_update.h"
#include "race_network_state.h"
#include "mem.h"

extern int32_t g_CurrentTrackIndex;
extern volatile int32_t g_raceSetting527F78;

int main(void)
{
    static uint32_t plc[] = {1, 0, 150, 0, 0, 0};
    static double racers[0x484c / 4];
    LisaObjectDescriptor *arrows;

    /* Skip scenery, mipmaps and text. Use the real engine, grid and pool. */
    Mem_InitPools();
    Mem_InitHandles();
    g_variable55307C = Mem_CreatePool("Scene");
    g_pActivePLC = plc;
    g_pGameRacerStates = (uint8_t *)racers;
    racers[0] = -13.875;
    *(double *)(g_pGameRacerStates + 0x484c) = 87.5;
    g_NumRacers = 0;
    g_IsSplitScreen = 1;
    g_raceNetworkState[0] = 2;
    g_raceSetting527F78 = 2;
    g_CurrentTrackIndex = 2;
    RACE_LIVE_ALLOCATION_BYTES = 0;
    Race_InitSceneAndCars();
    arrows = (LisaObjectDescriptor *)g_pCarNameHandles553788;
    if (!arrows[0].object || !arrows[1].object || arrows[0].position_x != -13 ||
        arrows[1].position_x != 87) return 2;
    if (RACE_LIVE_ALLOCATION_BYTES != 32) return 3;
    if (g_lisaCamera->projection_mode != 25) return 86;
    return 0;
}
