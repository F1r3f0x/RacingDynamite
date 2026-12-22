#include "impact.h"
#include <rd/core/foundation/random.hpp>
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>
#include <limits>

namespace rd {
RaceCollisionMathState RacerPhysics::collision_body() const {
    RaceCollisionMathState body{};
    body.mass = mass;
    body.inertia = inertia;
    body.restitution = restitution;
    body.angle = angle;
    body.yaw_rate = yaw_rate;
    body.x = pos_x;
    body.z = pos_z;
    body.vx = velocity_x;
    body.vz = velocity_z;
    const auto [x0, x1, z0, z1] = bounds;
    body.local_x[0] = body.local_x[1] = x0;
    body.local_x[2] = body.local_x[3] = x1;
    body.local_z[0] = body.local_z[3] = z0;
    body.local_z[1] = body.local_z[2] = z1;
    body.radius = 4;
    Race_TransformFourPoints(&body, footprint_scale);
    return body;
}

namespace {
void apply_motion(RacerPhysics& p, const RaceCollisionMathState& body) {
    p.pos_x = body.x;
    p.pos_z = body.z;
    p.velocity_x = body.vx;
    p.velocity_z = body.vz;
    p.yaw_rate = body.yaw_rate;
    p.footprint_scale = 1;
}
} // namespace

bool RacerPhysics::collide_with(RacerPhysics& other) {
    auto a = collision_body(), b = other.collision_body();
    const bool hit = Race_FindVehiclePairContacts(&a, &b);
    // The original clears both contacts even on a broad-phase miss.
    auto publish = [hit](RacerPhysics& p, const RaceCollisionMathState& body) {
        p.impact = body.impact;
        p.contact_x = body.contact_x;
        p.contact_z = body.contact_z;
        if (!hit) return;
        apply_motion(p, body);
        ++p.pair_contacts;
        if (p.impact > 0) p.last_impact = p.impact;
    };
    publish(*this, a);
    publish(other, b);
    return hit;
}

bool RacerPhysics::collide_walls() {
    if (edges.empty() || edges.size() > std::numeric_limits<int32_t>::max()) return false;
    auto body = collision_body();
    // Only an impulse writes fabs(relative speed). A separating contact
    // leaves the previous pair impact intact, even when its value is zero.
    body.impact = -1;
    if (!Race_FindSegmentQuadContacts(&body, edges.data(), int32_t(edges.size()))) return false;
    ++wall_contacts;
    apply_motion(*this, body);
    if (body.impact >= 0) impact = last_wall_impact = body.impact;
    return true;
}

extern "C" float rd_impact_random(uint32_t* seed) { return random_unit_float(*seed); }

// Race_StepPhysicsFrame plays the pair sound even below the fragment threshold.
// Capture before the next pair can replace the contact point and impact.
void RaceWorldState::pair_effects(std::size_t i, std::size_t j, audio::AudioEngine* mixer) {
    const double sum = physics[i].impact + physics[j].impact;
    if (sum * .5 > 15) {
        auto input = [&](std::size_t index) {
            const auto& r = racers[index];
            const auto& p = physics[index];
            return ImpactInput{r.pos_x, r.pos_y, r.pos_z, p.midpoint_velocity[0], p.midpoint_velocity[1],
                               p.impact, p.contact_x, p.contact_z};
        };
        const ImpactInput pair[] = {input(i), input(j)};
        ImpactOutput output{};
        rd_capture_impact(pair, &ai_random, &output);
        if (mixer)
            mixer->play(sounds.collision(output.sample),
                        {spatial_volume(output.x, output.z, output.volume), u32(output.frequency)});
        for (int k = 0; k < output.count; ++k) {
            const auto& part = output.parts[k];
            RaceParticle p;
            p.kind = RaceParticle::Kind::debris;
            p.position = {part.pos_x, part.pos_y, part.pos_z};
            p.velocity = {part.vel_x, part.vel_y, part.vel_z};
            p.drag = part.drag;
            p.gravity = part.gravity;
            p.rotation = {part.field_24, part.field_28, part.field_2c};
            p.spin = {part.rot_x, part.rot_y, part.rot_z};
            p.material = part.field_3c;
            p.texture = 4 + part.field_40;
            p.fiery_trail = part.field_44 == 1;
            p.age = part.field_48;
            p.lifetime = part.field_4c;
            publish_particle(p);
        }
    }
    play_collision(mixer, i, 3, int(std::min(65536., std::abs(sum * 400))));
}

// The pair and wall solvers share the same impact field. A separating
// wall contact leaves the preceding pair result in place until this pass.
void RaceWorldState::finish_wall_contact(std::size_t index, audio::AudioEngine* mixer) {
    auto& p = physics[index];
    if (p.impact > 5)
        play_collision(mixer, index, 3, int(std::min(65536., (p.impact - 5.) * 2500)));
    p.impact = 0;
    p.check_wall = false;
}

// The coarse gates use the previous pose. The triggering pair still
// exchanges momentum, then the flattened car skips further pair contacts.
void RaceWorldState::collide_cars(audio::AudioEngine* mixer) {
    auto excluded = [](const RacerState& r) {
        return r.has_quit_or_finished || r.reset_to_road || r.in_wreck() || r.crushed_ticks;
    };
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& a = racers[i];
        for (std::size_t j = i + 1; j < racers.size(); ++j) {
            if (excluded(a)) break;
            auto& b = racers[j];
            const double dx = std::abs(a.pos_x - b.pos_x), dz = std::abs(a.pos_z - b.pos_z);
            if (excluded(b) || dx >= 200 || dz >= 200 || std::abs(a.pos_y - b.pos_y) >= 70) continue;
            if (dx < 25 && dz < 25) {
                auto& victim = a.vel_y < b.vel_y ? a : b;
                victim.crushed_ticks = 1;
            }
            if (physics[i].collide_with(physics[j])) pair_effects(i, j, mixer);
        }
    }
}

void RaceWorldState::update_crush(std::size_t index) {
    auto& r = racers[index];
    if (!r.crushed_ticks) return;
    if (++r.crushed_ticks >= 200) {
        const bool blocked = std::ranges::any_of(racers, [&](const auto& other) {
            return &other != &r && std::abs(r.pos_x - other.pos_x) < 30 &&
                   std::abs(r.pos_z - other.pos_z) < 30;
        });
        r.crushed_ticks = blocked ? 200 : 0;
        if (!blocked && !r.airborne) r.vel_y -= 6;
    }
    // Race_UpdateVehiclePhysics samples smoke even on the recovery step.
    if (int(random_unit() * 6) == 0) {
        RaceParticle p;
        p.position = {i32((random_unit() * 50 + r.pos_x - 25) * 1024),
                      i32((r.pos_y + 10) * 1024),
                      i32((random_unit() * 50 + r.pos_z - 25) * 1024)};
        p.velocity = {i32((random_unit() - .5) * 1024), i32((random_unit() + 1) * 1024),
                      i32((random_unit() - .5) * 1024)};
        p.texture = 5;
        p.frame = 3072;
        p.frame_step = 102;
        p.size = i32((random_unit() + 1) * 1024 * 150);
        p.growth = i32((random_unit() + 1) * 1024 * 3);
        p.lifetime = 50;
        publish_particle(p);
    }
}
} // namespace rd
