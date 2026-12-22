#include <rd/core/hal/game_time.h>
#include <rd/core/race/turbo.h>
#include "skid_audio.h"
#include "obstacle_math.h"
#include "particle_c.h"
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
// Race_PublishSceneryParticle admits nearby sprites from either viewport.
// At capacity, replace the first particle with the lowest strictly lower priority.
bool RaceWorldState::publish_particle(const RaceParticle& p) {
    if (racers.empty()) return false;
    const auto& leader = racers.at(results.leader);
    const auto& second = racers.size() > 1 ? racers[1] : leader;
    const auto type_at = [](const void* pool, u32 index) {
        const auto& slot = static_cast<const RaceParticle*>(pool)[index];
        return slot.lifetime ? int(slot.kind) : 0;
    };
    const auto slot = rd_particle_slot(int(p.kind), p.position[0], p.position[2], leader.pos_x,
                                        leader.pos_z, second.pos_x, second.pos_z,
                                        racers.size() > 1 ? settings.game_splitscreen : 0,
                                        timing.finish, pause.prompt, scene.particle_pool.data(), type_at);
    if (slot >= scene.particle_pool.size()) return false;
    scene.particle_pool[slot] = p;
    return true;
}

// Race_UpdateVehicleEffects processes the rear axle before the front.
// Keep the saved corners in world coordinates between 30-unit segments.
bool RaceWorldState::update_skids(gfx::LisaSystem& lisa, std::size_t index, audio::AudioEngine* mixer) {
    constexpr double half_pi = 1.5707963267949;
    if (index >= wheel_surfaces.size()) return true;
    auto& r = racers[index];
    auto& body = physics[index];
    const auto& wheel = models.at(players[index].car_model_id).wheels[0];
    const auto radius = std::abs(double(wheel.offset_z));
    const auto& hits = wheel_surfaces[index];
    for (int axle = 0; axle < 2; ++axle) {
        auto& trail = body.trails[axle];
        const int first = axle ? 0 : 2;
        const int surface = hits[first].hit.material;
        const auto slip = axle ? body.front_slip_angle : r.rear_slip_angle;
        const bool active = rd_skid_active(axle, surface, slip, r.speed_metric, r.skid_ticks, r.airborne);
        if (!axle && mixer && index < sounds.cars.size()) {
            auto& handle = sounds.cars[index].skid;
            auto* voice = mixer->resolve(handle);
            const auto cmd = rd_skid_sound(active, trail.active, voice != nullptr, surface,
                                           hits[first].previous_material, r.speed_metric,
                                           body.rear_point[0], body.rear_point[1]);
            if (cmd.old_frequency == 0) {
                mixer->stop(handle);
                handle = 0;
            } else if (cmd.old_frequency > 0 && voice) {
                mixer->adjust(handle, cmd.old_frequency, voice->volume);
            }
            if (cmd.sample >= 0 && cmd.sample < 5) {
                handle = play_spatial(*mixer, 0, 1, cmd.sample, cmd.loops, cmd.volume, cmd.frequency, 0,
                                      cmd.x, cmd.z);
            }
        }
        if (!active) {
            trail.active = false;
            continue;
        }
        const auto& [x, z] = axle ? body.front_point : body.rear_point;
        const auto dx = x - trail.x, dz = z - trail.z;
        auto suppress = [](int mat) { return mat == 5 || mat == 15 || mat == 25; };
        if (trail.active && settings.tire_smoke_enabled == 1 && !suppress(surface) &&
            !suppress(hits[first + 1].hit.material)) {
            for (int side : {1, -1}) {
                const auto angle = r.yaw + side * half_pi;
                const auto scale = random_unit() * .4 + .2;
                RaceParticle p;
                p.position = {i32((x + std::cos(angle) * radius) * 1024), i32(r.pos_y * 1024),
                              i32((z + std::sin(angle) * radius) * 1024)};
                p.velocity = {i32(random_unit() * 2048), 1024, i32(random_unit() * 2048)};
                p.drag = 512;
                p.frame_step = i32(scale * 1024);
                p.size = i32((random_unit() * 100 + 50) * 1024);
                p.growth = i32((random_unit() * 4 + 4) * 1024);
                p.lifetime = i32(8 / scale);
                publish_particle(p);
            }
        }
        if (trail.active && (settings.skid_marks_enabled != 1 || dx * dx + dz * dz <= 900)) continue;
        const double angle = std::atan2(dz, dx) + half_pi;
        const auto lift = std::sin(r.roll) * 20;
        const i32 y = i32(r.pos_y + lift);
        auto edge = [&](double lateral, double normal) {
            const i32 center = i32(radius * lateral);
            const double width = wheel.tread_half_width * normal;
            return std::array<i32, 4>{i32(center + width), i32(center - width),
                                      i32(-center + width), i32(-center - width)};
        };
        auto xs = edge(std::cos(r.yaw + half_pi), std::cos(angle));
        auto zs = edge(std::sin(r.yaw + half_pi), std::sin(angle));
        if (trail.active) {
            auto& object = scene.skids.at(scene.skid_cursor);
            auto mesh = std::span(scene.skid_geometry).subspan(scene.skid_cursor * 196, 196);
            BinaryWriter out(mesh);
            out.write_i32_le(8);
            out.write_i32_le(4);
            for (int i : {0, 2}) {
                for (int j : {i, i + 1}) {
                    out.write_i32_le(xs[j]);
                    out.write_i32_le(0);
                    out.write_i32_le(zs[j]);
                }
                for (int j : {i, i + 1}) {
                    out.write_i32_le(trail.edge_x[j] - i32(x));
                    out.write_i32_le(y - trail.y);
                    out.write_i32_le(trail.edge_z[j] - i32(z));
                }
            }
            const int color = rd_skid_material(surface);
            for (int i : {0, 4})
                for (int v : {20, i, i + 1, i + 2, color, 20, i + 2, i + 1, i + 3, color})
                    out.write_i32_le(v);
            if (!lisa.set_dynamic_object_mesh(object, {mesh, 0, 200, 0, 20})) return false;
            object.position = {i32(x), i32(i32(r.pos_y) + lift), i32(z)};
            object.parameter = {};
            if (!(object.runtime_state ? lisa.update_object_spatial_grid(object)
                                       : lisa.move_dynamic_object(object)))
                return false;
            scene.skid_cursor = (scene.skid_cursor + 1) % scene.skids.size();
        }
        trail = {true, i32(x), y, i32(z), xs, zs};
        for (auto& v : trail.edge_x) v += trail.x;
        for (auto& v : trail.edge_z) v += trail.z;
    }
    r.skidding = body.trails[0].active;
    return true;
}

