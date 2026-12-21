#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
struct Point {
    double x, z;
    Point operator-(Point b) const { return {x - b.x, z - b.z}; }
    double squared() const { return x * x + z * z; }
    double direction() const { return x == 0 && z == 0 ? 0 : std::atan2(z, x); }
};
int sign(double x) { return (x > 0) - (x < 0); }

// Race_TransformFourPoints uses unscaled corners for car pairs.
std::array<Point, 4> corners(const RacerPhysics& p) {
    const auto [x0, x1, z0, z1] = p.bounds;
    std::array<Point, 4> result{{{x0, z0}, {x0, z1}, {x1, z1}, {x1, z0}}};
    const auto c = std::cos(p.angle), s = std::sin(p.angle);
    for (auto& v : result)
        v = {p.pos_x + (c * v.x - s * v.z), p.pos_z + (s * v.x + c * v.z)};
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
    std::array<Point, 8> hits{};
    int count = 0;
    Point center{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            Point hit{};
            if (!crossing(a[i], a[(i + 1) % 4], b[j], b[(j + 1) % 4], hit)) continue;
            if (count == 8) return false;
            hits[count++] = hit;
            center.x += hit.x;
            center.z += hit.z;
        }
    if (!count) return false;
    contact_x = other.contact_x = center.x /= count;
    contact_z = other.contact_z = center.z /= count;
    Point longest{};
    for (int i = 0; i < count - 1; ++i)
        for (int j = i + 1; j < count; ++j) {
            const auto segment = hits[i] - hits[j];
            if (segment.squared() > longest.squared()) longest = segment;
        }
    respond(*this, other, center, longest.direction());
    ++pair_contacts;
    ++other.pair_contacts;
    if (impact > 0) last_impact = other.last_impact = impact;
    return true;
}
} // namespace rd
