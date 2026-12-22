#include <rd/core/context.hpp>

namespace rd {
void RacerPhysics::integrate(bool airborne, f64 gravity_scale) {
    RaceCollisionMathState body{};
    body.mass = mass;
    body.inertia = inertia;
    body.front_length = front_length;
    body.rear_length = rear_length;
    body.heading = angle;
    body.yaw_rate = yaw_rate;
    body.x = pos_x;
    body.z = pos_z;
    body.vx = velocity_x;
    body.vz = velocity_z;
    // The drift branch retains the last lateral velocity.
    body.lateral_velocity = lateral_velocity;
    body.steering = smoothed_steering;
    body.pitch = pitch;
    body.roll = roll;
    body.traction_coefficient = traction_coefficient;
    body.resistance_coefficient = resistance_coefficient;
    body.drift_mode = drift_mode;
    body.engine_force = engine_force;
    Race_IntegrateVehicleDynamics(&body, airborne, gravity_scale);
    angle = body.heading;
    yaw_rate = body.yaw_rate;
    pos_x = body.x;
    pos_z = body.z;
    velocity_x = body.vx;
    velocity_z = body.vz;
    speed = body.forward_velocity;
    lateral_velocity = body.lateral_velocity;
    traction_limited = body.traction_limited;
    traction_force = body.traction_force;
    resistance_force = body.resistance_force;
}
} // namespace rd