bool RaceWorldState::wheel_particles(std::size_t index, gfx::LisaSystem* lisa, audio::AudioEngine* mixer) {
    auto& r = racers[index];
    if (index >= wheel_surfaces.size()) return true;
    const auto& model = models.at(players[index].car_model_id);
    const auto& body = physics.at(index);
    RdWheelEffects car{r.pos_x, r.pos_y, r.pos_z, r.vel_x, r.vel_z, r.yaw, r.speed_metric,
                       {body.rear_point[0], body.rear_point[1]}, {body.front_point[0], body.front_point[1]},
                       r.wrecked, r.submerged, r.rolling, force_dirt, r.dirt_contact,
                       r.airborne, r.landing_impact, {}, {}, {}};
    for (int i = 0; i < 4; ++i) {
        car.surface[i] = wheel_surfaces[index][i].hit.material;
        car.wheel_x[i] = model.wheels[i].offset_x;
        car.wheel_z[i] = model.wheels[i].offset_z;
    }
    SceneryParticle packets[13]{};
    struct Context {
        RaceWorldState& world;
        std::size_t index;
        gfx::LisaSystem* lisa;
        audio::AudioEngine* mixer;
    } context{*this, index, lisa, mixer};
    const auto skids = [](void* data) -> int {
        auto& c = *static_cast<Context*>(data);
        return !c.lisa || c.world.update_skids(*c.lisa, c.index, c.mixer);
    };
    const int count = rd_wheel_effects(&car, &ai_random, packets, &context, skids);
    if (count < 0) return false;
    r.dirt_contact = car.dirt_contact;
    for (int i = 0; i < count; ++i) {
        const auto& packet = packets[i];
        RaceParticle p;
        p.position = {packet.pos_x, packet.pos_y, packet.pos_z};
        p.velocity = {packet.vel_x, packet.vel_y, packet.vel_z};
        p.drag = packet.drag;
        p.gravity = packet.gravity;
        if (packet.type == 8) {
            p.kind = RaceParticle::Kind::dirt;
            p.size = packet.field_24;
            p.growth = packet.field_28;
            p.spin = {packet.field_3c, packet.field_40, packet.field_44};
            p.lifetime = packet.field_4c;
        } else {
            p.texture = packet.field_24;
            p.frame = packet.field_28;
            p.frame_step = packet.field_2c;
            p.size = packet.rot_x;
            p.growth = packet.rot_y;
            p.lifetime = packet.field_58;
        }
        publish_particle(p);
    }
    return true;
}

