#include <windows.h>
#include <string.h>
#include "platform.h"
#include "race.h"
#include "mem.h"
#include "weather_init.h"

extern int32_t g_CurrentTrackIndex;
static void (*volatile stage)(void) = Race_LoadStage3;
static LisaSpatialObject objects[918];
static LisaSpatialObject *slots[919], *grid[1];
static uint8_t racers[2][0x484c];

int main(void)
{
    int i, j;
    uint32_t result[2] = {0x11223344, 0xffcc8899};
    double position[3] = {99.5, -75.625, 201.875};
    if (stage != Race_LoadStage3 || !Mem_InitPools())
        return 40;
    g_raceMemoryPool = Mem_CreatePool("Weather");
    g_raceMemoryBytesAllocated = -100;
    g_CurrentTrackIndex = 4;
    g_WeatherViewportCount = 2;
    g_NumRacers = 2;
    g_pGameRacerStates = racers[0];
    memset(racers, 0xcd, sizeof(racers));
    memcpy(racers[0], position, sizeof(position));
    memcpy((uint8_t *)&g_gameSavedSettings + 0x20f + 120*4, result, sizeof(result));
    for (i = 0; i < 918; ++i)
        slots[i] = &objects[i];
    slots[918] = (LisaSpatialObject *)0xffffffffu;
    g_lisaNextFreeObjectSlot = slots;
    g_lisaGridColumns = 1;
    g_lisaGridCells = grid;
    memset(g_SceneryParticles, 0x66, sizeof(g_SceneryParticles));
    Race_InitSceneryObjects();
    if (g_lisaNextFreeObjectSlot != slots + 918 || g_raceMemoryBytesAllocated != 29276 ||
        g_WeatherType != 2 || grid[0] != objects + 917)
        return 41;
    for (i = 0; i < 200; ++i) {
        if (g_SceneryParticles[i].type || g_SceneryParticles[i].pos_x != 0x66666666 ||
            g_pSceneryObjectDescriptors[i].object != objects + 700 + i ||
            objects[700+i].mesh != &g_sceneryGeometryRecords[i].mesh ||
            objects[700+i].auxiliary != (void *)1)
            return 42;
    }
    for (i = 0; i < 18; ++i) {
        const LisaSpatialObject *object = &objects[900+i];
        const void *mesh = i < 9 ? g_pRainMesh_P2 : g_weatherMesh;
        if (g_weatherDescriptors[i].object != object || object->position_x != 99 ||
            object->position_y != -75 || object->position_z != 201 || object->radius != 1000 ||
            object->mesh != mesh || object->option_a != 200 || object->auxiliary != (void *)2 ||
            object->spatial_link != (i ? (uintptr_t)(object - 1) : 0))
            return 43;
    }
    g_nativeLastFrameTime = 0x87654321;
    Race_ResetRacerTiming();
    if ((uint32_t)g_racePauseElapsedMilliseconds != 0x87654321 ||
        g_raceTrackBestTimeWords[0] != result[0] || g_raceTrackBestTimeWords[1] != result[1])
        return 44;
    for (i = 0; i < 2; ++i) {
        for (j = 0x39c; j < 0x3dc; ++j) {
            int cleared = (j >= 0x3a4 && j < 0x3ac) || (j >= 0x3b4 && j < 0x3d4);
            if (racers[i][j] != (cleared ? 0 : 0xcd))
                return 45;
        }
    }
    g_NumRacers = 0;
    g_nativeLastFrameTime = 42;
    Race_ResetRacerTiming();
    if (g_racePauseElapsedMilliseconds != 42)
        return 46;
    Mem_ShutdownPools();
    return 0;
}
