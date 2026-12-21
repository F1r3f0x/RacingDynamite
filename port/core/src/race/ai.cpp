#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
constexpr int order[] = {1, 2, 3, 6, 4, 0, 5};
constexpr int offsets[] = {1, 2, 3, 4, 6, 8};
struct Decision {
    int section, probability, mode;
};
struct Limit {
    int section, speed;
};
constexpr Decision decisions[7][4] = {
    {{50, 50, 0}, {90, 50, 0}, {2, 50, 0}, {2, 50, 0}},
    {{10, 60, 0}, {130, 40, 0}, {2, 50, 0}, {2, 50, 0}},
    {{5, 50, 0}, {90, 50, 0}, {2, 50, 0}, {2, 50, 0}},
    {{50, 40, 0}, {2, 50, 0}, {2, 50, 0}, {2, 50, 0}},
    {{5, 100, 0}, {33, 50, 0}, {110, 50, 0}, {2, 50, 0}},
    {{10, 60, 0}, {190, 0, 1}, {2, 50, 0}, {2, 50, 0}},
    {{15, 35, 0}, {55, 45, 0}, {2, 50, 0}, {2, 50, 0}},
};
constexpr Limit limits[7][8] = {
    {{-84, 500}, {-118, 500}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}},
    {{104, 500}, {140, 110}, {142, 90}, {144, 90}, {146, 90}, {148, 110}, {-999, 0}, {-999, 0}},
    {{78, 500}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}},
    {{-180, 500}, {174, 500}, {90, 110}, {92, 80}, {94, 80}, {-999, 0}, {-999, 0}, {-999, 0}},
    {{48, 120}, {50, 90}, {-52, 90}, {-54, 130}, {-78, 500}, {-186, 500}, {100, 110}, {106, 110}},
    {{100, 500}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}},
    {{154, 100}, {192, 500}, {114, 100}, {116, 110}, {-999, 0}, {-999, 0}, {-999, 0}, {-999, 0}},
};
double wrap(double a) {
    while (a < -3.141596)
        a += 6.283192;
    while (a >= 3.141596)
        a -= 6.283192;
    return a;
}

using Row = std::array<SplineNode, 2>;
using Kind = SplineNode::Kind;
double edge_distance(const Row& row, const SplineNode& node, bool end, const RacerState& car) {
    const auto& side = row[end ? node.split == 2 : node.split == 1];
    const auto& source = (node.split == 1 || node.split == 2) && side.kind == Kind::road ? side : node;
    const auto& pt = end ? source.end : source.start;
    return std::hypot(pt[0] - car.pos_x, pt[2] - car.pos_z);
}

// Try the farthest midpoint first. Every intervening gate must straddle the ray.
struct Sight {
    int best = 5, side = 0;
    double aim = 0;
};
Sight sightline(const SplineNode* const* look, const RacerState& car) {
    Sight s;
    for (; s.best >= 0; --s.best) {
        const auto& target = *look[s.best];
        auto midpoint = [&](int axis) {
            return target.start[axis] + (target.end[axis] - target.start[axis]) / 2;
        };
        double x = midpoint(0), z = midpoint(2);
        s.aim = std::atan2(z - car.pos_z, x - car.pos_x);
        if (!s.best) break;
        bool blocked = false;
        for (int k = 0; k <= s.best; ++k) {
            const auto& gate = look[k]->inset;
            double a = wrap(std::atan2(z - gate[1], x - gate[0]) - s.aim);
            double b = wrap(std::atan2(z - gate[3], x - gate[2]) - s.aim);
            if (a * b >= 0) {
                s.side = a < 0 ? 1 : -1;
                blocked = true;
                break;
            }
        }
        if (!blocked) break;
    }
    return s;
}
} // namespace

