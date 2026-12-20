#ifndef IGNITION_RACE_GHOST_MOTION_H
#define IGNITION_RACE_GHOST_MOTION_H
#include "lisa3d.h"
void Race_UpdateGhostMotion(void);
extern volatile LisaObjectDescriptor * volatile g_ghostDescriptors525E40;
extern volatile int32_t g_ghostCarId563D30;
extern volatile int32_t g_ghostCarMesh6016A0[2000];
extern volatile int32_t g_ghostWheelMeshes525EA0[4][0x208];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];
void Race_LoadGhostData(void);
extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostBestTime525E44;
extern char g_ghostDisplayName601680[32];
#endif
