#include "race.h"
#include "race_collision_capture.h"
#include "race_countdown.h"
#include "menu.h"

int main(void)
{
    static RaceCollisionVehicleView car;
    static RaceCaptureRecord records[21600];
    RaceCaptureRecord *last = &records[21599];

    g_pGameRacerStates = (uint8_t *)&car;
    g_pRaceOrderingTrackRecords563D7C = (uint8_t *)records;
    g_raceOrderingTrackIndex552F54 = 21599;
    g_raceTrialLimitFlag563C60 = 2;
    g_raceOrderingElapsedTime5285D8 = 0.0;
    g_variable5530B8 = 0;
    g_TrackSplineCount = 100;
    car.x = 25598.25;
    car.y = -3.75;
    car.z = 25602.5;
    car.alternate_height = -1;
    car.pitch = 0.5;
    car.heading = 1.0;
    car.roll = 2.0;
    car.lap = 3;
    car.section = -24;
    Race_CaptureGhostFrame();
    if (last->x != -1 || last->y != 4996 || last->z != 2) return 1;
    if (last->pitch != 512 || last->heading != 1024 || last->roll != 2048) return 2;
    if (g_raceOrderingTrackIndex552F54 || g_variable5530B8 != 1) return 3;
    if (last->progress != 354) return 86;
    return 0;
}
