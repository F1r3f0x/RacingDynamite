#include "impact.h"
#include <rd/core/foundation/random.hpp>
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>
#include <rd/core/math/scalar_math.hpp>

namespace rd {
namespace {
struct Point {
    double x, z;
    Point operator-(Point b) const { return {x - b.x, z - b.z}; }
    double squared() const { return x * x + z * z; }
    double direction() const { return x == 0 && z == 0 ? 0 : std::atan2(z, x); }
};
int sign(double x) { return int(sign_double(x)); }

// Race_TransformFourPoints uses unscaled corners for car pairs.
std::array<Point, 4> corners(const RacerPhysics& p, double scale = 1) {
    const auto [x0, x1, z0, z1] = p.bounds;
    std::array<Point, 4> result{{{x0, z0}, {x0, z1}, {x1, z1}, {x1, z0}}};
    const auto c = std::cos(p.angle), s = std::sin(p.angle);
    for (auto& v : result)
        v = {p.pos_x + (c * v.x - s * v.z) * scale, p.pos_z + (s * v.x + c * v.z) * scale};
    return result;
}

bool crossing(Point a, Point b, Point c, Point d, Point& out) {
    const auto u = a - b, v = c - d;
    auto side = [](Point p, Point edge) { return sign(p.z * edge.x - p.x * edge.z); };
    if (side(a - c, u) == side(a - d, u) || side(c - a, v) == side(c - b, v)) return false;
    const auto x = v.z * u.x, z = v.x * u.z;
    if (x == z) return false;
    out = {(c.x * x - a.x * z + (a.z - c.z) * v.x * u.x) / (x - z),
           (c.z * z - a.z * x + (a.x - c.x) * v.z * u.z) / (z - x)};
    return true;
}

struct Contacts {
    std::array<Point, 8> hits{};
    int count = 0;
    bool add(Point from, Point to, const std::array<Point, 4>& quad) {
        for (int j = 0; j < 4; ++j) {
            Point hit{};
            if (!crossing(from, to, quad[j], quad[(j + 1) % 4], hit)) continue;
            if (count == 8) return false;
            hits[count++] = hit;
        }
        return true;
    }
    Point center() const {
        Point sum{};
        for (int i = 0; i < count; ++i) {
            sum.x += hits[i].x;
            sum.z += hits[i].z;
        }
        return {sum.x / count, sum.z / count};
    }
    double angle() const {
        Point longest{};
        for (int i = 0; i < count - 1; ++i)
            for (int j = i + 1; j < count; ++j) {
                const auto segment = hits[i] - hits[j];
                if (segment.squared() > longest.squared()) longest = segment;
            }
        return longest.direction();
    }
};

// Resolve velocities at the contact including rotational motion. The original
// computes the impulse denominator separately for each car.
void respond(RacerPhysics& a, RacerPhysics& b, Point center, double angle) {
    const auto c = std::cos(angle), s = std::sin(angle);
    struct Arm {
        Point velocity;
        double factor, lever;
    };
    auto arm = [&](const RacerPhysics& p) {
        const auto offset = center - Point{p.pos_x, p.pos_z};
        const auto radius = std::sqrt(offset.squared()), theta = offset.direction();
        const auto sa = std::sin(theta), ca = std::cos(theta);
        return Arm{{p.velocity_x - p.yaw_rate * radius * sa, p.velocity_z + p.yaw_rate * radius * ca},
                   std::cos(angle - theta) / p.inertia * p.mass * radius * 2,
                   (s * sa + c * ca) * radius};
    };
    const auto first = arm(a), second = arm(b);
    auto normal = [&](Point v) { return v.x * s - v.z * c; };
    if (sign(normal(center - Point{a.pos_x, a.pos_z})) != sign(normal(first.velocity - second.velocity)))
        return;
    const auto relative = normal(second.velocity) - normal(first.velocity);
    a.impact = b.impact = std::abs(relative);
    const double total = a.mass + b.mass, restitution = a.restitution * b.restitution;
    auto apply = [&](RacerPhysics& p, Arm contact, double other_mass, double direction) {
        const double impulse = direction * (-(other_mass / total * (1 + restitution) * relative) /
                                            (contact.factor * contact.lever + 1));
        p.yaw_rate += contact.factor * impulse;
        p.velocity_x -= s * impulse;
        p.velocity_z += c * impulse;
        p.pos_x -= sign(impulse) * s * .25;
        p.pos_z += sign(impulse) * c * .25;
    };
    apply(a, first, b.mass, 1);
    apply(b, second, a.mass, -1);
}
} // namespace

// Race_FindVehiclePairContacts (0x40f050). A geometric contact can be
// separating, in which case the contact exists but no impulse is applied.
bool RacerPhysics::collide_with(RacerPhysics& other) {
    impact = contact_x = contact_z = other.impact = other.contact_x = other.contact_z = 0;
    const Point delta{pos_x - other.pos_x, pos_z - other.pos_z};
    constexpr double radius = 4;
    if (delta.squared() > (2 * radius) * (2 * radius)) return false;
    const auto a = corners(*this), b = corners(other);
    Contacts contacts;
    for (int i = 0; i < 4; ++i)
        if (!contacts.add(a[i], a[(i + 1) % 4], b)) return false;
    if (!contacts.count) return false;
    const auto center = contacts.center();
    contact_x = other.contact_x = center.x;
    contact_z = other.contact_z = center.z;
    respond(*this, other, center, contacts.angle());
    footprint_scale = other.footprint_scale = 1;
    ++pair_contacts;
    ++other.pair_contacts;
    if (impact > 0) last_impact = other.last_impact = impact;
    return true;
}
// Race_FindSegmentQuadContacts intersects scaled corners with the road's
// exposed edges. A single crossing cannot establish a wall direction.
bool RacerPhysics::collide_walls() {
    const auto quad = corners(*this, footprint_scale);
    Contacts contacts;
    constexpr double scale = .04596;
    for (const auto& edge : edges)
        if (!contacts.add({edge.x1 * scale, edge.z1 * scale}, {edge.x2 * scale, edge.z2 * scale}, quad))
            return false;
    if (contacts.count < 2) return false;
    ++wall_contacts;
    footprint_scale = 1;
    const auto offset = contacts.center() - Point{pos_x, pos_z};
    const auto theta = offset.direction(), direction = contacts.angle();
    const auto radius = std::sqrt(offset.squared());
    const auto c = std::cos(direction), s = std::sin(direction), ct = std::cos(theta), st = std::sin(theta);
    const auto vx = velocity_x - yaw_rate * radius * st, vz = velocity_z + yaw_rate * radius * ct;
    const double relative = vz * c - vx * s;
    if (sign(offset.z * c - offset.x * s) != sign(relative)) return true;
    impact = last_wall_impact = std::abs(relative);
    const auto torque = std::clamp(std::cos(direction - theta) / inertia * mass * radius, -.1, .1);
    const auto impulse = -(1 + restitution * .3) * relative / ((s * st + ct * c) * torque * radius + 1);
    yaw_rate += impulse * torque;
    velocity_x -= impulse * s;
    velocity_z += impulse * c;
    pos_x -= sign(impulse) * s * .25;
    pos_z += sign(impulse) * c * .25;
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
            mixer->play(sounds.collisions[output.sample],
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
