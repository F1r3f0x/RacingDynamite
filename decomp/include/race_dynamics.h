#ifndef IGNITION_RACE_DYNAMICS_H
#define IGNITION_RACE_DYNAMICS_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push, 4)
typedef union RaceClearanceFlag {
    double value;
    uint32_t words[2];
} RaceClearanceFlag;
/* Consumed five-double record, not an allocation or a bounded edge array. */
typedef struct RaceClearanceEdge {
    RaceClearanceFlag flag;
    double x1, z1, x2, z2;
} RaceClearanceEdge;
#pragma pack(pop)
typedef char RaceClearanceEdge40[(sizeof(RaceClearanceEdge)==40 && offsetof(RaceClearanceEdge,x1)==8 && offsetof(RaceClearanceEdge,z1)==16 && offsetof(RaceClearanceEdge,x2)==24 && offsetof(RaceClearanceEdge,z2)==32)?1:-1];
extern volatile uint8_t g_raceChangedCarMeshScratch[]; /* VA00603AE0, 8000-byte walk */
extern volatile RaceClearanceEdge g_raceClearanceEdges[]; /* VA004C5B08 */
extern const double g_raceChangedMeshScaleX;
extern const double g_raceChangedMeshScaleY;
extern const double g_raceChangedMeshScaleZ;
void Race_ResetVehicleMesh(int32_t racer_index);
int32_t Race_CollectClearanceEdges(volatile double *output,int32_t x,int32_t y,int32_t z,int32_t mode);
#endif
