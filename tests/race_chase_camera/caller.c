#include <stdint.h>
#include "race_chase_camera.h"
#include "race.h"

extern int32_t g_CameraShakeActive;

int main(void)
{
    uint8_t cfg[200];
    uint8_t racer[0x700];
    uint8_t road[48];
    int32_t seg[12];
    int i;

    for (i = 0; i < (int)sizeof(cfg); ++i) cfg[i] = 0;
    for (i = 0; i < (int)sizeof(racer); ++i) racer[i] = 0;
    for (i = 0; i < (int)sizeof(road); ++i) road[i] = 0;
    for (i = 0; i < 12; ++i) seg[i] = 0;

    *(double *)(cfg + 0x00) = 250.0;
    *(double *)(cfg + 0x08) = 0.5;
    *(int32_t *)(cfg + 0x50) = 100;
    *(int32_t *)(cfg + 0x54) = 300;
    *(double *)(racer + 0xf8) = 0.5;
    *(double *)(racer + 0x110) = 0.1;
    *(double *)(racer + 0x118) = 6.0;
    *(int32_t *)(road + 0) = 1;
    *(double *)(road + 4) = 0.25;
    *(int32_t *)(road + 12) = 1;
    *(double *)(road + 16) = 0.75;

    g_RaceTimer_P2 = 1.0;
    g_ActiveVehicleIndex = 0;
    g_pVehicleConfigs = cfg;
    g_pGameRacerStates = racer;
    g_pTrackRoadSequence = road;
    g_TrackSegmentTable = seg;
    g_CameraShakeActive = 1;

    Race_UpdateChaseCamera();
    if (*(int32_t *)(cfg + 0x54) != 291) return 86;
    return 0;
}
