#include <stdint.h>
#include "race_vehicle_setup.h"
#include "race.h"
#include "track_placements.h"
#include "mem.h"

extern int32_t g_TrackSplineCount;
extern uint8_t *g_pGamePlayers;

static uint8_t s_players[1024];
static int32_t s_car_plc[56 * 5 + 4];
static int32_t s_cars_msh[64];
static int32_t s_act_plc[16];
static uint8_t s_roads[64];

int main(void)
{
    int i, m, w, n;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < 64; ++i) s_cars_msh[i] = 0;
    for (i = 0; i < 16; ++i) s_act_plc[i] = 0;
    for (i = 0; i < (int)sizeof(s_roads); ++i) s_roads[i] = 0;

    s_cars_msh[0] = 1; s_cars_msh[1] = 0;
    s_cars_msh[2] = 10; s_cars_msh[3] = 20; s_cars_msh[4] = 30;

    n = 0;
    for (m = 0; m < 11; ++m) {
        int tag = m * 10;
        s_car_plc[1 + n * 5 + 0] = 0;
        s_car_plc[1 + n * 5 + 1] = tag;
        s_car_plc[1 + n * 5 + 2] = 0;
        s_car_plc[1 + n * 5 + 3] = 0;
        s_car_plc[1 + n * 5 + 4] = 0;
        ++n;
        for (w = 0; w < 4; ++w) {
            s_car_plc[1 + n * 5 + 0] = 0;
            s_car_plc[1 + n * 5 + 1] = tag + 1 + w;
            s_car_plc[1 + n * 5 + 2] = (w + 1) * 10;
            s_car_plc[1 + n * 5 + 3] = 0;
            s_car_plc[1 + n * 5 + 4] = (w + 1) * 5;
            ++n;
        }
    }
    s_car_plc[0] = n;
    s_act_plc[3] = 100; s_act_plc[4] = 50; s_act_plc[5] = 200;
    *(int32_t *)(s_roads + 0) = 0;
    *(double *)(s_roads + 4) = 1.0;

    Mem_InitPools();
    Mem_InitHandles();
    g_raceMemoryPool = Mem_CreatePool("setup fixture");
    g_NumRacers = 1;
    g_TrackSplineCount = 10;
    g_raceMemoryBytesAllocated = 0;
    g_pGamePlayers = s_players;
    g_trackCarsPlacements = (uint32_t *)s_car_plc;
    g_pCarsMSH = (uint32_t *)s_cars_msh;
    g_pActivePLC = s_act_plc;
    g_pTrackRoadSequence = s_roads;
    g_raceProjectionWidth = 64;
    g_raceProjectionHeight = 48;

    Race_SetupVehicles();
    if (g_raceMemoryBytesAllocated != (0x484c + 0x30 + 0x1d0)) return 86;
    return 0;
}
