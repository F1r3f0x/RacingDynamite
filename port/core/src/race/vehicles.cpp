#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
// Eleven model curves followed by the alternate driver curves from race.c.
constexpr i32 parameters[12][3][8] = {
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 30, 50, 60, 90, 0, 199, -50},
        {0, 15, 80, 50, 131, 0, 199, -34},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 20, 50, 45, 100, 0, 199, -50},
        {0, 5, 90, 50, 135, 0, 199, -30},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 35, 50, 50, 85, 0, 199, -50},
        {0, 20, 80, 40, 122, 0, 199, -30},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 15, 60, 50, 105, 0, 199, -50},
        {0, 5, 100, 50, 130, 0, 199, -40},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 25, 50, 50, 95, 0, 199, -50},
        {0, 5, 90, 50, 131, 0, 199, -37},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 95, 50, 80, 90, 0, 199, -50},
        {0, 60, 90, 60, 129, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 80, 60, 60, 100, 0, 199, -50},
        {0, 30, 90, 60, 136, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 20, 60, 40, 100, 0, 199, -50},
        {0, 10, 100, 50, 126, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 110, 50, 85, 95, 0, 199, -50},
        {0, 60, 80, 50, 124, 0, 199, -40},
    },
    {
        {0, 10, 30, 20, 50, 0, 199, -50},
        {0, 30, 50, 50, 105, 0, 199, -50},
        {0, 5, 90, 50, 137, 0, 199, -30},
    },
    {
        {0, 10, 30, 20, 50, 0, 199, -50},
        {0, 60, 70, 80, 110, 0, 199, -50},
        {0, 50, 90, 90, 140, 0, 199, -25},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 70, 60, 50, 100, 0, 199, -50},
        {0, 30, 90, 60, 135, 0, 199, -40},
    },
};
void build_curve(const i32 (&p)[8], std::array<i16, 200>& output) {
    // The Windows polynomial rounds tangents and coefficients to float before sampling.
    const f32 tangent[] = {1.2f, f32(f64(p[5] - p[1]) / (p[4] - p[0])),
                           f32(f64(p[7] - p[3]) / (p[6] - p[2])), 0};
    for (int i = 0; i < 3; ++i) {
        const auto j = i * 2;
        const f64 width = p[j + 2] - p[j], delta = p[j + 3] - p[j + 1];
        const f64 m = tangent[i], n = tangent[i + 1];
        const f32 cubic = f32(((m + n) * width - 2 * delta) / (width * width * width));
        const f32 quadratic = f32((3 * delta - (2 * m + n) * width) / (width * width));
        for (int k = 0; k < width; ++k)
            output[p[j] + k] = static_cast<i16>(((f64(cubic) * k + quadratic) * k + m) * k + p[j + 1]);
    }
    output.back() = static_cast<i16>(p[7]);
}

bool assign_opponents(RaceWorldState& w) {
    constexpr i32 preferred[][10] = {
        {1, 3, 5, 0, 2, 6, 9, 4, 7, 8}, {6, 1, 4, 8, 7, 3, 9, 0, 5, 2}, {9, 6, 1, 3, 5, 4, 7, 0, 8, 2}};
    constexpr i32 adjustment[][11] = {{0, -8, -3, -6, -9, -6, -4, -7, -13, -7, -16},
                                      {0, -1, 3, 1, -3, -2, 5, -3, -5, 0, -5},
                                      {0, 6, 8, 7, 7, 6, 8, 5, 2, 7, 0},
                                      {0, 9, 10, 9, 10, 8, 12, 7, 7, 10, 4}};
    constexpr i32 rank[] = {8, 3, 10, 5, 4, 6, 2, 7, 9, 1, 0};
    constexpr const char* tags[] = {"COO", "BAN", "VAC", "ENF", "RED", "BUS",
                                    "MON", "BUG", "SMO", "VEG", "IGN"};
    const auto style = w.settings.difficulty_tier;
    if (style < 0 || style > 3) return false;
    const auto& choices = preferred[std::min(2, style)];
    std::array<bool, 11> reserved{};
    for (const auto& p : w.players) {
        if (p.car_model_id < 0 || p.car_model_id >= 11) return false;
        if (p.controller_kind == 0 || p.controller_kind == 2) reserved[p.car_model_id] = true;
    }
    i32 primary = 0, alternate = 5;
    for (std::size_t i = 0; i < w.players.size(); ++i) {
        auto& p = w.players[i];
        if (p.controller_kind != 1) continue;
        auto model = choices[primary++];
        while (reserved[model]) {
            if (alternate >= 10) return false;
            model = choices[alternate++];
        }
        p.car_model_id = model;
        std::copy_n(tags[model], 4, p.driver_name.begin());
        w.ai_stats[i].rank_adjustment = adjustment[style][rank[model]];
        w.ai_stats[i].tuning_params[5] = style * 0.19 + 0.4;
    }
    return true;
}

