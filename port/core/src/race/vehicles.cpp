#include <rd/core/race/turbo.h>
#include <rd/core/race/transmission.h>
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>
#include <rd/core/math/scalar_math.hpp>

extern "C" {
#include "../../../../decomp/include/race_torque_builder.h"
}

namespace rd {
namespace {
void build_curve(const i32 (&p)[8], std::array<i16, 200>& output) {
    Race_BuildTorqueCurve(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], output.data());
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
            v.y = i32((u32(v.y) - u32(top)) * (w.tall_cars ? 3u : 1u));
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
            build_curve(rd_torque_parameters[source][gear], model.torque[gear]);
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
    setup.tall_cars = tall_cars;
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
    constexpr f64 scale = 0.04596;
    const auto& origin = track.placements.objects[start.placement];
    const auto angle = start.angle - 1.5707963267949;
    const auto heading = normalize_angle_radians(angle);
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
void RaceWorldState::update_turbo(std::size_t i, i32 action, audio::AudioEngine* mixer, TurboPhase phase) {
    auto& r = racers.at(i);
    auto& p = physics.at(i);
    const auto& driver = players.at(i);
    const auto model = driver.car_model_id;
    if (model < 0 || model >= 11) return;
    struct Context {
        RaceWorldState& world;
        std::size_t index;
        audio::AudioEngine* mixer;
    } context{*this, i, mixer};
    RdTurbo t{};
    t.context = &context;
    t.index = i32(i);
    t.split = settings.game_splitscreen;
    t.model = model;
    t.controller = driver.controller_kind;
    t.finished = r.has_quit_or_finished;
    t.active = r.turbo_active;
    t.pending = r.turbo_pending;
    t.cooldown = r.turbo_cooldown;
    t.rear = models[model].bounds[0];
    t.counter = r.turbo_counter;
    t.handle = r.turbo_voice;
    t.siren = r.siren_voice;
    t.high = r.high_throttle;
    t.elapsed = timing.elapsed;
    t.rear_x = p.rear_point[0];
    t.rear_z = p.rear_point[1];
    t.energy = r.turbo_charge;
    t.countdown = timing.countdown;
    t.speed = p.speed;
    t.force = p.engine_force;
    t.vx = p.velocity_x;
    t.vz = p.velocity_z;
    t.x = r.pos_x;
    t.y = r.pos_y;
    t.z = r.pos_z;
    t.dx = r.vel_x;
    t.dz = r.vel_z;
    t.yaw = r.yaw;
    t.pitch = r.pitch;
    t.roll = r.roll;
    t.random = [](void* ctx) { return static_cast<Context*>(ctx)->world.random_unit(); };
    t.publish = [](void* ctx, const u32* packet) {
        RaceParticle particle;
        for (int axis = 0; axis < 3; ++axis) {
            particle.position[axis] = i32(packet[1 + axis]);
            particle.velocity[axis] = i32(packet[4 + axis]);
            particle.vertex[axis] = i32(packet[15 + axis]);
            particle.rotation[axis] = i32(packet[18 + axis]);
        }
        particle.drag = packet[7];
        particle.gravity = packet[8];
        particle.texture = packet[9];
        particle.frame = packet[10];
        particle.frame_step = packet[11];
        particle.size = packet[12];
        particle.growth = packet[13];
        particle.first_frame = packet[14];
        particle.lifetime = packet[22];
        static_cast<Context*>(ctx)->world.publish_particle(particle);
    };
    t.live = [](void* ctx, u32 handle) -> int {
        auto* audio = static_cast<Context*>(ctx)->mixer;
        return audio && audio->resolve(handle);
    };
    t.spatial = [](void* ctx, int sample, int loops, int volume, int rate, int priority,
                   float x, float z) -> u32 {
        auto& c = *static_cast<Context*>(ctx);
        if (!c.mixer) return 0;
        return c.mixer->play(c.world.sounds.boost(sample),
                             {c.world.spatial_volume(x, z, volume), u32(rate), loops, priority});
    };
    t.stop = [](void* ctx, u32 handle) {
        if (auto* audio = static_cast<Context*>(ctx)->mixer) audio->stop(handle);
    };
    t.play = [](void* ctx, int sample, int volume) -> u32 {
        auto& c = *static_cast<Context*>(ctx);
        if (!c.mixer) return 0;
        const auto& rear = c.world.physics[c.index].rear_point;
        const auto level = c.world.spatial_volume(int(rear[0]), int(rear[1]), volume);
        return c.mixer->play(c.world.sounds.boost(sample), {level, 22000});
    };
    if (phase != TurboPhase::activate) {
        rd_turbo_step(&t);
        if (model == 8) rd_exhaust(&t);
    }
    if (phase != TurboPhase::advance) rd_turbo_action(&t, action);
    r.turbo_active = t.active;
    r.turbo_pending = t.pending;
    r.turbo_cooldown = t.cooldown;
    r.turbo_counter = t.counter;
    r.turbo_voice = t.handle;
    r.siren_voice = t.siren;
    r.turbo_charge = t.energy;
    p.engine_force = t.force;
    p.velocity_x = t.vx;
    p.velocity_z = t.vz;
}

// Race_UpdateVehiclePowertrain (0x442670). Torque uses the selected model,
// while AI engine sound uses the alternate RPM curve.
void RaceWorldState::update_powertrain(std::size_t index, i32 throttle, bool remap, bool boost_enabled) {
    auto& r = racers.at(index);
    auto& p = physics.at(index);
    const auto& driver = players.at(index);
    const auto& curve = models.at(driver.car_model_id).torque.at(r.gear);
    const auto tier = settings.difficulty_tier;
    if (tier < 0 || tier > 3) return;
    RdPowertrain s{};
    s.model = driver.car_model_id;
    s.gear = r.gear;
    s.tier = tier;
    s.controller = driver.controller_kind;
    s.device = driver.input_device;
    s.game_mode = settings.game_mode;
    s.boost = boost_enabled;
    s.finished = r.has_quit_or_finished;
    s.gate = r.follow_finished;
    s.count = i32(racers.size());
    s.position = r.finish_position;
    s.rank = r.current_standing_rank;
    s.adjustment = ai_stats.at(index).rank_adjustment;
    s.airborne = r.airborne;
    s.skidding = r.skidding;
    s.limited = p.traction_limited;
    s.skid_ticks = r.skid_ticks;
    s.bonus = r.torque_bonus;
    s.ticks = r.low_torque_ticks;
    s.speed = p.speed;
    s.slip = r.speed_metric;
    s.angle = r.rear_slip_angle;
    s.finish_time = r.race_time_snapshot;
    s.seconds = timing.seconds;
    s.elapsed = timing.elapsed;
    s.countdown = timing.countdown;
    s.rank_boost = r.rank_boost;
    s.last_boost = r.last_boost;
    s.force = p.engine_force;
    s.rpm = r.rpm;
    rd_powertrain(&s, curve.data(), throttle, remap);
    r.rank_boost = s.rank_boost;
    r.last_boost = s.last_boost;
    r.skid_ticks = s.skid_ticks;
    r.high_throttle = s.high;
    r.torque_bonus = s.bonus;
    r.low_torque_ticks = s.ticks;
    p.engine_force = s.force;
    r.rpm = s.rpm;
}
} // namespace rd
