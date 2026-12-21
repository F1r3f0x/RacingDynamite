#include <iomanip>
#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>
#include <string_view>

using namespace rd;
int main(int argc, char** argv) {
    RacerPhysics p;
    if (argc == 2 && std::string_view(argv[1]) == "--dump") {
        bool air;
        double scale;
        int frames;
        std::cout << std::setprecision(17);
        while (std::cin >> frames >> air >> scale >> p.mass >> p.inertia >> p.restitution >>
               p.front_length >> p.rear_length >> p.angle >> p.yaw_rate >> p.pos_x >> p.pos_z >>
               p.velocity_x >> p.velocity_z >> p.traction_force >> p.resistance_force >>
               p.smoothed_steering >> p.pitch >> p.roll >> p.traction_coefficient >>
               p.resistance_coefficient >> p.engine_force >> p.drift_mode) {
            p.lateral_velocity = 0;
            for (int i = 0; i < frames; ++i) {
                p.integrate(air, scale);
                std::cout << p.angle << ' ' << p.yaw_rate << ' ' << p.pos_x << ' ' << p.pos_z << ' '
                          << p.velocity_x << ' ' << p.velocity_z << ' ' << p.speed << ' '
                          << p.lateral_velocity << ' ' << p.traction_force << ' ' << p.resistance_force
                          << ' ' << p.traction_limited << '\n';
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    p.mass = 1000;
    p.front_length = p.rear_length = 1;
    p.engine_force = 50000;
    p.integrate(false, 1);
    if (!p.traction_limited || p.speed != 0 || p.pos_x <= 0) throw std::runtime_error("launch");
    const auto vx = p.velocity_x;
    p.integrate(true, 4);
    if (p.velocity_x != vx || p.traction_force != 0 || p.speed != vx) throw std::runtime_error("airborne");
    p.drift_mode = true;
    p.integrate(false, 1);
    if (p.velocity_x >= vx || p.traction_limited) throw std::runtime_error("drift");
}
