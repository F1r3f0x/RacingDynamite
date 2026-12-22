#include <rd/core/hal/remote_motion.h>
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>
#include <rd/core/math/scalar_math.hpp>
#include <rd/core/foundation/random.hpp>

namespace rd {
namespace {
// The outer contacts select wall tests even when suspension uses the inner rays.
void contact(RacerState& r, RacerPhysics& p, const VehicleModel& model, int id, int tier, bool ai,
             const std::array<WheelSurface, 4>& outer, const std::array<WheelSurface, 4>& wheels) {
    constexpr double material[] = {4.5, 4, 4.5, 4.5, 3.5, 3.5, 3.5, 4.5, 4.5, 0.01};
    constexpr double grip[] = {1.3, 1., 1.3, 1.1, 1.1, 1.2, 1.01, 1.2, 1.5, 1., 1.45};
    constexpr double style[] = {1., 1.15, 1.3, 1.3};
    p.footprint_scale = 1 + r.speed_metric * 0.004545454545454545;
    p.check_wall = false;
    for (const auto& wheel : outer) {
        const int m = wheel.hit.material;
        const bool supported = 20 - wheel.height > r.pos_y;
        if (m >= 10 && m < 20)
            p.raised_terrain = true;
        else if (m >= 0 && m < 10 && supported)
            p.raised_terrain = false;
        if (m == 80 || m == 90 || m == 91 || (supported && (m == 81 || m == 92 || m == 93)) ||
            (!p.raised_terrain && (m == 110 || m == 120 || m == 121 || m == 130 || m == 131 || m == 140 ||
                                   m == 141 || (m == 111 && supported))))
            p.check_wall = true;
    }
    if (p.half_footprint) {
        const bool supported = 20 - outer.back().height > r.pos_y;
        for (const auto& wheel : wheels) {
            const int m = wheel.hit.material;
            if (m >= 10 && m < 20)
                p.raised_terrain = true;
            else if (m >= 0 && m < 10 && supported)
                p.raised_terrain = false;
        }
    }
    double sum = 0;
    bool valid = true;
    for (int i : {3, 2, 0, 1}) {
        const auto m = wheels[i].hit.material;
        if (m < 0 || m >= 30) {
            valid = false;
            break;
        }
        sum += material[m % 10];
    }
    if (valid) {
        r.grip = sum * .25;
        if (ai) {
            constexpr int rank[] = {8, 3, 10, 5, 4, 6, 2, 7, 9, 1, 0};
            constexpr double resistance[][11] = {
                {1.4, 1.37, 1.4, 1.4, 1.33, 1.37, 1.33, 1.29, 1.29, 1.24, 1.24},
                {1.55, 1.5, 1.55, 1.55, 1.45, 1.5, 1.45, 1.4, 1.4, 1.3, 1.3},
                {1.7, 1.65, 1.7, 1.7, 1.6, 1.65, 1.6, 1.55, 1.55, 1.45, 1.45}};
            p.traction_coefficient = r.grip * 1.3;
            p.resistance_coefficient = resistance[std::min(tier, 2)][rank[id]] * r.grip * 1.3;
        } else {
            p.traction_coefficient = r.grip * grip[id];
            p.resistance_coefficient = p.traction_coefficient * style[tier];
        }
    }
    std::array<double, 4> heights{};
    int misses = 0;
    for (int j = 0; j < 4; ++j) {
        const auto& wheel = wheels[j];
        if (wheel.hit.material < 0 || wheel.hit.material >= 80 ||
            std::trunc(std::abs(r.ground_y + wheel.height)) >= r.speed_metric * .5 + 100) {
            heights[j] = r.vel_y - r.ground_y;
            ++misses;
        } else
            heights[j] = wheel.height;
    }
    if (misses == 4) {
        for (int j = 0; j < 4; ++j) heights[j] = wheels[j].height;
    }
    const auto [a, b, c, d] = heights;
    r.ground_y = -(a + b + c + d) * .25;
    if (r.airborne || r.spin_ticks) return;
    const auto& bounds = model.bounds;
    // The Windows tick uses the speed-scaled wheelbase for longitudinal
    // tilt, but the lateral denominator keeps the original track width.
    const auto scale = 1.1 * (p.half_footprint ? .5 : 1.);
    auto tilt = [&](double old, double diff, double span, double factor) {
        if (!span) return old;
        const auto target = std::asin(std::clamp(diff * .5 / (std::abs(span) * scale), -.95, .95) * factor);
        return std::clamp(target, old - .1, old + .1);
    };
    r.roll = tilt(r.roll, (c + d) - (a + b), (bounds[0] - bounds[1]) * p.footprint_scale, 1.);
    r.pitch = tilt(r.pitch, (a + d) - (b + c), bounds[2] - bounds[3], -.6);
}

void advance(RacerState& r, RacerPhysics& p, double front_length, double rear_length, bool remote) {
    constexpr double turn = 6.2831853071796;
    r.yaw = normalize_angle_radians(p.angle);
    r.vel_x = p.pos_x * 21.76 - r.pos_x;
    r.vel_z = p.pos_z * 21.76 - r.pos_z;
    r.pos_x = p.pos_x * 21.76;
    r.pos_z = p.pos_z * 21.76;
    r.motion_heading = r.vel_x || r.vel_z ? std::atan2(r.vel_z, r.vel_x) : 0.;
    r.speed_metric = std::abs(p.speed * 3.6);
    const auto rear = p.rear_point, front = p.front_point;
    const double dx = std::cos(r.yaw), dz = std::sin(r.yaw);
    p.rear_point = {r.pos_x - rear_length * dx, r.pos_z - rear_length * dz};
    p.front_point = {r.pos_x + front_length * dx, r.pos_z + front_length * dz};
    for (int axis = 0; axis < 2; ++axis)
        p.axle_delta[axis] = ((p.rear_point[axis] - rear[axis]) + (p.front_point[axis] - front[axis])) * .5;
    auto slip = [&](const auto& now, const auto& previous, double wheel_heading) {
        const auto vx = now[0] - previous[0], vz = now[1] - previous[1];
        const auto heading = vx || vz ? std::atan2(vz, vx) : 0.;
        return wrap_range(heading - wheel_heading, turn);
    };
    if (!remote) {
        r.rear_slip_angle = slip(p.rear_point, rear, r.yaw);
        p.front_slip_angle = slip(p.front_point, front, p.smoothed_steering + r.yaw);
    }
    if (r.skid_ticks > 0) --r.skid_ticks;
}
} // namespace

// Race_ClampBodyAcceleration projects the preceding two displacements onto
// the car axes. Model 7 uses these angles to bend its attachment at placement.
void RacerState::damp_body() {
    const auto dx = std::clamp(vel_x - previous_dx, -.5, .5);
    const auto dz = std::clamp(vel_z - previous_dz, -.5, .5);
    previous_dx = vel_x;
    previous_dz = vel_z;
    const auto angle = 6.2831853071796 - yaw;
    const auto c = std::cos(angle), s = std::sin(angle);
    lateral_lean = std::clamp((lateral_lean + (c * dz + s * dx) * -3) * .97, -35., 35.);
    longitudinal_lean = std::clamp((longitudinal_lean + (s * dz - c * dx) * 3) * .97, -20., 20.);
}

// Race_UpdateVehicleVisualEffects runs after object placement.
void RacerState::ease_body_angles() {
    constexpr auto degrees = 57.295779513082195;
    if (spin_ticks) {
        body_pitch = pitch * degrees * 10;
        body_roll = roll * degrees * 10;
        return;
    }
    body_pitch += ((pitch * degrees + lateral_lean) * 10 - body_pitch) * .25;
    auto delta = std::fmod((roll * degrees + longitudinal_lean) * 10 - body_roll, 3600.);
    if (delta > 1800) delta -= 3600;
    if (delta < -1800) delta += 3600;
    body_roll += delta * .25;
}

// Race_IntegrateVerticalBody (0x423aa0). Positive vertical velocity points
// down. A body exactly at ride height only lands once it crosses the floor.
f64 RacerState::integrate_vertical(f64 previous_ground) {
    double delta = previous_ground - ground_y;
    if (std::abs(speed_metric) < 50 && std::abs(delta) > 4) delta = 0;
    if (std::abs(speed_metric * .05) < delta) delta = 0;
    vel_y += .2;
    pos_y -= vel_y;
    const auto floor = ground_y + 5;
    if (pos_y >= floor) return delta;
    pos_y = floor;
    if (!airborne) {
        vel_y = delta;
    } else if (airborne == 1) {
        vel_y = std::max(-15., vel_y * (vel_y > 8 ? -.2 : .5));
        airborne = 0;
        landing_impact = 1;
    }
    return delta;
}

// Race_StepPhysicsFrame checks the previous landing before integrating
// the new height. The first tick of the counter has its own contact sample.
void RaceWorldState::step_landing_contact(std::size_t index, audio::AudioEngine* mixer) {
    auto& r = racers[index];
    if (r.landing_impact == 1)
        play_collision(mixer, index, 9, int(std::min(65536., std::abs(r.vel_y * 8192) + 4096)));
    if (r.landing_impact > 0 && ++r.landing_impact > 4) r.landing_impact = 0;
}

int RaceWorldState::step_vertical(std::size_t index, double previous_ground) {
    auto& r = racers[index];
    const bool falling = r.airborne == 1;
    const double slope = r.integrate_vertical(previous_ground);
    if (!falling || r.airborne) return 0;
    const int m = wheel_surfaces[index][0].hit.material;
    const bool raised = physics[index].raised_terrain;
    // Both tests run on the same landing. Material 130 belongs to both ranges.
    if (m == 100 || (raised && ((m >= 110 && m <= 130) || (m >= 20 && m < 30))) || slope < -35)
        begin_wreck(index);
    if (m == 101 || (raised && ((m >= 130 && m <= 150) || (m >= 30 && m < 40))))
        begin_wreck(index, RaceParticle::Kind::water);
    return int(std::min(65536., std::abs(r.vel_y * 64) + 4096));
}

DriverControls RaceWorldState::joystick_controls(std::size_t i, input::InputState& keys) {
    auto& r = racers.at(i);
    const auto& player = players.at(i);
    const std::array<i32, 2> modes{players[0].input_device,
                                   players.size() > 1 ? players[1].input_device : 0};
    const auto axes = keys.controls(modes, u32(i), player.auto_accelerate == 1, r.crushed_ticks > 0,
                                    settings.difficulty_tier == 3);
    // Shared buttons retain the previous action when both players use sticks
    // unless both have moved their actions to the vertical axis.
    const bool actions = settings.game_splitscreen
                             ? i < 2 && ((!modes[0] != !modes[1]) || (modes[0] == 3 && modes[1] == 3))
                             : i == 0;
    if (actions) {
        const bool vertical = player.input_device == 3;
        const bool turbo = vertical ? axes.stick.y < -50 : (axes.stick.buttons & 1);
        if (!vertical || axes.stick.y != 50)
            r.rear_view = vertical ? axes.stick.y > 50 : (axes.stick.buttons & 2);
        const bool early = !r.previous_action && !r.turbo_active && r.race_time_snapshot < .25;
        r.previous_action = turbo && !r.in_wreck() ? (early ? 2 : 1) : 0;
    }
    if (player.input_device == 2 && !player.gearbox_or_status) r.gear = keys.shift_manual(r.gear);
    return {axes.throttle, axes.brake, axes.steer, r.previous_action};
}

void RaceWorldState::apply_controls(std::size_t i, DriverControls controls, input::InputState& keys) {
    auto& r = racers.at(i);
    auto& p = physics.at(i);
    const auto& player = players.at(i);
    auto held = [&](int k) { return keys.key(player.key_bindings[k]).held; };
    const bool ai = player.controller_kind == 1;
    const bool joystick = !ai && player.input_device;
    if (joystick) {
        controls = joystick_controls(i, keys);
    } else if (!ai) {
        r.rear_view = held(7);
        controls.action = held(6) && !r.in_wreck();
        if (controls.action && !r.previous_action && !r.turbo_active && r.race_time_snapshot < .25)
            controls.action = 2;
        r.previous_action = controls.action;
        controls.steering = held(1) ? 100 : held(0) ? -100 : 0;
        controls.brake = held(3) ? 100 : 0;
        controls.throttle = held(2) || (player.auto_accelerate == 1 && !controls.brake) ? 100 : 0;
    }
    const auto [throttle, brake, steering, action] = controls;
    const bool automatic = player.gearbox_or_status != 0;
    const bool forward = r.rear_slip_angle < 1.5707963267949 || r.rear_slip_angle > 4.7123889803847;
    auto select_gear = [&] {
        if (r.gear && player.gearbox_or_status == 1) {
            // Race_SelectAutomaticGear always reads model zero's curves.
            const auto bin = std::min(199, i32(std::abs(p.speed * 3.6)));
            const auto& curves = models[0].torque;
            const auto selected = forward && curves[1][bin] <= curves[2][bin] ? 2 : 1;
            if (selected == r.gear)
                r.shift_counter = 0;
            else if (++r.shift_counter > 30)
                r.gear = selected;
        }
    };
    if (ai || joystick) select_gear();
    update_powertrain(i, r.gear > 0 ? throttle : -(automatic ? brake : throttle), r.gear > 0);
    update_turbo(i, action);
    const bool braking = brake && (!automatic || (forward && p.speed > 2));
    p.drift_mode = braking || timing.countdown > -1;
    if (braking && p.speed > 2) r.skid_ticks = 10;
    if (automatic) {
        if (brake && !braking) r.gear = 0;
        if (throttle && !r.gear) r.gear = 1;
        if (!ai && !joystick) select_gear();
    } else if (!joystick) {
        for (int k : {4, 5}) {
            if (held(k) && r.shift_latch != player.key_bindings[k]) {
                r.shift_latch = player.key_bindings[k];
                r.gear = std::clamp(r.gear + (k == 4 ? 1 : -1), 0, 2);
            }
        }
        if (!held(4) && !held(5)) r.shift_latch = 0;
    }

    // Race_UpdateCameraSmoothing writes the steering angle used by the integrator.
    constexpr double threshold[] = {20, 40, 40, 40, 40, 130, 40, 40, 130, 40, 40};
    constexpr double scale[] = {90, 90, 90, 80, 80, 205, 90, 80, 205, 80, 80};
    constexpr double divisor[] = {14, 6, 16, 11, 9, 7, 10, 8, 9, 5, 5};
    const auto id = player.car_model_id;
    r.wheel_angle += (.4 * steering - r.wheel_angle) * .1;
    const auto factor =
        .3 + std::max(0., (ai ? 40. : threshold[id]) - r.speed_metric) / (ai ? 90. : scale[id]);
    const auto target = steering * .01 * (5. / r.grip) * factor;
    if (ai)
        p.smoothed_steering = target;
    else
        p.smoothed_steering += (target - p.smoothed_steering) / (divisor[id] * (target == 0 ? .5 : 1.));
}

// Random_GetUnitFloat uses the low 14 bits of the CRT result.
double RaceWorldState::random_unit() {
    return random_unit_float(ai_random);
}

void RaceWorldState::apply_terrain(std::size_t index, int event, bool remote) {
    auto& r = racers[index];
    if (event == 300 || event == 304) {
        begin_wreck(index, event == 304 ? RaceParticle::Kind::tumble : RaceParticle::Kind::wreck);
        return;
    }
    if (r.spin_ticks) {
        r.roll = std::fmod(++r.spin_ticks * .078, 6.2831853071796);
        if (r.spin_ticks > 80) {
            r.body_pitch = r.pitch * 57.295779513082195 * 10;
            r.roll = r.body_roll = 0;
            r.spin_ticks = 0;
        }
    }
    if (event == 1 && !r.airborne && !r.spin_ticks) {
        r.spin_ticks = 1;
        if (!remote) r.vel_y = std::max(-10., r.vel_y - 8);
        RaceParticle part;
        part.kind = RaceParticle::Kind::debris;
        part.position = {i32(r.pos_x * 1024), i32(r.pos_y * 1024), i32(r.pos_z * 1024)};
        part.velocity = {i32((random_unit() * 4 - 2) * 1024), i32((random_unit() * 3 + 3) * 1024),
                         i32((random_unit() * 4 - 2) * 1024)};
        part.gravity = -460;
        for (auto& spin : part.spin) spin = i32((random_unit() * 100 - 50) * 1024);
        part.texture = 5;
        part.lifetime = 30;
        publish_particle(part);
    }
    if (event == 2 && !r.airborne && (remote ? r.pos_y - r.ground_y : std::abs(r.pos_y - r.ground_y)) < 50) {
        if (!remote) {
            r.vel_y = std::max(-10., r.vel_y + random_unit() * -3 - 4.5);
            physics[index].yaw_rate += random_unit() * -1.5 - 2.5;
            r.airborne = 1;
        }
        if (!bounce_cooldown) {
            r.bounce_sound = true;
            bounce_cooldown = 15;
        }
    }
    if (bounce_cooldown) --bounce_cooldown;
    if (event == 3 && !r.crushed_ticks) r.crushed_ticks = 1;
    update_crush(index);
}

// The first pass has already supplied lap and section information.
bool RaceWorldState::update_contact(const gfx::LisaSystem& lisa, std::size_t index) {
    auto& p = physics[index];
    const auto& driver = players[index];
    const auto outer = wheel_surfaces[index];
    p.half_footprint = std::ranges::any_of(outer, [](const auto& w) { return w.hit.material > 19; });
    if (p.half_footprint && !sample_wheels(lisa, index, true)) return false;
    const auto model = driver.car_model_id;
    contact(racers[index], p, models.at(model), model, settings.difficulty_tier,
            driver.controller_kind == 1, outer, wheel_surfaces[index]);
    return true;
}

bool RaceWorldState::step_drivers(gfx::LisaSystem& lisa, input::InputState& keys,
                                  audio::AudioEngine* mixer) {
    const bool networked = settings.multiplayer_mode == 3 || settings.multiplayer_mode == 4;
    auto remote = [&](std::size_t i) {
        const auto kind = players[i].controller_kind;
        return (kind == 2 && i != 0) || (kind == 1 && settings.multiplayer_mode == 4);
    };
    // Race_UpdateRacerMidpoint snapshots the preceding axle displacements once per frame.
    for (auto& p : physics) p.midpoint_velocity = p.axle_delta;
    timing.physics_accumulator += timing.delta;
    while (timing.physics_accumulator > .5) {
        timing.physics_accumulator -= .5;
        ++timing.physics_steps;
        for (std::size_t i = 0; i < racers.size(); ++i) {
            if (racers[i].in_wreck() || racers[i].reset_to_road) continue;
            if (!sample_wheels(lisa, i)) {
                load_error = "wheel surface query";
                return false;
            }
            update_lap(i, timing.seconds);
            auto& r = racers[i];
            if (r.has_quit_or_finished) continue;
            auto& p = physics[i];
            if (remote(i)) {
                r.ground_y = 0;
                for (const auto& wheel : wheel_surfaces[i]) r.ground_y -= wheel.height;
                r.ground_y *= .25;
                const int event = r.start_signal;
                if (event >= -3 && event < 0) {
                    using Kind = RaceParticle::Kind;
                    begin_wreck(i, event == -1 ? Kind::wreck : event == -2 ? Kind::water : Kind::tumble);
                    continue;
                }
                apply_terrain(i, event, true);
                step_landing_contact(i, mixer);
                p.pitch = r.roll;
                p.roll = r.pitch;
                RdRemoteMotion motion{p.pos_x, p.pos_z, p.velocity_x, p.velocity_z, r.pos_y,
                                      r.ground_y, r.airborne, r.landing_impact, r.tracking_gate};
                rd_remote_motion(&motion);
                p.pos_x = motion.x;
                p.pos_z = motion.z;
                r.airborne = r.pos_y > r.ground_y + 30 ? 1 : motion.airborne;
                r.landing_impact = motion.impact;
                continue;
            }
            const bool was_half = p.half_footprint;
            const auto previous_ground = r.ground_y;
            if (check_wreck(i)) {
                if (networked) r.start_signal = -1;
                continue;
            }
            if (!update_contact(lisa, i)) {
                load_error = "inner wheel surface query";
                return false;
            }
            const int event = terrain_event(lisa, i);
            if (event < 0) {
                load_error = "invalid terrain trigger";
                return false;
            }
            // Windows repeats the all-miss check after sampling the inner
            // footprint, without advancing the outer off-road counter twice.
            const bool missed = p.half_footprint && std::ranges::all_of(
                wheel_surfaces[i], [](const auto& wheel) { return wheel.hit.material < 0; });
            apply_terrain(i, missed ? 300 : event);
            if (networked) {
                if (r.in_wreck()) r.start_signal = r.rolling ? -3 : r.submerged ? -2 : -1;
                else if (event > 0 && event <= 3) r.start_signal = event;
            }
            if (r.in_wreck()) continue;
            step_landing_contact(i, mixer);
            p.pitch = r.roll;
            p.roll = r.pitch;
            if (timing.countdown < 0) p.integrate(r.airborne != 0, r.grip > .4 ? 1. : 4.);
            const int volume = step_vertical(i, was_half == p.half_footprint ? previous_ground : r.ground_y);
            if (volume) play_collision(mixer, i, 3, volume);
            r.damp_body();
            if (r.pos_y > r.ground_y + 30) r.airborne = 1;
        }
        update_standings(replay.opponent_pose());
        if (settings.game_mode == 3) {
            int victim = update_elimination();
            if (victim >= 0) {
                begin_wreck(victim);
                auto& car = scene.vehicles[victim];
                auto remove = [&](auto& part) {
                    if (lisa.remove_object_from_cell(part)) return true;
                    load_error = "eliminated car removal";
                    return false;
                };
                if (!remove(car.body) || !remove(car.shadow) || !remove(car.projection)) return false;
                for (auto& wheel : car.wheels)
                    if (!remove(wheel)) return false;
            }
        }
        for (auto& r : racers) r.tracking_gate = 0;
        // Each second substep applies cached controls to all computer drivers.
        // Only the driver at the rotating cursor samples a new racing line.
        auto dispatch_ai = [&](std::size_t i) {
            if (racers[i].in_wreck() || racers[i].reset_to_road ||
                remote(i) || players[i].controller_kind != 1 || timing.physics_steps % 2 ||
                racers[i].has_quit_or_finished)
                return true;
            if ((timing.countdown < 0 || timing.countdown > 170) &&
                (timing.physics_steps / 2) % racers.size() == i && !decide_ai(i)) {
                load_error = "AI spline lookup";
                return false;
            }
            apply_controls(i, ai_stats[i].controls, keys);
            return true;
        };
        if (timing.countdown >= 0) {
            for (std::size_t i = 0; i < racers.size(); ++i)
                if (!dispatch_ai(i)) return false;
            continue;
        }
        collide_cars(mixer);
        for (std::size_t i = 0; i < racers.size(); ++i) {
            auto& r = racers[i];
            auto& p = physics[i];
            if (!remote(i) && p.check_wall && !r.has_quit_or_finished && !r.in_wreck() && !r.reset_to_road) {
                if (std::abs(r.pos_x - p.edge_x) >= 150 || std::abs(r.pos_z - p.edge_z) >= 150) {
                    const auto section = r.road_section_index;
                    const auto step = section < 0 ? 0u - u32(section) : u32(section);
                    lisa.visibility_region = 0;
                    if (timing.finish < 120 && step < track.sequence.size()) {
                        const auto& road = track.sequence[step];
                        const auto id = (section < 0 ? road.alternate : road.forward).placement;
                        if (std::size_t(id) < track.attributes.size())
                            lisa.visibility_region = track.attributes[id].nibble_12_15;
                    }
                    lisa.camera.position = {r.pos_x, r.pos_y + 500, r.pos_z};
                    lisa.camera.rotation = {850, 0, 0};
                    lisa.collect_orthographic_visible_objects();
                    if (!p.collect_edges(lisa, track.index, i32(r.pos_x), i32(r.pos_y), i32(r.pos_z))) {
                        load_error = "invalid track collision geometry";
                        return false;
                    }
                    p.edge_x = r.pos_x;
                    p.edge_z = r.pos_z;
                }
                p.collide_walls();
            }
            if (!remote(i) && p.check_wall) finish_wall_contact(i, mixer);
            if (racers[i].has_quit_or_finished || racers[i].in_wreck() ||
                racers[i].reset_to_road)
                continue;
            const auto& model = models.at(players[i].car_model_id);
            advance(racers[i], physics[i], std::abs(double(model.wheels[0].offset_x)),
                    std::abs(double(model.wheels[2].offset_x)), remote(i));
            if (!dispatch_ai(i)) return false;
        }
        if (settings.game_mode == 2 && timing.countdown == -1 && !racers.empty())
            replay.capture(racers.front(), i32(track.sequence.size()), timing.elapsed, timing.trial_limit);
    }
    if (timing.countdown == -1 && !replay.opponent.records.empty() &&
        !replay.advance_opponent(lisa, timing.elapsed, timing.trial_limit)) {
        load_error = "invalid live ghost pose";
        return false;
    }
    // Game_Update dispatches local controls once after all physics substeps.
    for (std::size_t i = 0; i < racers.size(); ++i) {
        if (racers[i].has_quit_or_finished || racers[i].wrecked || racers[i].submerged || racers[i].reset_to_road) continue;
        if (racers[i].rolling) {
            if (scene.vehicles[i].body.runtime_state && !move_vehicle(lisa, i)) return false;
            racers[i].ease_body_angles();
            continue;
        }
        if (racers[i].pos_y > 1800 && !reset_vehicle(lisa, i)) {
            load_error = "vehicle height reset";
            return false;
        }
        if (!move_vehicle(lisa, i)) return false;
        if (!update_skids(lisa, i, mixer)) return false;
        wheel_particles(i);
        racers[i].ease_body_angles();
        if (remote(i)) continue;
        if ((players[i].controller_kind == 0 || players[i].controller_kind == 2) &&
            players[i].input_device >= 0 && players[i].input_device <= 3)
            apply_controls(i, {}, keys);
        else if (players[i].controller_kind != 1)
            update_powertrain(i, 0, false); // Passive until the driver supplies input.
    }
    return true;
}
} // namespace rd
