#include "obstacle_math.h"
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
void contact(RaceWorldState& w, Checkpoint& c, audio::AudioEngine* mixer) {
    const auto [x, y, z] = c.position;
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        const auto& r = w.racers[i];
        if (std::abs(r.pos_y - y) >= 50 || r.in_wreck() ||
            std::abs(r.pos_x - x) >= 150 || std::abs(r.pos_z - z) >= 150) continue;
        const auto& bounds = w.models.at(w.players[i].car_model_id).bounds;
        const double ch = std::cos(r.yaw), sh = std::sin(r.yaw);
        RaceCollisionPoint car[4], object[4];
        for (int j = 0; j < 4; ++j) {
            const double lx = 1.1 * bounds[j >= 2], lz = 1.1 * bounds[j == 0 || j == 3 ? 2 : 3];
            car[j] = {float(ch * lx - sh * lz + r.pos_x), float(ch * lz + sh * lx + r.pos_z)};
            object[j] = {float(x + (j == 0 || j == 3 ? -30 : 30)), float(z + (j < 2 ? -30 : 30))};
        }
        if (!Race_FindPolygonEdgeContacts(car, 4, object, 4)) continue;
        auto& p = w.physics[i];
        RaceCollisionImpulseBody a{{r.pos_x, r.pos_z}, {p.obstacle_velocity[0], p.obstacle_velocity[1]},
                                   p.yaw_rate, 10, 4000, p.obstacle_impact};
        RaceCollisionImpulseBody b{{x, z}, {c.impulse_velocity[0], c.impulse_velocity[1]},
                                   c.angular_velocity, c.mass, c.inertia, c.impact};
        if (!Race_SolveCollisionImpulse(&a, &b)) continue;
        // Only yaw and impact feed back into the racer. A settled obstacle
        // retains its impulse packet independently of its flight velocity.
        p.yaw_rate = a.angular_velocity;
        p.obstacle_impact = a.impact;
        c.impulse_velocity = {b.velocity[0], b.velocity[1]};
        c.angular_velocity = b.angular_velocity;
        c.impact = b.impact;
        c.velocity = {b.velocity[0], w.random_unit() * 2 + 2, b.velocity[1]};
        c.spin.fill(b.impact * 5.f);
        c.active = true;
        if (mixer && a.impact > 10) {
            const int volume = int(std::min(65536., (double(a.impact) - 10) * 3000));
            const auto gain = w.attenuation(int(r.pos_x), int(r.pos_z), .8, .8);
            mixer->play(w.sounds.collisions[1], {int(volume * gain), 22000});
        }
    }
}
} // namespace

void Checkpoint::advance() {
    velocity[0] *= .99;
    velocity[1] -= .4;
    velocity[2] *= .99;
    for (int i = 0; i < 3; ++i) {
        angle[i] += spin[i];
        if (angle[i] <= 0) angle[i] += 3600;
        if (angle[i] >= 3599) angle[i] -= 3600;
        spin[i] *= .98;
        position[i] = std::clamp(position[i] + velocity[i], i == 1 ? -10000. : 0.,
                                 i == 1 ? 10000. : 51200.);
    }
}

void Checkpoint::bounce(const GroundResult& ground) {
    const auto [nx, ny, nz] = ground.normal_or_offset;
    if (ground.material == -1 || !ny) return;
    const auto& [a, b, d] = ground.vertices;
    const double ax = double(a[0]) - b[0], ay = double(a[1]) - b[1], az = double(a[2]) - b[2];
    const double px = position[0] - a[0], pz = position[2] - a[2];
    const double surface = -((nz * (-az - pz) + nx * (-ax - px) - ay * ny) / ny + a[1]) + 15;
    if (surface <= position[1]) return;
    const auto [x, y, z] = velocity;
    const double speed = std::sqrt(x * x + y * y + z * z);
    if (speed < 2) {
        velocity = spin = {};
        active = false;
        return;
    }
    const double bx = double(d[0]) - b[0], by = double(d[1]) - b[1], bz = double(d[2]) - b[2];
    RaceCollisionReflection packet{{bz * ay - az * by, bz * ax - az * bx, by * ax - bx * ay}, {x, y, z}};
    Race_ReflectVelocityOnNormal(&packet);
    velocity = {packet.velocity[0] * .9, std::min(20., packet.velocity[1] * .6), packet.velocity[2] * .9};
    position[1] = surface;
    spin.fill(speed * 5);
}

bool RaceWorldState::update_checkpoints(gfx::LisaSystem& lisa, audio::AudioEngine* mixer) {
    for (auto& c : scene.checkpoints) {
        if (!c.active) {
            contact(*this, c, mixer);
        } else {
            c.advance();
            const auto& [x, y, z] = c.position;
            if (!raycast(lisa, i32(x), i32(y) + 150, i32(z))) return false;
            c.bounce(ray_result);
            auto& object = scene.placements.at(c.placement);
            for (int i = 0; i < 3; ++i) {
                object.position[i] = i32(c.position[i]);
                object.parameter[i] = i32(c.angle[i]);
            }
            // Windows logs moves outside the grid and continues the race.
            lisa.update_object_spatial_grid(object);
        }
        if (c.kind != 4) continue;
        const int limit = c.ticks / 5;
        if (c.timer < limit) {
            RaceParticle light;
            light.texture = 3;
            light.size = 0x64000;
            light.lifetime = 2;
            light.frame = (c.timer == limit - 1 ? 4 : c.timer ? 2 : 0) * 1024;
            const auto& [x, y, z] = c.position;
            light.position = {i32(x * 1024), i32((y + 20) * 1024), i32(z * 1024)};
            publish_particle(light);
        }
        if (++c.timer >= c.ticks) c.timer = 0;
    }
    return true;
}
} // namespace rd
