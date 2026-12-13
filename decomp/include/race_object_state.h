#ifndef IGNITION_RACE_OBJECT_STATE_H
#define IGNITION_RACE_OBJECT_STATE_H
#include "lisa3d.h"

/* Shared Windows dynamic-object cells. These are descriptor-array pointers,
 * not embedded descriptors or newly allocated mesh scratch storage. */
#pragma pack(push, 4)
typedef struct RaceWheelModelGeometry {
    int32_t vertex_count;         /* +00: wheel-model mesh vertex count */
    int32_t unclassified_04;
    int32_t unclassified_08;
} RaceWheelModelGeometry;
#pragma pack(pop)
typedef char RaceWheelModelGeometry12[(sizeof(RaceWheelModelGeometry) == 12) ? 1 : -1];
typedef char RaceWheelModelCount0[(offsetof(RaceWheelModelGeometry, vertex_count) == 0) ? 1 : -1];
typedef char RaceWheelModelField4[(offsetof(RaceWheelModelGeometry, unclassified_04) == 4) ? 1 : -1];
typedef char RaceWheelModelField8[(offsetof(RaceWheelModelGeometry, unclassified_08) == 8) ? 1 : -1];
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile LisaObjectDescriptor * volatile g_pRaceWheelDescriptors552FBC;
extern volatile LisaObjectDescriptor * volatile g_pRaceModel7Descriptors552F70;
extern volatile LisaObjectDescriptor * volatile g_pRaceShadowDescriptors552F20;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern volatile int32_t g_raceObjectUpdateSuppression54F930;

#endif
