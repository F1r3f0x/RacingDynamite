#ifndef IGNITION_RACE_VEHICLE_EFFECTS_H
#define IGNITION_RACE_VEHICLE_EFFECTS_H
#include "race.h"
#include <stddef.h>

/* The 196-byte ring record has eight XYZ vertices, four five-DWORD
 * triangles, then three untouched DWORDs. Keep the canonical backing type. */
typedef struct RaceSkidTriangle {
    int32_t style, a, b, c, material;
} RaceSkidTriangle;
typedef struct RaceSkidGeneratedMesh {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[8];
    RaceSkidTriangle triangles[4];
    int32_t untouched[3];
} RaceSkidGeneratedMesh;
typedef char RaceSkidGenerated196[(sizeof(RaceSkidGeneratedMesh)==196)?1:-1];
typedef char RaceSkidOriginal196[(sizeof(RaceSkidGeometryRecord)==196)?1:-1];
typedef char RaceSkidVertices8[(offsetof(RaceSkidGeneratedMesh,vertices)==8)?1:-1];
typedef char RaceSkidTriangles104[(offsetof(RaceSkidGeneratedMesh,triangles)==104)?1:-1];
typedef char RaceSkidUntouched184[(offsetof(RaceSkidGeneratedMesh,untouched)==184)?1:-1];
typedef char RaceSkidDescriptor32[(sizeof(LisaObjectDescriptor)==32)?1:-1];
typedef char RaceSkidLongDouble8[(sizeof(long double)==8)?1:-1];
extern volatile int32_t g_raceSkidMarksEnabled;
void __cdecl Race_UpdateVehicleEffects(void);
#endif
