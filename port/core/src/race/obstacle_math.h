#pragma once
#include "impact.h"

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

typedef struct RdSceneryClock {
    int32_t kind, timer, phase;
} RdSceneryClock;

int rd_scenery_source(RdSceneryClock *row, const int32_t position[3], uint32_t *seed,
                      SceneryParticle out[2]);

typedef struct RdObstacle {
    double *position, *velocity, *angle, *spin, *impulse;
    double angular;
    float mass, inertia, impact, timer;
    int active, kind, ticks;
} RdObstacle;

typedef struct RdObstacleCar {
    double x, y, z, yaw, yaw_rate, vx, vz;
    float mass, inertia, impact;
    int wrecked, submerged, rolling;
    double lx[4], lz[4];
} RdObstacleCar;

int rd_obstacle_contact(RdObstacle *cp, RdObstacleCar *car, uint32_t *seed);
void rd_obstacle_advance(RdObstacle *cp);
void rd_obstacle_bounce(RdObstacle *cp, const int32_t ground[13]);
void rd_obstacle_light(RdObstacle *cp, SceneryParticle *out);

typedef struct RaceLineAccumulator {
    int32_t count, sum_x, sum_y;
} RaceLineAccumulator;

void Race_ReflectVelocityOnNormal(RaceCollisionReflection *packet);
int Race_FindPolygonEdgeContacts(const volatile RaceCollisionPoint *a, int countA,
                                 const volatile RaceCollisionPoint *b, int countB);
int Race_SolveCollisionImpulse(volatile RaceCollisionImpulseBody *a, volatile RaceCollisionImpulseBody *b);
int32_t Menu_Div16(int32_t num, int32_t denom);
void Race_TestSegmentIntersection(double x0, double y0, double x1, double y1,
                                  double x2, double y2, double x3, double y3,
                                  RaceLineAccumulator *result);
double Race_ComputeHeadingAngle(double first, double second);

#ifdef __cplusplus
}
#endif
