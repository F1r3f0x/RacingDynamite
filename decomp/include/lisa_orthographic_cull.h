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
int32_t Lisa_CollectOrthographicVisibleObjects(void);
typedef char LisaCullCameraHomes[(offsetof(LisaCamera, rotation)==24 && offsetof(LisaCamera, unclassified_64)==100)?1:-1];
typedef char LisaCullObjectHomes[(offsetof(LisaSpatialObject,self)==0 && offsetof(LisaSpatialObject,option_c)==36 && offsetof(LisaSpatialObject,spatial_link)==38 && sizeof(LisaSpatialObject)==42)?1:-1];
typedef char LisaCullScalarWidths[(sizeof(void*)==4 && sizeof(int32_t)==4 && sizeof(double)==8 && sizeof(long double)==8)?1:-1];
#endif
