#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RaceCollisionMathSegment {
    double x1, z1, x2, z2;
} RaceCollisionMathSegment;

// Both original views refer to this same 0x1d0-byte physics record.
#pragma pack(push, 4)
typedef struct __attribute__((aligned(8))) RaceCollisionMathState {
    double mass, inertia, restitution, front_length, rear_length;
    union { double angle, heading; };
    double yaw_rate;
    uint8_t unused38[0x30];
    double x, z, vx, vz;
    uint8_t unused88[0x10];
    double forward_velocity, lateral_velocity;
    int32_t traction_limited;
    double steering, pitch, roll, traction_coefficient, resistance_coefficient;
    int32_t drift_mode;
    double engine_force, traction_force, resistance_force;
    double local_x[4], local_z[4], radius;
    struct PointXZ { double x, z; } unscaled[4], scaled[4];
    double impact, contact_x, contact_z;
} RaceCollisionMathState;
#pragma pack(pop)

void Race_IntegrateVehicleDynamics(RaceCollisionMathState*, int32_t, double);

void Race_TransformFourPoints(RaceCollisionMathState*, double);
int32_t Race_FindVehiclePairContacts(RaceCollisionMathState*, RaceCollisionMathState*);
int32_t Race_FindSegmentQuadContacts(RaceCollisionMathState*, const RaceCollisionMathSegment*, int32_t);

#ifdef __cplusplus
}
#endif