namespace {
RaceParticle attached_smoke(const RacerState& r, double scale) {
    RaceParticle p;
    p.position = {i32(r.pos_x * 1024), i32(r.pos_y * 1024), i32(r.pos_z * 1024)};
    p.rotation = {i32(r.pitch * scale), i32(r.yaw * scale), i32(r.roll * scale)};
    p.lifetime = 50;
    return p;
}
} // namespace

// Publish the current pose before integration.
bool RaceWorldState::advance_particles(gfx::LisaSystem& lisa, hal::Palette256* palette) {
    for (std::size_t i = 0; i < scene.particle_pool.size(); ++i) {
        auto& p = scene.particle_pool[i];
        if (!p.lifetime) continue;
        if (p.kind == RaceParticle::Kind::point || p.kind == RaceParticle::Kind::lightning) {
            if (!advance_lightning(lisa, i, palette)) return false;
            continue;
        }
        auto& object = scene.scenery_particles.at(i);
        if (p.kind == RaceParticle::Kind::wreck || p.kind == RaceParticle::Kind::tumble ||
            p.kind == RaceParticle::Kind::water) {
            if (object.runtime_state && !lisa.remove_object_from_cell(object)) return false;
            if (!advance_wreck(lisa, p)) return false;
            continue;
        }
        const bool dirt = p.kind == RaceParticle::Kind::dirt;
        if (p.kind == RaceParticle::Kind::debris) {
            if (!advance_debris(lisa, i)) return false;
        } else if (p.kind == RaceParticle::Kind::splash) {
            // Six panels, each published twice with opposite winding.
            static constexpr std::array<std::array<i32, 12>, 6> panels{{
                {-60, 0, -40, -60, -300, 0, 60, -300, 0, 60, 0, -40},
                {-40, 0, 60, 0, -300, 60, 0, -300, -60, -40, 0, -60},
                {-60, 0, 40, -60, -300, 0, 60, -300, 0, 60, 0, 40},
                {40, 0, 60, 0, -300, 60, 0, -300, -60, 40, 0, -60},
                {-60, 10, 0, -60, 10, 60, 60, 10, 60, 60, 10, 0},
                {-60, 10, -60, -60, 10, 0, 60, 10, 0, 60, 10, -60},
            }};
            const auto& panel = panels.at(p.splash_face / 2);
            auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 144);
            BinaryWriter out(mesh);
            out.write_i32_le(4);
            out.write_i32_le(2);
            for (int n = 0; n < 4; ++n) {
                int vertex = p.splash_face % 2 ? 3 - n : n;
                for (int axis = 0; axis < 3; ++axis)
                    out.write_i32_le(panel[vertex * 3 + axis]);
            }
            // Type 9 advances the frame before fetching the UV rectangle.
            constexpr int side = 64 << 8;
            const int tile = 5 + (p.frame + p.frame_step) / 1024;
            const int u = tile % 4 * side, v = tile / 4 * side;
            for (int word : {19, 0, 1, 2, u, v + side, u,        v, u + side, v,        p.texture,
                             19, 0, 2, 3, u, v + side, u + side, v, u + side, v + side, p.texture})
                out.write_i32_le(word);
            object.parameter = {};
            if (!p.age && !lisa.set_dynamic_object_mesh(object, {mesh, u32(p.texture), 200, 0, 20}))
                return false;
        } else if (p.kind == RaceParticle::Kind::orbit) {
            const auto& r = racers.at(p.racer);
            auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 56);
            // Windows binds the sprite dimensions at birth. Only its
            // distance from the racer changes on subsequent ticks.
            const int distance = std::max(50, 250 - 8 * p.age);
            if (!p.age) {
                BinaryWriter out(mesh);
                const auto& scale = scene.projection;
                for (int word : {1, 1, distance, 0, 0, 7, 0, 0x2100, 0x5400, 0x4200,
                                 0x7500, 0, scale.width * 150, scale.height * 150})
                    out.write_i32_le(word);
                if (!lisa.set_dynamic_object_mesh(object, {mesh, 2, 200, 0, 20})) return false;
            } else {
                BinaryWriter(mesh.subspan(8)).write_i32_le(distance);
            }
            p.position = {i32(r.pos_x) * 1024, i32(r.pos_y) * 1024, i32(r.pos_z) * 1024};
            for (int j = 0; j < 3; ++j) {
                p.rotation[j] %= 360 * 1024;
                object.parameter[j] = p.rotation[j] * 10 / 1024;
                p.rotation[j] += p.spin[j];
            }
        } else if (dirt) {
            // Race_UpdateMeshParticleType8 uses four point primitives, each
            // with a vertex index and a size in whole units.
            auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 104);
            BinaryWriter out(mesh);
            for (int word : {4, 4, 10, 0, 10, -10, 0, 10, 10, 0, -10, -10, 0, -10})
                out.write_i32_le(word);
            for (int j = 0; j < 4; ++j)
                for (int word : {2, j, p.size / 1024})
                    out.write_i32_le(word);
            if (!p.age && !lisa.set_dynamic_object_mesh(object, {mesh, 0, 200, 0, 0})) return false;
            for (int j = 0; j < 3; ++j) {
                object.parameter[j] = p.rotation[j] / 1024;
                p.rotation[j] += p.spin[j];
            }
        } else {
            object.parameter = p.rotation;
            auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 56);
            // Each nine-frame strip repeats its last rectangle.
            const int tile = p.kind == RaceParticle::Kind::flare
                                 ? p.frame / 1024
                                 : (p.first_frame == 9 ? 8 : 0) + std::min(7, p.frame / 1024);
            const int u = (tile % 4) << 14, v = (tile / 4) << 14;
            const auto* uv = p.texture == 2 && p.kind == RaceParticle::Kind::smoke
                                 ? rd_turbo_uv(p.first_frame) : nullptr;
            auto extent = [&](int scale) { return i32(u32(p.size / 32) * u32(scale / 32)); };
            BinaryWriter out(mesh);
            for (int word : {1, 1, p.vertex[0], p.vertex[1], p.vertex[2], 7, 0,
                             uv ? uv[0] << 8 : u, uv ? uv[1] << 8 : v,
                             uv ? uv[2] << 8 : u + 16384, uv ? uv[3] << 8 : v + 16384,
                             0, extent(scene.projection.width), extent(scene.projection.height)})
                out.write_i32_le(word);
            if (!p.age && !lisa.set_dynamic_object_mesh(object, {mesh, u32(p.texture), 200, 0, 20}))
                return false;
        }
        for (int j = 0; j < 3; ++j) {
            object.position[j] = p.position[j] / 1024;
            p.position[j] = i32(u32(p.position[j]) + u32(p.velocity[j]));
        }
        if (!(object.runtime_state ? lisa.update_object_spatial_grid(object)
                                   : lisa.move_dynamic_object(object)))
            return false;
        for (int j : {0, 2})
            p.velocity[j] = dirt ? i32(double(p.drag) * p.velocity[j] / 1024)
                                 : i32(u32(p.drag) * u32(p.velocity[j])) / 1024;
        p.velocity[1] += p.gravity;
        p.frame += p.frame_step;
        p.size += p.growth;
        if (++p.age >= p.lifetime) {
            if (!lisa.remove_object_from_cell(object)) return false;
            p.lifetime = 0;
        }
    }
    return true;
}

