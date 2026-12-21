#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RaceCollisionPoint {
    float x, z;
} RaceCollisionPoint;

typedef struct RaceCollisionReflection {
    double normal[3], velocity[3];
} RaceCollisionReflection;

#pragma pack(push, 4)
typedef struct RaceCollisionImpulseBody {
    double position[2], velocity[2], angular_velocity;
    float mass, inertia, impact;
} RaceCollisionImpulseBody;
#pragma pack(pop)

void Race_ReflectVelocityOnNormal(RaceCollisionReflection *packet);
int Race_FindPolygonEdgeContacts(const volatile RaceCollisionPoint *a, int countA,
                                 const volatile RaceCollisionPoint *b, int countB);
int Race_SolveCollisionImpulse(volatile RaceCollisionImpulseBody *a, volatile RaceCollisionImpulseBody *b);

#ifdef __cplusplus
}
#endif
