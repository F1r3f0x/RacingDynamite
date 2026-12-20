#ifndef IGNITION_RACE_DYNAMICS_LEAVES_H
#define IGNITION_RACE_DYNAMICS_LEAVES_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push, 4)
/* Borrowed strides/fields; no backing or racer/camera capacity inferred. */
typedef struct RaceDynamicsRacerView {
    unsigned char opaque0[8]; double y;
    unsigned char opaque10[0x110]; double ground_y;
    unsigned char opaque128[0x148]; int32_t airborne, opaque274, landing_impact;
    unsigned char opaque27c[0x45cc]; int32_t tracking_gate;
} RaceDynamicsRacerView;
typedef struct RaceDynamicsPoint { double x, z; } RaceDynamicsPoint;
typedef struct RaceDynamicsCameraView {
    unsigned char opaque0[0x28]; double angle;
    unsigned char opaque30[0x38]; double x, z, velocity_x, velocity_z;
    unsigned char opaque88[0x68]; double local_x[4], local_z[4];
    unsigned char opaque130[8]; RaceDynamicsPoint unscaled[4], scaled[4];
    unsigned char opaque1b8[0x18];
} RaceDynamicsCameraView;
typedef struct RaceDynamicsFrame { double x, z, sine, cosine; } RaceDynamicsFrame;
typedef struct RaceDynamicsEntry { void *return_address; RaceDynamicsCameraView *camera; double scale; } RaceDynamicsEntry;
#pragma pack(pop)
extern const double g_raceDynamicsLandingMargin, g_raceDynamicsTrackingStep;
void Race_HandleVehicleLanding(int32_t index);
void Race_UpdateCameraTracking(int32_t index);
void Race_TransformFourPoints(RaceDynamicsCameraView *camera, double scale);
typedef char RaceDynamicsRacerLayout[(sizeof(RaceDynamicsRacerView)==0x484c && offsetof(RaceDynamicsRacerView,y)==8 && offsetof(RaceDynamicsRacerView,ground_y)==0x120 && offsetof(RaceDynamicsRacerView,airborne)==0x270 && offsetof(RaceDynamicsRacerView,landing_impact)==0x278 && offsetof(RaceDynamicsRacerView,tracking_gate)==0x4848)?1:-1];
typedef char RaceDynamicsCameraLayout[(sizeof(RaceDynamicsCameraView)==0x1d0 && offsetof(RaceDynamicsCameraView,angle)==0x28 && offsetof(RaceDynamicsCameraView,x)==0x68 && offsetof(RaceDynamicsCameraView,z)==0x70 && offsetof(RaceDynamicsCameraView,velocity_x)==0x78 && offsetof(RaceDynamicsCameraView,velocity_z)==0x80 && offsetof(RaceDynamicsCameraView,local_x)==0xf0 && offsetof(RaceDynamicsCameraView,local_z)==0x110 && offsetof(RaceDynamicsCameraView,unscaled)==0x138 && offsetof(RaceDynamicsCameraView,scaled)==0x178)?1:-1];
typedef char RaceDynamicsFrameLayout[(sizeof(RaceDynamicsFrame)==32 && offsetof(RaceDynamicsFrame,z)==8 && offsetof(RaceDynamicsFrame,sine)==16 && offsetof(RaceDynamicsFrame,cosine)==24 && sizeof(RaceDynamicsEntry)==16 && offsetof(RaceDynamicsEntry,scale)==8 && sizeof(long double)==8)?1:-1];
#endif
