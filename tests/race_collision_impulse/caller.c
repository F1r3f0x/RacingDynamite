#include <stdint.h>

#pragma pack(push, 4)
typedef struct Body {
    double position[2];
    double velocity[2];
    double angular_velocity;
    float mass;
    float inertia;
    float impact;
} Body;
#pragma pack(pop)

extern int Race_SolveCollisionImpulse(volatile Body *a, volatile Body *b);
extern volatile float g_raceCollisionCenterX;
extern volatile float g_raceCollisionCenterZ;
extern volatile float g_raceCollisionAngle;

int main(void)
{
    Body a = {{0.0, 0.0}, {10.0, 0.0}, 0.0, 100.0f, 50.0f, 0.0f};
    Body b = {{2.0, 0.0}, {-10.0, 0.0}, 0.0, 100.0f, 50.0f, 0.0f};
    g_raceCollisionCenterX = 1.0f;
    g_raceCollisionCenterZ = 0.0f;
    g_raceCollisionAngle = 1.5707963267949f;
    if (Race_SolveCollisionImpulse(&a, &b) != 1 || a.impact <= 0.0f || b.impact != a.impact) {
        return 86;
    }
    return 0;
}
