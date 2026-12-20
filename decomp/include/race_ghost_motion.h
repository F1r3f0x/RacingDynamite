#ifndef IGNITION_RACE_GHOST_MOTION_H
#define IGNITION_RACE_GHOST_MOTION_H
#include "lisa3d.h"
void Race_UpdateGhostMotion(void);
extern volatile LisaObjectDescriptor * volatile g_ghostDescriptors;
extern volatile int32_t g_ghostCarId;
extern volatile int32_t g_ghostCarMesh[2000];
extern volatile int32_t g_ghostWheelMeshes[4][0x208];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels[11][4];
void Race_LoadGhostData(void);
extern const volatile LisaObjectMesh * volatile g_ghostCarModels[11];
extern volatile int32_t g_ghostWheelOffsetZ[11][4];
extern volatile int32_t g_ghostWheelOffsetX[11][4];
extern volatile int32_t g_ghostBestTime;
extern char g_ghostDisplayName[32];
#endif