bool load_models(RaceWorldState& w, hal::IFileSystem& fs) {
    std::vector<u8> bytes;
    formats::PlcFile cars;
    if (!fs.read_file("CARS/CARS.PLC", bytes) || !formats::load_plc_file(bytes, cars) ||
        !fs.read_file("CARS/CARS.MSH", bytes))
        return false;
    auto find = [&](i32 tag) -> const formats::PlcObject* {
        for (const auto& part : cars.objects)
            if (part.model_type == tag) return &part;
        return nullptr;
    };
    for (i32 i = 0; i < 11; ++i) {
        auto& model = w.models[i];
        const auto* body = find(i * 10);
        if (!body || !formats::parse_msh_submesh(bytes, body->submesh_offset, model.body) ||
            model.body.vertices.empty())
            return false;
        i32 top = -1000;
        auto& b = model.bounds;
        b = {1000, -1000, 1000, -1000};
        for (auto v : model.body.vertices) {
            top = std::max(top, v.y);
            b = {std::min(b[0], v.x), std::max(b[1], v.x), std::min(b[2], v.z), std::max(b[3], v.z)};
        }
        for (auto& v : model.body.vertices)
            v.y = static_cast<i32>(u32(v.y) - u32(top));
        for (i32 j = 0; j < 4; ++j) {
            const auto* part = find(i * 10 + j + 1);
            auto& wheel = model.wheels[j];
            if (!part || !formats::parse_msh_submesh(bytes, part->submesh_offset, wheel.mesh) ||
                wheel.mesh.vertices.empty() ||
                2 + 3 * wheel.mesh.vertices.size() + 11 * wheel.mesh.polygons.size() > 520)
                return false;
            wheel.offset_x = static_cast<i32>(u32(part->pos_x) - u32(body->pos_x));
            wheel.offset_z = static_cast<i32>(u32(part->pos_z) - u32(body->pos_z));
            const auto widest = std::ranges::max_element(wheel.mesh.vertices, {}, [](auto& v) { return v.z; });
            wheel.tread_half_width = std::abs(widest->z);
            for (auto& v : wheel.mesh.vertices) {
                v.x = static_cast<i32>(u32(v.x) + u32(wheel.offset_x));
                v.z = static_cast<i32>(u32(v.z) + u32(wheel.offset_z));
            }
        }
        // The original tests the player at the model index, even for unused models.
        const auto source = std::size_t(i) < w.players.size() && w.players[i].controller_kind == 1 ? 11 : i;
        for (int gear = 0; gear < 3; ++gear)
            build_curve(parameters[source][gear], model.torque[gear]);
    }
    return true;
}
} // namespace

