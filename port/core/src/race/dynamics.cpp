#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
// Race_IntegrateVehicleDynamics at 0x40e6b0. Preserve the original rounded
// quarter turn and sample forward speed before changing the heading.
void RacerPhysics::integrate(bool airborne, f64 gravity_scale) {
    constexpr double Gravity = 9.81, QuarterTurn = 1.570798, Step = 1.0 / 72;
    constexpr double GripTurn = 1.0 / 24, DriftTurn = 1.0 / 36, DriftScale = 0.2;
    double old_heading = angle;
    double old_engine_force = engine_force;
    double tan_pitch, tan_roll, cos_h, sin_h;

    if (airborne) {
        double perp = angle + QuarterTurn;
        lateral_velocity = std::sin(perp) * velocity_z + std::cos(perp) * velocity_x;
        traction_force = 0.0;
        resistance_force = 0.0;
        traction_limited = true;
        speed = std::sin(angle) * velocity_z + std::cos(angle) * velocity_x;
        angle += yaw_rate * Step;
        tan_pitch = std::tan(pitch);
        tan_roll = std::tan(roll);
        cos_h = std::cos(angle);
        sin_h = std::sin(angle);
    } else {
        double normal_cos = std::cos(roll) * std::cos(pitch);
        double target_yaw_rate, max_yaw_delta;
        double vel_angle = 0.0, magnitude = 0.0;
        double perp, cos_perp, sin_perp;
        double sin_p, sin_r;

        traction_force = (traction_coefficient * mass) * normal_cos * Gravity;
        resistance_force = (resistance_coefficient * mass) * normal_cos * Gravity;
        speed = std::sin(angle) * velocity_z + std::cos(angle) * velocity_x;

        if (!drift_mode) {
            target_yaw_rate = (std::tan(smoothed_steering) / (front_length + rear_length)) * speed;
            max_yaw_delta = (traction_force / inertia) * GripTurn;
        } else {
            if (velocity_z != 0.0 || velocity_x != 0.0) {
                vel_angle = std::atan2(velocity_z, velocity_x);
            }
            magnitude = std::sqrt(velocity_z * velocity_z + velocity_x * velocity_x);
            max_yaw_delta = (traction_force / inertia) * DriftTurn;
            target_yaw_rate = std::sin(old_heading - vel_angle) * magnitude * DriftScale;
        }

        if (std::fabs(yaw_rate - target_yaw_rate) <= max_yaw_delta) {
            yaw_rate = target_yaw_rate;
        } else if (yaw_rate < target_yaw_rate) {
            yaw_rate += max_yaw_delta;
        } else {
            yaw_rate -= max_yaw_delta;
        }

        traction_limited = false;
        angle += yaw_rate * Step;

        perp = angle + QuarterTurn;
        cos_perp = std::cos(perp);
        sin_perp = std::sin(perp);
        cos_h = std::cos(angle);
        sin_h = std::sin(angle);
        sin_p = std::sin(pitch);
        sin_r = std::sin(roll);

        if (!drift_mode) {
            double drive_force = old_engine_force;
            double a_fwd, lat_vel, max_lat;

            if (traction_force <= drive_force) {
                traction_limited = true;
                drive_force = traction_force;
            }
            a_fwd = drive_force / mass + sin_p * gravity_scale * Gravity;
            velocity_x += (cos_h * a_fwd + cos_perp * sin_r * gravity_scale * Gravity) * Step;
            velocity_z += (sin_h * a_fwd + sin_perp * sin_r * gravity_scale * Gravity) * Step;

            lat_vel = velocity_z * sin_perp + velocity_x * cos_perp;
            max_lat = (resistance_force / mass) * Step;
            lateral_velocity = lat_vel;
            if (std::fabs(lat_vel) < max_lat) {
                max_lat = std::fabs(lat_vel);
            }
            if (0.0 > lat_vel) {
                max_lat = -max_lat;
            }
            velocity_x -= max_lat * cos_perp;
            velocity_z -= max_lat * sin_perp;
        } else {
            double drag = (resistance_force / mass) * Step;
            velocity_x += (cos_perp * sin_r * Gravity + cos_h * sin_p * Gravity) * gravity_scale * Step;
            velocity_z += (sin_perp * sin_r * Gravity + sin_h * sin_p * Gravity) * gravity_scale * Step;
            if (magnitude < drag) {
                drag = magnitude;
            }
            velocity_x -= std::cos(vel_angle) * drag;
            velocity_z -= std::sin(vel_angle) * drag;
        }

        tan_pitch = std::tan(pitch);
        tan_roll = std::tan(roll);
    }

    pos_x += std::cos(std::atan(cos_h * tan_pitch + sin_h * tan_roll)) * velocity_x * Step;
    pos_z += std::cos(std::atan(sin_h * tan_pitch + cos_h * tan_roll)) * velocity_z * Step;
}
} // namespace rd
