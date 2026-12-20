#ifndef IGNITION_RACE_GEAR_SELECTION_H
#define IGNITION_RACE_GEAR_SELECTION_H
#include <stdint.h>
extern int16_t g_raceTorqueCurves[11][3][200];
#define g_raceGearCurveOne (g_raceTorqueCurves[0][1])
#define g_raceGearCurveTwo (g_raceTorqueCurves[0][2])
void Race_SelectAutomaticGear(int32_t player_index);
#endif