bool RaceWorldState::setup_vehicles(hal::IFileSystem& fs) {
    if (players.empty() || players.size() > 8 || track.sequence.empty()) return false;
    const auto& start = track.sequence.front().forward;
    if (std::size_t(start.placement) >= track.placements.objects.size()) return false;
    // Validate the assets and assignments before replacing the menu roster.
    RaceWorldState setup;
    setup.settings = settings;
    setup.players = players;
    setup.ai_stats.resize(players.size());
    if (!assign_opponents(setup) || !load_models(setup, fs)) return false;
    players = std::move(setup.players);
    ai_stats = std::move(setup.ai_stats);
    models = std::move(setup.models);
    racers.assign(players.size(), {});
    cameras.assign(players.size(), {});
    physics.assign(players.size(), {});
    constexpr i32 mass[] = {500, 570, 750, 570, 600, 1000, 1000, 500, 1000, 600, 500};
    constexpr f64 scale = 0.04596, turn = 6.2831853071796;
    const auto& origin = track.placements.objects[start.placement];
    const auto angle = start.angle - 1.5707963267949;
    const auto heading = angle < 0 ? angle + turn : angle;
    const auto c = std::cos(angle), s = std::sin(angle);
    const auto ch = std::cos(heading), sh = std::sin(heading);
    for (std::size_t i = 0; i < players.size(); ++i) {
        auto& r = racers[i];
        const auto slot = settings.driver_order[i];
        const auto along = -200.0 - 180.0 * (slot / 2);
        const auto across = players.size() == 1 ? 0.0 : (slot % 2 ? -60.0 : 60.0);
        if (i) {
            constexpr double scale[] = {1., .7, .4, .4};
            auto& stats = ai_stats[i];
            stats.tuning_params[0] = .9 * scale[settings.difficulty_tier];
            stats.tuning_params[1] = .8;
            stats.tuning_params[2] = .4;
            stats.tuning_params[3] = .6;
            stats.tuning_params[4] = .75;
            if (players[i].controller_kind != 1) stats.tuning_params[5] = .5;
            stats.curve_influence = 5;
            stats.slope_influence = .6;
        }
        r.pos_x = (c * along - s * across) + (25600.0 + origin.pos_x);
        r.pos_z = (s * along + c * across) + (25600.0 + origin.pos_z);
        r.pos_y = (players.size() == 1 ? 40. : 30.) - origin.pos_y;
        r.ground_y = r.pos_y;
        r.yaw = heading;
        r.gear = 1;
        r.current_standing_rank = slot;
        r.turbo_charge = 100;
        auto& p = physics[i];
        auto id = players[i].car_model_id;
        auto& model = models[id];
        p.mass = mass[id];
        p.angle = heading;
        p.pos_x = r.pos_x * scale;
        p.pos_z = r.pos_z * scale;
        p.front_length = std::abs(model.wheels[0].offset_x * scale) * 1.5;
        p.rear_length = std::abs(model.wheels[2].offset_x * scale) * 2;
        // Setup uses racer index for the initial axle points, then model ID for lengths.
        const auto front = std::abs(f64(models[i].wheels[0].offset_x));
        const auto rear = std::abs(f64(models[i].wheels[2].offset_x));
        p.front_point = {r.pos_x + ch * front, r.pos_z + sh * front};
        p.rear_point = {r.pos_x - ch * rear, r.pos_z - sh * rear};
        for (int j = 0; j < 4; ++j)
            p.bounds[j] = model.bounds[j] * 0.050556000000000004;
        auto& camera = cameras[i];
        camera.cam_height = r.pos_y + 1400.;
        camera.camera_yaw = camera.camera_yaw_desired = heading;
        camera.chase_camera_distance = 400;
        camera.cam_pos[0] = r.pos_x - 200 * ch;
        camera.cam_pos[1] = r.pos_y;
        camera.cam_pos[2] = r.pos_z - 200 * sh;
    }
    ai_random = u32(i16(i32(racers.front().pos_x)));
    return true;
}