// Race_UpdateAiController (0x4134e0)
bool RaceWorldState::decide_ai(std::size_t i) {
    const int id = track.index, tier = settings.difficulty_tier, n = int(track.splines.size());
    if (id < 0 || id >= 7 || tier < 0 || tier > 3 || !n || track.sequence.size() != track.splines.size() ||
        i >= racers.size() || physics.size() != racers.size() || players.size() != racers.size() ||
        ai_stats.size() != racers.size())
        return false;
    const auto& r = racers[i];
    const auto& p = physics[i];
    auto& a = ai_stats[i];
    const auto& t = a.tuning_params;
    int section = r.road_section_index;
    if (section >= n) {
        section = a.prev_section_index;
        if (id == 0 && section >= 81 && section <= 93) section = 94;
    }
    if (section <= -n || section >= n) return false;
    int sec = std::abs(section), rail = section < 0;
    const auto& row = track.splines[sec];
    const auto& road = track.sequence[sec];
    int split = row[1].split;
    if (row[1].kind == Kind::road && (split == 1 || split == 2)) {
        if (!a.decision_point_mode && road.forward.placement == road.alternate.placement)
            rail = split == 1 ? a.segment_lateral_progress < 0 : a.segment_lateral_progress > 0;
        else
            rail = a.selected_fork_rail;
    }
    for (int j = 0; j < 4; ++j) {
        auto d = decisions[order[id]][j];
        if (d.section != sec) continue;
        // Only probability uses the remapped track number.
        a.decision_point_mode = decisions[id][j].mode;
        ai_random = ai_random * 214013u + 2531011u;
        a.fork_random_roll = ((ai_random >> 16) & 32767) / 32768.;
        a.selected_fork_rail =
            d.probability == 100 || d.probability * (t[4] * .7 + .3) * a.fork_random_roll * .01 > .125;
        break;
    }
    const auto* cur = row[rail].kind == Kind::road ? &row[rail] : track.find_spline(sec, rail, 1);
    if (!cur) return false;
    const SplineNode* look[6];
    for (int k = 0; k < 6; ++k) {
        int target = (sec + offsets[k]) % n;
        if (target >= n - 3) target = n - 1;
        look[k] = track.find_spline(target, row[1].kind == Kind::missing ? a.selected_fork_rail : rail, 1);
        if (!look[k]) return false;
    }
    auto distance = [&](bool end) {
        return edge_distance(row, *cur, end, r) +
               edge_distance(track.splines[(sec + 1) % n], *look[0], end, r);
    };
    double left = distance(false), right = distance(true);
    double progress = left && right ? (left < right ? -right / left : left / right) : 1.;
    a.segment_lateral_progress = progress;
    auto [best, side, aim] = sightline(look, r);
    int offset = offsets[best];
    a.sight_lookahead = offset;
    constexpr double grip[] = {4.5, 4, 4.5, 4.5, 3.5, 3.5, 3.5, 4.5, 4.5, .01};
    double penalty = std::max(0., (8 - grip[cur->tag % 10]) * .125);
    int steps = std::min(5, best + 1);
    double weight = (a.curve_influence * .4 + .6) / steps, sum = 0;
    for (int k = 0; k < steps; ++k) {
        double d = wrap(double(look[k]->heading[1]) - look[k + 1]->heading[1]);
        sum += d * d * weight * 1.6;
    }
    double curvature = 1 + (.8 + penalty) * sum;
    const auto& far = track.splines[(sec + offset) % n];
    const auto& downhill = far[rail].kind == Kind::road ? far[rail] : far[0];
    double slope = std::sqrt(
        std::max(1., 1. + (cur->start[1] - downhill.start[1]) / (offset * 40.) * a.slope_influence * 1.1));
    // Follow the x87 stack at 0x413e3e. The speed target remains in ST(0)
    // while slope and curvature scale the baseline pedal request.
    double target = t[3] * 60 + 120;
    double request =
        ((t[0] + 1) * .5 + .3) * slope / (t[2] / (best * 3 + 6) * 6 + 1) / ((curvature - 1) * .4 + 1);
    double accel = std::max(0., target - r.speed_metric) / target * t[3] * 1.5;
    double throttle = std::min(100., (request * (1 + accel) + accel * .25) * 100);
    int limit = -1, brake = 0;
    for (auto l : limits[order[id]])
        if (l.section == (section & ~1)) limit = l.speed;
    if (limit == 500)
        throttle = 100;
    else if (limit != -1 && limit / 3.6 < p.speed)
        brake = std::clamp(int((r.speed_metric - limit) * .5), 0, 50);

    const int model = players[i].car_model_id;
    constexpr double scale[] = {1, .9, .8, .75};
    double drift = wrap(r.motion_heading - r.yaw);
    double heading = std::abs(drift) < .785399 ? wrap(drift * .15 + r.yaw) : r.yaw;
    double steer = std::clamp(((curvature - 1) * .25 + 1) * wrap(aim - heading) * 75 *
                                  (model == 5 || model == 8 ? 1.2 : 1) * scale[tier],
                              -100., 100.);
    double range = t[5] * 800, nearest = range;
    auto other = i;
    for (std::size_t j = 0; j < racers.size(); ++j) {
        if (j == i) continue;
        double dist = std::hypot(racers[j].pos_x - r.pos_x, racers[j].pos_z - r.pos_z);
        if (dist < nearest) {
            nearest = dist;
            other = j;
        }
    }
    if (other != i) {
        const auto& rear = physics[other].rear_point;
        double angle =
            wrap(std::atan2(rear[1] - p.front_point[1], rear[0] - p.front_point[0]) - heading + 1.570798);
        if (angle > 1.270798 && angle < 1.870798) {
            angle -= 1.570798;
            angle = angle * -3 + (angle <= 0 ? -1.570798 : 1.570798);
            double pass = std::clamp((range - nearest) * (angle * -40) / range, -100., 100.);
            double pos = ai_stats[other].segment_lateral_progress;
            if ((pos < -1.9 && pass > 0) || (pos >= 1.9 && pass < 0)) pass = -pass;
            steer += (pass - steer) / curvature;
        }
    }
    if (side && best > 2 && curvature < 2 &&
        std::abs(wrap(double(look[0]->heading[1]) - cur->heading[1])) < .3)
        steer += ((curvature - 1) * (-side * 50) - steer) / (progress < 0 ? 2.5 : progress * (-side * 2.5));
    if (r.transform_timer && r.transform_timer < 32.4 - tier * 9) steer = -steer;
    bool zone = (id == 1 && sec > 84 && sec < 95 && progress <= 0) ||
                (id == 4 && section > 61 && section < 65) || (id == 5 && sec >= 146 && sec <= 148);
    auto& ticks = a.stuck_recovery_ticks;
    if (std::abs(wrap(cur->heading[1] - heading)) >= 1.4 || (p.speed < 6.944444444444445 && !r.airborne) ||
        (ticks >= 43.2 && zone))
        ticks += int(racers.size());
    else
        ticks = 0;
    if (ticks >= 151.2) ticks = 0;
    if (ticks >= 43.2 && ticks < 97.2) {
        if (ticks < 54)
            steer = 0;
        else if (zone)
            steer = -100;
        else
            steer = steer <= 0 ? std::min(steer, -70.) : std::max(steer, 70.);
        a.controls = {0, int(std::min(100., throttle * 1.5)), int(-steer), 0};
    } else {
        if ((ticks >= 97.2 && ticks < 108) || r.airborne) steer = 0;
        bool action = r.turbo_charge == 100 && !r.airborne && !brake &&
                      ((limit == 500 && tier == 0) ||
                       (t[4] * .13 + 1.07 >= curvature && offset > 3 && std::abs(steer) < t[4] * 5 + 3));
        if ((id == 4 && sec > 40 && sec < 54) ||
            (id == 0 && ((section >= -161 && section <= -157) || (section >= 91 && section <= 101))))
            action = false;
        a.controls = {brake ? 0 : int(throttle), brake, int(steer), action};
    }
    a.smoothed_steering = steer;
    a.prev_section_index = sec;
    a.last_throttle = int(throttle);
    return true;
}
} // namespace rd
