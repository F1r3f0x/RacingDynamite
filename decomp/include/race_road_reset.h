#ifndef IGNITION_RACE_ROAD_RESET_H
#define IGNITION_RACE_ROAD_RESET_H
#include "race_vehicle_object_update.h"
#include "lisa_dynamic_object.h"
#include <stddef.h>
#pragma pack(push, 4)
typedef union RaceRoadResetScratch { double scalar; int32_t words[2]; } RaceRoadResetScratch;
typedef union RaceRoadResetWheelCursor { int32_t placement_y; uint32_t wheel_cursor; } RaceRoadResetWheelCursor;
typedef union RaceRoadResetPosition { double position_z; int32_t placement_x; uint32_t words[2]; } RaceRoadResetPosition;
typedef union RaceRoadResetPlacement { int32_t placement_z; uint32_t section_byte_offset; } RaceRoadResetPlacement;
typedef struct RaceRoadResetFrame {
    RaceRoadResetScratch scratch;
    int32_t sum_x;
    RaceRoadResetWheelCursor wheel;
    int32_t section;
    RaceRoadResetPosition position;
    double heading;
    int32_t sum_z;
    RaceRoadResetPlacement placement;
    int32_t position_y;
    int32_t sample_count;
} RaceRoadResetFrame;
/* Consumed64-byte result window, not the allocation extent of the callee. */
typedef struct RaceRoadResetGroundView { int32_t words[16]; } RaceRoadResetGroundView;
#pragma pack(pop)
extern volatile int32_t g_lisaVisibilityRegion; /* Lisa-owned VA0063C5D8 */
extern const double g_raceRoadResetQuarterTurn, g_raceRoadResetZero, g_raceRoadResetTurn;
extern const double g_raceRoadResetAngleDegrees, g_raceRoadResetAngleUnits, g_raceRoadResetCameraScale;
extern char g_raceRoadResetMeshError[31], g_raceRoadResetGroundError[54];
const volatile RaceRoadResetGroundView *__cdecl Race_QueryGroundSurface(int32_t x, int32_t y, int32_t z, int32_t mask, int32_t margin);
int32_t __cdecl Lisa_CollectOrthographicVisibleObjects(void);
void Race_ResetVehicleToRoad(void);
typedef char RaceRoadResetFrame52[(sizeof(RaceRoadResetFrame)==52)?1:-1];
typedef char RaceRoadResetEarlyHomes[(offsetof(RaceRoadResetFrame,sum_x)==8 && offsetof(RaceRoadResetFrame,wheel)==12 && offsetof(RaceRoadResetFrame,section)==16)?1:-1];
typedef char RaceRoadResetFloatHomes[(offsetof(RaceRoadResetFrame,position)==20 && offsetof(RaceRoadResetFrame,heading)==28)?1:-1];
typedef char RaceRoadResetLateHomes[(offsetof(RaceRoadResetFrame,sum_z)==36 && offsetof(RaceRoadResetFrame,placement)==40 && offsetof(RaceRoadResetFrame,position_y)==44 && offsetof(RaceRoadResetFrame,sample_count)==48)?1:-1];
typedef char RaceRoadResetGround64[(sizeof(RaceRoadResetGroundView)==64)?1:-1];
typedef char RaceRoadResetScalarWidths[(sizeof(double)==8 && sizeof(long double)==8 && sizeof(void*)==4 && sizeof(int32_t)==4)?1:-1];
#endif