// Race_UpdateVehicleTransitionParent (0x442ec0) advances the existing burst
// before Race_ApplyVehicleControlSink accepts a new activation.
void RaceWorldState::update_turbo(std::size_t i, i32 action) {
    constexpr int force[] = {110, 250, 125, 280, 220, 210, 370, 200, 190, 375, 380, 145};
    constexpr double recovery[] = {.55, .4, .6, .4, .45, .4, .4, .5, .55, .4, .4};
    auto& r = racers.at(i);
    auto& p = physics.at(i);
    const auto& driver = players.at(i);
    const auto model = driver.car_model_id;
    if (model < 0 || model >= 11) return;
    auto& energy = r.turbo_charge;
    if (r.turbo_active) {
        energy = std::max(0., energy - 2.5);
        if (!energy) r.turbo_active = 0;
        const float correction = float(std::max(0., (20 - p.speed) * 10000));
        if (r.turbo_active == 1) {
            p.engine_force += force[driver.controller_kind == 1 ? 11 : model] * energy + correction;
        } else if (r.turbo_active == 2) {
            p.engine_force += energy * 20000 + correction;
            p.velocity_x += std::cos(r.yaw) * energy * .01;
            p.velocity_z += std::sin(r.yaw) * energy * .01;
        }
    } else {
        // Overshoot lasts one update before the full-charge clamp.
        energy = energy < 100 ? energy + recovery[model] : 100;
    }
    if (model == 8) exhaust_particles(i);
    if (action == 2 || (action == 1 && energy >= 100 && !r.turbo_active &&
                        timing.countdown < 0 && !r.has_quit_or_finished)) {
        r.turbo_active = action;
        turbo_particles(i);
    }
}

// Race_UpdateVehiclePowertrain (0x442670). Torque uses the selected model,
// while AI engine sound uses the alternate RPM curve.
void RaceWorldState::update_powertrain(std::size_t index, i32 throttle, bool remap, bool boost_enabled) {
    constexpr double divisor[] = {1, 1.15, 1.3, 1.3};
    auto& r = racers.at(index);
    auto& p = physics.at(index);
    const auto& driver = players.at(index);
    const auto& curve = models.at(driver.car_model_id).torque.at(r.gear);
    const auto tier = settings.difficulty_tier;
    if (tier < 0 || tier > 3) return;
    auto bin = std::min(199, i32(std::abs(i32(p.speed * 3.6)) / divisor[tier]));
    if (driver.input_device == 2 && remap) throttle = throttle < 50 ? 0 : throttle * 2 - 50;
    const bool finished = r.has_quit_or_finished == 1;
    // Keep the small residual at the finish threshold that x87 retains.
    if (finished && !r.keep_driving &&
        std::fma(i32(racers.size()) - r.finish_position, 0.4, r.race_time_snapshot - timing.seconds) < 0)
        throttle = 0;
    if (r.rear_slip_angle > 1.5707963267949 && r.rear_slip_angle < 4.7123889803847 && r.speed_metric > 2 &&
        throttle > 0) {
        r.skid_ticks = 10;
        bin = 0;
    }
    const auto torque = curve[bin];
    if (torque <= 3) {
        if (++r.low_torque_ticks >= r.torque_bonus * 8 + 15) {
            ++r.torque_bonus;
            r.low_torque_ticks = 0;
        }
    } else if (r.torque_bonus > 0) {
        r.torque_bonus /= 2;
    }
    if (boost_enabled) {
        if (driver.controller_kind != 0 || settings.game_mode == 2) {
            r.rank_boost = 0;
        } else if (r.last_boost + 182 < timing.elapsed) {
            r.rank_boost = (r.current_standing_rank - 1) * 1.5;
            r.last_boost = timing.elapsed;
        }
    }
    const double base = ai_stats.at(index).rank_adjustment + (torque + r.torque_bonus);
    const double force =
        p.speed > 0 && r.gear == 0 ? -25000. : (base + r.rank_boost) * 1000 * (throttle * 0.01);
    r.high_throttle = throttle > 50;
    if (timing.countdown < 0) p.engine_force += (force - p.engine_force) * 0.2;
    if (!throttle) p.engine_force = -p.speed * 500;
    if (p.traction_limited && !r.airborne) r.skid_ticks = 30;

    const bool ai = driver.controller_kind == 1;
    const double ratio = double(bin) / parameters[ai ? 11 : driver.car_model_id][r.gear][4];
    auto blend = [&](double target) { r.rpm += (target - r.rpm) * (1.0 / 6); };
    if (ratio <= 1.5) {
        if (ai ? (r.airborne == 1 && throttle > 80) : (r.airborne == 1 || timing.countdown != -1))
            blend(std::abs(throttle));
        else
            r.rpm = ratio * 66;
    }
    if (r.skidding && r.speed_metric < 60) blend(100);
    if (!ai && finished) blend(0);
}
} // namespace rd
