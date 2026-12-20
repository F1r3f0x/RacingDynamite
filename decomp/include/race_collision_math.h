#ifndef IGNITION_RACE_COLLISION_MATH_H
#define IGNITION_RACE_COLLISION_MATH_H
#include "race_dynamics_leaves.h"
#pragma pack(push, 4)
/* Borrowed complete464-byte camera/physics record. No racer count/backing inferred. */
typedef struct RaceCollisionMathState {
    double mass,inertia,restitution,front_length,rear_length,heading,yaw_rate;
    unsigned char opaque38[0x30];double x,z,vx,vz;unsigned char opaque88[0x10];
    double forward_velocity,lateral_velocity;int32_t traction_limited;
    double steering,pitch,roll,traction_coefficient,resistance_coefficient;
    int32_t drift_mode;double engine_force,traction_force,resistance_force;
    unsigned char opaquef0[0x40];double radius;
    RaceDynamicsPoint unscaled[4],scaled[4];double impact,contact_x,contact_z;
} RaceCollisionMathState;
typedef struct RaceCollisionMathSegment { double x1,z1,x2,z2; } RaceCollisionMathSegment;
/* Actual native private frame extents; slots are reused as doubles, DWORDs and pointers. */
typedef union RaceCollisionMathSlot { double real; uint32_t words[2]; void *pointer; int32_t index; } RaceCollisionMathSlot;
typedef struct RaceCollisionIntegrateFrame { RaceCollisionMathSlot slots[8]; } RaceCollisionIntegrateFrame;
typedef struct RaceCollisionPairResponseFrame { RaceCollisionMathSlot slots[15]; } RaceCollisionPairResponseFrame;
typedef struct RaceCollisionSceneResponseFrame { RaceCollisionMathSlot slots[9]; } RaceCollisionSceneResponseFrame;
typedef struct RaceCollisionContactFrame { RaceCollisionMathSlot slots[20]; } RaceCollisionContactFrame;
#pragma pack(pop)
extern volatile int32_t g_raceCollisionPairEdges[4][2],g_raceCollisionSceneEdges[4][2];
extern volatile double g_raceCollisionPairZ[8],g_raceCollisionPairX[8],g_raceCollisionSceneZ[8],g_raceCollisionSceneX[8];
void Race_IntegrateVehicleDynamics(RaceCollisionMathState *state,int32_t airborne,double gravity_scale);
int32_t Race_ResolveVehiclePairResponse(RaceCollisionMathState *a,RaceCollisionMathState *b,double x,double z,double angle);
int32_t Race_FindVehiclePairContacts(RaceCollisionMathState *a,RaceCollisionMathState *b);
int32_t Race_ApplySceneCollisionResponse(RaceCollisionMathState *state,double x,double z,double angle);
int32_t Race_FindSegmentQuadContacts(RaceCollisionMathState *state,const RaceCollisionMathSegment *segments,int32_t count);
typedef char RaceCollisionMathStateLayout[(sizeof(RaceCollisionMathState)==sizeof(RaceDynamicsCameraView) && offsetof(RaceCollisionMathState,x)==0x68 && offsetof(RaceCollisionMathState,vx)==0x78 && offsetof(RaceCollisionMathState,forward_velocity)==0x98 && offsetof(RaceCollisionMathState,lateral_velocity)==0xa0 && offsetof(RaceCollisionMathState,traction_limited)==0xa8 && offsetof(RaceCollisionMathState,steering)==0xac && offsetof(RaceCollisionMathState,pitch)==0xb4 && offsetof(RaceCollisionMathState,roll)==0xbc && offsetof(RaceCollisionMathState,traction_coefficient)==0xc4 && offsetof(RaceCollisionMathState,resistance_coefficient)==0xcc && offsetof(RaceCollisionMathState,drift_mode)==0xd4 && offsetof(RaceCollisionMathState,engine_force)==0xd8 && offsetof(RaceCollisionMathState,traction_force)==0xe0 && offsetof(RaceCollisionMathState,resistance_force)==0xe8 && offsetof(RaceCollisionMathState,radius)==0x130 && offsetof(RaceCollisionMathState,unscaled)==0x138 && offsetof(RaceCollisionMathState,scaled)==0x178 && offsetof(RaceCollisionMathState,impact)==0x1b8 && offsetof(RaceCollisionMathState,contact_x)==0x1c0 && offsetof(RaceCollisionMathState,contact_z)==0x1c8)?1:-1];
typedef char RaceCollisionMathFrameLayout[(sizeof(RaceCollisionMathSlot)==8 && sizeof(RaceCollisionIntegrateFrame)==64 && sizeof(RaceCollisionPairResponseFrame)==120 && sizeof(RaceCollisionSceneResponseFrame)==72 && sizeof(RaceCollisionContactFrame)==160 && sizeof(RaceCollisionMathSegment)==32)?1:-1];
typedef char RaceCollisionMathStorageLayout[(sizeof(g_raceCollisionPairEdges)==32 && sizeof(g_raceCollisionSceneEdges)==32 && sizeof(g_raceCollisionPairZ)==64 && sizeof(g_raceCollisionPairX)==64 && sizeof(g_raceCollisionSceneZ)==64 && sizeof(g_raceCollisionSceneX)==64)?1:-1];
extern const double g_raceCollisionGravity;
extern const double g_raceCollisionGripTurn;
extern const double g_raceCollisionDriftScale;
extern const double g_raceCollisionDriftTurn;
extern const double g_raceCollisionStep;
extern const double g_raceCollisionQuarterTurn;
extern const double g_raceCollisionPairZero;
extern const double g_raceCollisionPairTwo;
extern const double g_raceCollisionPairOne;
extern const double g_raceCollisionPairNegativeNudge;
extern const double g_raceCollisionPairPositiveNudge;
extern const double g_raceCollisionContactZero;
extern const double g_raceCollisionSceneRestitution;
extern const double g_raceCollisionSceneZero;
extern const double g_raceCollisionSceneTwo;
extern const double g_raceCollisionSceneHalf;
extern const double g_raceCollisionSceneTorqueMaximum;
extern const double g_raceCollisionSceneTorqueMinimum;
extern const double g_raceCollisionSceneOne;
extern const double g_raceCollisionSceneNegativeNudge;
extern const double g_raceCollisionScenePositiveNudge;
extern const double g_raceCollisionSegmentScale;
extern const double g_raceCollisionSceneContactZero;

#endif
