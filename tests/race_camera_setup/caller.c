#include "platform.h"
#include "race.h"
#include "mem.h"

static void (*volatile stage)(void) = Race_LoadStage2;
static uint8_t racers[2][0x484c];

int main(void)
{
    MemAllocationRecord *allocation;
    uint8_t *second;

    if (stage != Race_LoadStage2 || !Mem_InitPools())
        return 41;
    g_variable55307C = Mem_CreatePool("Vehicle configurations");
    if (g_variable55307C != 1)
        return 42;
    g_pGameRacerStates = racers[0];
    g_NumRacers = 2;
    g_variable494980 = -199;
    g_CameraPosX = g_CameraPosY = g_CameraPosZ = 1;
    g_CameraAngleX = g_CameraAngleY = g_CameraAngleZ = 1;
    g_variable5532B0 = 17;
    *(double *)(racers[1] + 0x00) = 230.5;
    *(double *)(racers[1] + 0x08) = -10;
    *(double *)(racers[1] + 0x10) = 285;
    *(double *)(racers[1] + 0x110) = 0.125;

    Race_InitVehicleConfigs();
    allocation = g_memPools[1]->pages[0]->blocks[0];
    if (allocation->size != 400 || allocation->pointer != g_pVehicleConfigs ||
        g_variable494980 != 201)
        return 43;
    second = g_pVehicleConfigs + 200;
    if (*(double *)(g_pVehicleConfigs + 0x78) != -200 ||
        *(double *)second != 1390 || *(double *)(second + 0x78) != 30.5 ||
        *(double *)(second + 0x80) != -10 || *(double *)(second + 0x88) != 285 ||
        *(double *)(second + 0xb0) != 0.125)
        return 44;
    if (g_CameraPosX != 25600 || g_CameraPosY != 0 || g_CameraPosZ != 25600 ||
        g_CameraAngleX || g_CameraAngleY || g_CameraAngleZ || g_variable5532B0)
        return 45;
    return Mem_ShutdownPools() ? 0 : 46;
}
