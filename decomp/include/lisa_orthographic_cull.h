#ifndef IGNITION_LISA_ORTHOGRAPHIC_CULL_H
#define IGNITION_LISA_ORTHOGRAPHIC_CULL_H
#include "lisa3d.h"
typedef struct LisaCullNumeric {
    double template_factor;
    double rotation_to_radians;
    double negative_projection_scale;
    double plane_depth;
    float stored_1000;
    float normal_scale;
} LisaCullNumeric;

extern const LisaCullNumeric g_lisaCullNumeric;
typedef char LisaCullNumericLayout[(sizeof(LisaCullNumeric) == 40 &&
    offsetof(LisaCullNumeric, rotation_to_radians) == 8 &&
    offsetof(LisaCullNumeric, negative_projection_scale) == 16 &&
    offsetof(LisaCullNumeric, plane_depth) == 24 &&
    offsetof(LisaCullNumeric, stored_1000) == 32 &&
    offsetof(LisaCullNumeric, normal_scale) == 36) ? 1 : -1];
int32_t sub_00448C30(void);
typedef char LisaCullCameraHomes[(offsetof(LisaCamera, rotation)==24 && offsetof(LisaCamera, unclassified_64)==100)?1:-1];
typedef char LisaCullObjectHomes[(offsetof(LisaSpatialObject,self)==0 && offsetof(LisaSpatialObject,option_c)==36 && offsetof(LisaSpatialObject,spatial_link)==38 && sizeof(LisaSpatialObject)==42)?1:-1];
typedef char LisaCullScalarWidths[(sizeof(void*)==4 && sizeof(int32_t)==4 && sizeof(double)==8 && sizeof(long double)==8)?1:-1];
/* Twelve native local bytes after the four saved-register DWORDs. */
#pragma pack(push, 4)
typedef union LisaCullContinuation {
    int32_t remaining;
    LisaSpatialObject * volatile *cells;
} LisaCullContinuation;
typedef struct LisaCullFrame {
    uint32_t template_index;
    LisaCullContinuation continuation;
    int32_t remaining;
} LisaCullFrame;
#pragma pack(pop)
typedef char LisaCullFrame12[(sizeof(LisaCullFrame)==12)?1:-1];
typedef char LisaCullFrameHomes[(offsetof(LisaCullFrame,template_index)==0 && offsetof(LisaCullFrame,continuation)==4 && offsetof(LisaCullFrame,remaining)==8)?1:-1];
#endif
