#include "race_collision_math.h"
#include <string.h>

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    RaceCollisionMathState s;

    /* 1. Airborne step */
    memset(&s, 0, sizeof(s));
    s.mass = 100.0; s.inertia = 50.0;
    s.heading = 0.5; s.yaw_rate = 1.2;
    s.x = 10.0; s.z = 20.0;
    s.vx = 12.0; s.vz = -4.0;
    s.pitch = 0.1; s.roll = -0.05;
    s.traction_force = 99.0; s.resistance_force = 55.0;
    Race_IntegrateVehicleDynamics(&s, 1, 1.0);
    if (s.traction_limited != 1) return fail(1);
    if (s.traction_force != 0.0 || s.resistance_force != 0.0) return fail(2);
    if (s.x == 10.0 || s.z == 20.0) return fail(3);

    /* 2. Ground grip step */
    memset(&s, 0, sizeof(s));
    s.mass = 120.0; s.inertia = 60.0;
    s.front_length = 1.5; s.rear_length = 1.5;
    s.heading = 0.2; s.yaw_rate = 0.0;
    s.vx = 10.0; s.vz = 2.0;
    s.steering = 0.3;
    s.pitch = 0.05; s.roll = -0.03;
    s.traction_coefficient = 0.8; s.resistance_coefficient = 0.5;
    s.drift_mode = 0; s.engine_force = 5000.0;
    Race_IntegrateVehicleDynamics(&s, 0, 1.0);
    if (s.traction_limited != 1) return fail(4);
    if (s.x <= 0.0) return fail(5);

    /* 3. Ground drift step */
    memset(&s, 0, sizeof(s));
    s.mass = 120.0; s.inertia = 60.0;
    s.heading = 0.8; s.yaw_rate = 0.1;
    s.vx = 8.0; s.vz = 6.0;
    s.pitch = 0.02; s.roll = 0.04;
    s.traction_coefficient = 0.6; s.resistance_coefficient = 0.4;
    s.drift_mode = 1;
    Race_IntegrateVehicleDynamics(&s, 0, 1.0);
    if (s.traction_limited != 0) return fail(6);
    if (s.z == 0.0) return fail(7);

    return 0;
}