// Race_SpawnEliminationParticles marks the last active car throughout Pursue.
static void pursuit_trail(RaceWorldState& world, std::size_t index) {
    const auto& r = world.racers[index];
    const auto rear = world.models.at(world.players[index].car_model_id).bounds[0];
    for (int i = 0; i < 3; ++i) {
        const bool extra = i == 2;
        if (extra && world.random_unit() >= .5) break;
        auto p = attached_smoke(r, 572.957795130822);
        p.velocity = {i32(r.vel_x * 512 + (world.random_unit() * 1024 - 512)), 1024,
                      i32(r.vel_z * 512 + (world.random_unit() * 1024 - 512))};
        p.texture = extra ? 5 : 7;
        p.frame_step = extra ? 307 : 512;
        p.size = extra ? 153600 : 256000;
        p.growth = extra ? 4096 : -6144;
        p.vertex = {i32(rear + world.random_unit() * 10), 0,
                    i32(world.random_unit() * (extra ? 50 : 30) - (extra ? 25 : 15))};
        p.lifetime = extra ? 25 : 14;
        world.publish_particle(p);
    }
}

// Race_SpawnEnvironmentalParticles runs before the separate volcano sources.
// Disabled rows consume neither time nor random draws.
static void emit_environment(RaceWorldState& w) {
    auto random = [&] { return w.random_unit(); };
    for (auto& source : w.scene.environment) {
        const int kind = source.kind;
        const bool smoke = kind == 0 || kind == 1;
        const bool drop = kind == 8 || kind == 9;
        if (smoke || kind == 6 || kind == -46) {
            if (w.settings.tire_smoke_enabled != 1) continue;
            if (!smoke && w.settings.game_mode != 0 && w.settings.obstacles_enabled != 1) continue;
        } else if (kind == 3) {
            if (w.settings.game_mode == 2 && w.track.animations.offsets.at(source.placement) != -1)
                continue;
        } else if (!drop) {
            continue;
        }

        const int range = kind == 8 ? 10 : kind == 9 ? 15 : kind == 3 ? 4 : 3;
        const int base = drop ? range : kind == 3 ? 3 : 2;
        source.timer = i32(u32(source.timer) + 1);
        if (source.timer <= random() * range + base) continue;
        const auto& [x, y, z] = w.scene.placements.at(source.placement).position;
        RaceParticle p;
        if (drop) {
            auto offset = [&] { return kind == 8 ? random() * 40 : random() * 150 - 75; };
            p.position = {i32((x + offset()) * 1024), i32((y + random() * 10) * 1024),
                          i32((z + offset()) * 1024)};
            p.velocity[1] = i32((random() + (kind == 8 ? 2 : 1)) * 1024);
            p.texture = kind == 8 ? 4 : 5;
            p.frame_step = kind == 8 ? 53 : 40;
            p.size = i32((random() * 150 + 150) * 1024);
            p.growth = i32((random() + 2) * 1024);
            p.first_frame = kind == 8 ? 9 : 0;
            p.lifetime = 150;
        } else {
            p.position = {i32(u32(x) << 10), i32(u32(y) << 10), i32(u32(z) << 10)};
            if (kind == 3) {
                p.velocity = {i32(random() * 2048), i32((random() + 3) * 1024),
                              i32((random() * 2 - 9) * 1024)};
                p.drag = 1013;
                p.gravity = -102;
                p.frame = 3072;
                p.frame_step = 51;
            } else {
                p.velocity = {i32((random() - .5) * 1024), i32((random() * 2 + (smoke ? 2 : 1)) * 1024),
                              i32((random() - .5) * 1024)};
                p.texture = kind == 1 ? 5 : 4;
                p.frame_step = 163;
            }
            p.size = i32((random() * 100 + 100) * 1024);
            p.growth = i32((random() * 2 + 2) * 1024);
            p.first_frame = smoke ? 0 : 9;
            p.lifetime = kind == 3 ? 100 : 50;
        }
        w.publish_particle(p);
        source.timer = 0;
    }
}

