#ifndef IGNITION_RACE_VERTICAL_BODY_H
#define IGNITION_RACE_VERTICAL_BODY_H
#include "race_dynamics_leaves.h"
#pragma pack(push, 4)
/* Borrowed racer fields only. No racer count or projection allocation inferred. */
typedef struct RaceVerticalBodyView {
    double x,y,z,dx,dy,dz,old_dx;unsigned char opaque38[8];
    double old_dz,front_x,front_z;unsigned char opaque58[0x60];
    double lateral_speed,longitudinal_speed,lateral_drag,longitudinal_drag,lateral_limit,longitudinal_limit;
    unsigned char opaquee8[0x10];double heading;unsigned char opaque100[0x18];
    double speed,ground_y,old_ground_y;unsigned char opaque130[0x40];int32_t surface;
    unsigned char opaque174[0xfc];int32_t airborne,terrain,landing;
    unsigned char opaque27c[0xd8];int32_t exploded,burning;
    unsigned char opaque35c[0x1cc];int32_t finished;
    unsigned char opaque52c[0xd8];int32_t special;
    unsigned char opaque608[0x423c];int32_t mesh;unsigned char opaque4848[4];
} RaceVerticalBodyView;
typedef struct RaceVerticalFrame { double delta,spill; } RaceVerticalFrame;
typedef struct RaceBodyFrame { double spill,dz,dx; } RaceBodyFrame;
/* First consumed DWORD at VA00527F94,200-byte indexed stride. Unknown full allocation. */
/* Original image backing: windows_zero_fill_layout.md; individual end unknown. */
extern volatile unsigned char g_raceBodyProjection[];
typedef struct RaceBodyProjectionView {
    int32_t inner_x,opaque4,inner_y,outer_x,opaque10,outer_y,full_x,opaque1c,full_y;
    unsigned char opaque24[0x4c];int32_t width,height;
} RaceBodyProjectionView;
#pragma pack(pop)
void Race_IntegrateVerticalBody(int32_t index);
void Race_ClampBodyAcceleration(int32_t index);
typedef char RaceVerticalBodyLayout[(sizeof(RaceVerticalBodyView)==sizeof(RaceDynamicsRacerView) && offsetof(RaceVerticalBodyView,old_dx)==0x30 && offsetof(RaceVerticalBodyView,old_dz)==0x40 && offsetof(RaceVerticalBodyView,front_x)==0x48 && offsetof(RaceVerticalBodyView,front_z)==0x50 && offsetof(RaceVerticalBodyView,lateral_speed)==0xb8 && offsetof(RaceVerticalBodyView,longitudinal_speed)==0xc0 && offsetof(RaceVerticalBodyView,lateral_drag)==0xc8 && offsetof(RaceVerticalBodyView,longitudinal_drag)==0xd0 && offsetof(RaceVerticalBodyView,lateral_limit)==0xd8 && offsetof(RaceVerticalBodyView,longitudinal_limit)==0xe0 && offsetof(RaceVerticalBodyView,heading)==0xf8 && offsetof(RaceVerticalBodyView,speed)==0x118 && offsetof(RaceVerticalBodyView,ground_y)==0x120 && offsetof(RaceVerticalBodyView,old_ground_y)==0x128 && offsetof(RaceVerticalBodyView,surface)==0x170 && offsetof(RaceVerticalBodyView,airborne)==0x270 && offsetof(RaceVerticalBodyView,terrain)==0x274 && offsetof(RaceVerticalBodyView,landing)==0x278 && offsetof(RaceVerticalBodyView,exploded)==0x354 && offsetof(RaceVerticalBodyView,burning)==0x358 && offsetof(RaceVerticalBodyView,finished)==0x528 && offsetof(RaceVerticalBodyView,special)==0x604 && offsetof(RaceVerticalBodyView,mesh)==0x4844)?1:-1];
typedef char RaceVerticalBodyFrames[(sizeof(RaceVerticalFrame)==16 && offsetof(RaceVerticalFrame,spill)==8 && sizeof(RaceBodyFrame)==24 && offsetof(RaceBodyFrame,dz)==8 && offsetof(RaceBodyFrame,dx)==16)?1:-1];
typedef char RaceBodyProjectionLayout[(sizeof(RaceBodyProjectionView)==120 && offsetof(RaceBodyProjectionView,inner_y)==8 && offsetof(RaceBodyProjectionView,outer_x)==12 && offsetof(RaceBodyProjectionView,outer_y)==20 && offsetof(RaceBodyProjectionView,full_x)==24 && offsetof(RaceBodyProjectionView,full_y)==32 && offsetof(RaceBodyProjectionView,width)==112 && offsetof(RaceBodyProjectionView,height)==116)?1:-1];
extern const double g_raceVerticalSlowLimit;
extern const double g_raceVerticalSlopeLimit;
extern const double g_raceVerticalSlopeScale;
extern const double g_raceVerticalGravity;
extern const double g_raceVerticalRideHeight;
extern const double g_raceVerticalBounceThreshold;
extern const double g_raceVerticalHardBounce;
extern const double g_raceVerticalSoftBounce;
extern const double g_raceVerticalBounceFloor;
extern const double g_raceVerticalFatalSlope;
extern const double g_raceVerticalFixed;
extern const double g_raceVerticalVolumeScale;
extern const double g_raceVerticalVolumeBias;
extern const double g_raceBodyAccelerationMaximum;
extern const double g_raceBodyAccelerationMinimum;
extern const double g_raceBodyTurn;
extern const double g_raceBodyLateralScale;
extern const double g_raceBodyLongitudinalScale;
extern const double g_raceBodyInnerProjection;
extern const double g_raceBodyProjectionX;
extern const double g_raceBodyProjectionY;
extern const double g_raceBodyOuterProjection;

#endif
