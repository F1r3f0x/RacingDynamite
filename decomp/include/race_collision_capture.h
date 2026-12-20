#ifndef IGNITION_RACE_COLLISION_CAPTURE_H
#define IGNITION_RACE_COLLISION_CAPTURE_H
#include "race_dynamics_leaves.h"
#pragma pack(push, 4)
/* Consumed field prefixes and fixed strides, never owned arrays/capacities. */
typedef struct RaceCollisionVehicleView {
    double x, y, z; unsigned char opaque18[0xe0]; double heading;
    unsigned char opaque100[8]; double pitch, roll;
    unsigned char opaque118[0x23c]; int32_t alternate_height;
    unsigned char opaque358[12]; int32_t section;
    unsigned char opaque368[12]; int32_t lap, section_exception;
    unsigned char opaque37c[0x2c4]; double velocity_x, velocity_z;
} RaceCollisionVehicleView;
typedef struct RaceCollisionCameraView { unsigned char opaque0[0x1b8]; double impact, contact_x, contact_z; } RaceCollisionCameraView;
typedef struct RaceCollisionFrame { uint32_t first_camera_offset, second_racer_offset; int32_t remaining; } RaceCollisionFrame;
typedef struct RaceCollisionEntry { void *return_address; int32_t first_index, second_index; } RaceCollisionEntry;
typedef struct RaceCaptureRecord { int16_t x,y,z,pitch,heading,roll,progress; } RaceCaptureRecord;
#pragma pack(pop)
extern volatile int32_t g_ghostDisabledFlag; /* game_state-owned VA005530B8 */
extern const volatile double g_raceCollisionAverage;
extern const volatile double g_raceCollisionVolumeScale;
extern const volatile double g_raceCollisionContactFixed;
extern const volatile double g_raceCollisionFixed;
extern const volatile double g_raceCollisionSpread;
extern const volatile double g_raceCollisionBias;
extern const volatile double g_raceCollisionSpinRange;
extern const volatile double g_raceCollisionSpinBias;
extern const double g_raceCaptureOrigin;
extern const double g_raceCaptureHeightOffset;
extern const double g_raceCaptureAngleScale;

void Race_CaptureImpactParticles(int32_t first_index, int32_t second_index);
void Race_CaptureGhostFrame(void);
typedef char RaceCollisionVehicleLayout[(sizeof(RaceCollisionVehicleView)==0x650 && offsetof(RaceCollisionVehicleView,heading)==0xf8 && offsetof(RaceCollisionVehicleView,pitch)==0x108 && offsetof(RaceCollisionVehicleView,roll)==0x110 && offsetof(RaceCollisionVehicleView,alternate_height)==0x354 && offsetof(RaceCollisionVehicleView,section)==0x364 && offsetof(RaceCollisionVehicleView,lap)==0x374 && offsetof(RaceCollisionVehicleView,section_exception)==0x378 && offsetof(RaceCollisionVehicleView,velocity_x)==0x640 && offsetof(RaceCollisionVehicleView,velocity_z)==0x648)?1:-1];
typedef char RaceCollisionCameraLayout[(sizeof(RaceCollisionCameraView)==sizeof(RaceDynamicsCameraView) && offsetof(RaceCollisionCameraView,impact)==0x1b8 && offsetof(RaceCollisionCameraView,contact_x)==0x1c0 && offsetof(RaceCollisionCameraView,contact_z)==0x1c8)?1:-1];
typedef char RaceCollisionFrameLayout[(sizeof(RaceCollisionFrame)==12 && offsetof(RaceCollisionFrame,remaining)==8 && sizeof(RaceCollisionEntry)==12 && offsetof(RaceCollisionEntry,first_index)==4 && offsetof(RaceCollisionEntry,second_index)==8)?1:-1];
typedef char RaceCaptureRecordLayout[(sizeof(RaceCaptureRecord)==14 && offsetof(RaceCaptureRecord,pitch)==6 && offsetof(RaceCaptureRecord,heading)==8 && offsetof(RaceCaptureRecord,roll)==10 && offsetof(RaceCaptureRecord,progress)==12)?1:-1];
#endif