// The emitter clock advances independently of half-tick vehicle physics.
bool RaceWorldState::update_emitters(gfx::LisaSystem& lisa, audio::AudioEngine* mixer,
                                     hal::Palette256* palette, input::InputState* keys) {
    struct Context {
        RaceWorldState& world;
        gfx::LisaSystem& lisa;
        audio::AudioEngine* mixer;
        hal::Palette256* palette;
        input::InputState* keys;
    } ctx{*this, lisa, mixer, palette, keys};
    if (keys && players.size() != racers.size()) return false;
    auto read = [](void* ptr, i32 i) {
        auto& c = *static_cast<Context*>(ptr);
        const auto& r = c.world.racers[i];
        return RdTickDriver{c.keys ? c.world.players[i].controller_kind : 1, r.follow_finished,
                            r.reset_to_road};
    };
    auto run = [](void* ptr, RdTickEvent event, i32 i) -> int {
        auto& c = *static_cast<Context*>(ptr);
        auto& w = c.world;
        switch (event) {
        case RD_TICK_VISUAL:
            rd_finish_tick(&w.finish_hud);
            for (auto& r : w.racers) {
                r.ease_body_angles();
                if (r.eliminated) r.elimination_frame = rd_progress_step(r.elimination_frame);
            }
            break;
        case RD_TICK_LOCAL:
            if (w.players[i].input_device >= 0 && w.players[i].input_device <= 3)
                w.apply_controls(i, {}, *c.keys, c.mixer);
            else
                w.update_powertrain(i, 0, false);
            break;
        case RD_TICK_REMOTE:
            w.update_turbo(i, 0, c.mixer);
            break;
        case RD_TICK_RESET:
            return w.reset_vehicle(c.lisa, i);
        case RD_TICK_SCENERY:
            return w.tick_scenery(c.lisa, c.mixer, c.palette);
        }
        return true;
    };
    return rd_race_ticks(&emitter_accumulator, timing.delta, i32(racers.size()), &ctx, read, run);
}

bool RaceWorldState::tick_scenery(gfx::LisaSystem& lisa, audio::AudioEngine* mixer,
                                   hal::Palette256* palette) {
    if (!advance_particles(lisa, palette)) return false;
    scene.tick_textures(track);
    if (!update_checkpoints(lisa, mixer)) return false;
    if (mixer) update_scenery_volumes(*mixer);
    emit_environment(*this);
    for (auto& source : scene.particles) {
        const auto& pos = scene.placements.at(source.placement).position;
        RdSceneryClock clock{source.kind, source.timer, source.phase};
        SceneryParticle packets[2];
        const int count = rd_scenery_source(&clock, pos.data(), &ai_random, packets);
        source.timer = clock.timer;
        source.phase = clock.phase;
        for (int i = 0; i < count; ++i) {
            const auto& packet = packets[i];
            RaceParticle p;
            p.position = {packet.pos_x, packet.pos_y, packet.pos_z};
            p.velocity = {packet.vel_x, packet.vel_y, packet.vel_z};
            p.drag = packet.drag;
            p.gravity = packet.gravity;
            if (packet.type == 5) {
                p.kind = RaceParticle::Kind::debris;
                p.spin = {packet.rot_x, packet.rot_y, packet.rot_z};
                p.material = packet.field_3c;
                p.lifetime = packet.field_4c;
            } else {
                p.texture = packet.field_24;
                p.frame_step = packet.field_2c;
                p.size = packet.rot_x;
                p.growth = packet.rot_y;
                p.first_frame = packet.rot_z;
                p.lifetime = packet.field_58;
            }
            publish_particle(p);
        }
    }
    if (settings.game_mode == 3 && timing.countdown < 0) {
        for (std::size_t i = 0; i < racers.size(); ++i) {
            const auto& r = racers[i];
            if (r.current_standing_rank == pursuit.remaining && !r.in_wreck() &&
                !r.has_quit_or_finished)
                pursuit_trail(*this, i);
        }
    }
    tick_notifications();
    return true;
}
} // namespace rd
