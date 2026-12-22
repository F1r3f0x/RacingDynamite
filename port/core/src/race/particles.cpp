#include "skid_audio.h"
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
// Race_PublishSceneryParticle admits nearby sprites from either viewport.
// At capacity, replace the first particle with the lowest strictly lower priority.
bool RaceWorldState::publish_particle(const RaceParticle& p) {
    if (racers.empty()) return false;
    auto near = [&](const RacerState& r, int radius) {
        return std::abs(p.position[0] / 1024 - i32(r.pos_x)) < radius &&
               std::abs(p.position[2] / 1024 - i32(r.pos_z)) < radius;
    };
    using Kind = RaceParticle::Kind;
    if ((p.kind == Kind::smoke || p.kind == Kind::dirt || p.kind == Kind::point) && timing.finish < 120 && !pause.prompt &&
        !near(racers.at(results.leader), 3500) &&
        !(settings.game_splitscreen && racers.size() > 1 && near(racers[1], 2500)))
        return false;
    for (auto& slot : scene.particle_pool)
        if (!slot.lifetime) {
            slot = p;
            return true;
        }
    auto priority = [](const RaceParticle& particle) {
        switch (particle.kind) {
        case Kind::point:
        case Kind::dirt: return 2;
        case Kind::smoke: return 5;
        case Kind::lightning:
        case Kind::orbit:
        case Kind::debris: return 10;
        case Kind::flare: return 20;
        case Kind::splash: return 50;
        case Kind::water:
        case Kind::tumble:
        case Kind::wreck: return 90;
        }
        return 0;
    };
    auto& slot = *std::ranges::min_element(scene.particle_pool, {}, priority);
    if (priority(slot) >= priority(p)) return false;
    slot = p;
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
                int volume = spatial_volume(cmd.x, cmd.z, cmd.volume);
                handle = mixer->play(sounds.skid(cmd.sample), {volume, u32(cmd.frequency), cmd.loops});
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

void RaceWorldState::wheel_particles(std::size_t index) {
    const auto& r = racers[index];
    if (r.in_wreck() || index >= wheel_surfaces.size()) return;
    const auto& wheels = wheel_surfaces[index];
    if (!r.airborne && r.speed_metric > 5) {
        const auto& model = models.at(players[index].car_model_id);
        const auto c = std::cos(r.yaw), s = std::sin(r.yaw);
        for (int wheel = 0; wheel < 4; ++wheel) {
            const int tag = wheels[wheel].hit.material;
            if (tag != 6 && tag != 16 && tag != 26) continue;
            // Race_SpawnDirtParticles reads model offsets in reverse contact order.
            const auto& part = model.wheels[3 - wheel];
            const double dx = c * part.offset_x - s * part.offset_z;
            const double dz = c * part.offset_z + s * part.offset_x;
            // Keep the x87 product with the binary64 scale through truncation.
            const auto rise = static_cast<long double>(r.speed_metric) * (1. / 15);
            for (int n = 0; n < 2; ++n) {
                RaceParticle dirt;
                dirt.kind = RaceParticle::Kind::dirt;
                dirt.position = {i32((r.pos_x + dx) * 1024), i32(r.pos_y * 1024),
                                 i32((r.pos_z + dz) * 1024)};
                dirt.velocity = {i32((random_unit() * 4 - 2 + r.vel_x * (1. / 3.5)) * 1024),
                                 i32((rise + 1) * 1024),
                                 i32((random_unit() * 4 - 2 + r.vel_z * (1. / 3.5)) * 1024)};
                dirt.drag = 983;
                dirt.gravity = -153;
                dirt.size = 125952;
                dirt.growth = -32;
                dirt.lifetime = 60;
                for (auto& step : dirt.spin)
                    step = i32(random_unit() * 100);
                publish_particle(dirt);
            }
        }
    }
    int material = wheels[2].hit.material;
    if (material < 0 || material > 39) material = wheels[3].hit.material;
    // Race_SpawnLandingPuffParticles runs before tire smoke. The surface
    // table repeats the same three dusty materials in each of three banks.
    if (r.landing_impact == 1 && material >= 0 && material < 30 &&
        (material % 10 == 1 || material % 10 == 3 || material % 10 == 4)) {
        const auto& model = models.at(players[index].car_model_id);
        const double radius = std::abs(double(model.wheels[0].offset_z));
        const auto angle = r.yaw + 1.5707963267949;
        const auto dx = std::cos(angle) * radius, dz = std::sin(angle) * radius;
        const auto& body = physics[index];
        for (const auto& center : {body.front_point, body.rear_point}) {
            for (int side : {1, -1}) {
                RaceParticle dust;
                dust.position = {i32((center[0] + side * dx) * 1024), i32(r.pos_y * 1024),
                                 i32((center[1] + side * dz) * 1024)};
                dust.velocity = {i32((random_unit() * 2 - 1) * 1024), -1024,
                                 i32((random_unit() * 2 - 1) * 1024)};
                dust.frame_step = 204;
                dust.size = i32((random_unit() * 50 + 50) * 1024);
                dust.growth = i32((random_unit() * 2 + 2) * 1024);
                dust.lifetime = 40;
                publish_particle(dust);
            }
        }
    }
    if (r.airborne || r.speed_metric <= 20 || (material != 4 && material != 14 && material != 24)) return;
    const auto chance = r.speed_metric * r.speed_metric * .001;
    if (random_unit() * 70 >= chance) return;
    const auto& rear = physics[index].rear_point;
    RaceParticle p;
    p.position = {i32(rear[0] * 1024), i32(r.pos_y * 1024), i32(rear[1] * 1024)};
    p.velocity[1] = i32((random_unit() * .5 - 1) * 1024);
    p.drag = 1013;
    p.frame = 2048;
    p.frame_step = 61;
    p.size = i32((random_unit() * 150 + 150) * 1024);
    p.growth = i32((random_unit() * 2 + chance * .125) * 1024);
    p.lifetime = 100;
    publish_particle(p);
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

// Race_SpawnPeriodicExhaustParticles tests each pipe separately, consuming
// its probability draw even when the driver has released the throttle.
void RaceWorldState::exhaust_particles(std::size_t index) {
    if (i32(std::fmod(timing.elapsed, 3.)) != 0) return;
    const auto& r = racers[index];
    for (int side : {22, -22}) {
        if (physics[index].speed * 3.6 >= random_unit() * 160 || !r.high_throttle) continue;
        auto p = attached_smoke(r, 572.957795130822);
        p.vertex = {-25, -50, side};
        p.velocity = {i32(random_unit() * 1024 - 512 + r.vel_x * 921.6), 1024,
                      i32(random_unit() * 1024 - 512 + r.vel_z * 921.6)};
        p.texture = 5;
        p.frame = 4096;
        p.frame_step = 61;
        p.size = 102400;
        p.growth = 4096;
        publish_particle(p);
    }
}

// Race_PlayAttachedBurstVoice uses a different angle scale from exhaust.
void RaceWorldState::turbo_particles(std::size_t index) {
    const auto& r = racers[index];
    const auto rear = models.at(players[index].car_model_id).bounds[0];
    for (int n = 0; n < 10; ++n) {
        auto p = attached_smoke(r, 1024);
        p.velocity = {i32((random_unit() * 4 - 2) * 1024), i32(random_unit() * 1024),
                      i32((random_unit() * 4 - 2) * 1024)};
        p.first_frame = 9;
        p.frame_step = 153;
        p.size = 204800;
        p.growth = 2048;
        p.vertex = {i32(random_unit() * 20 + rear), 0, i32(random_unit() * 60 - 30)};
        publish_particle(p);
    }
}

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
            auto extent = [&](int scale) { return i32(u32(p.size / 32) * u32(scale / 32)); };
            BinaryWriter out(mesh);
            for (int word : {1, 1, p.vertex[0], p.vertex[1], p.vertex[2], 7, 0, u, v, u + 16384, v + 16384,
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
                                     hal::Palette256* palette) {
    emitter_accumulator += timing.delta;
    while (emitter_accumulator > 1) {
        --emitter_accumulator;
        rd_finish_tick(&finish_hud);
        for (auto& racer : racers)
            if (racer.eliminated) racer.elimination_frame = rd_progress_step(racer.elimination_frame);
        for (std::size_t i = 0; i < racers.size(); ++i)
            if (racers[i].reset_to_road && !reset_vehicle(lisa, i)) return false;
        if (!advance_particles(lisa, palette)) return false;
        scene.tick_textures(track);
        if (!update_checkpoints(lisa, mixer)) return false;
        if (mixer) update_scenery_volumes(*mixer);
        tick_notifications();
        emit_environment(*this);
        for (auto& source : scene.particles) {
            const auto& pos = scene.placements.at(source.placement).position;
            auto scatter = [&](int center, int spread) {
                return i32(random_unit() * spread + center - spread / 2) * 1024;
            };
            if (source.kind == 302) {
                if (++source.timer > random_unit() + 1) {
                    RaceParticle p;
                    p.position = {scatter(pos[0], 150), pos[1] * 1024, scatter(pos[2], 150)};
                    p.velocity[1] = i32((random_unit() * .5 + .5) * 1024);
                    p.frame_step = 271;
                    p.size = i32((random_unit() * 150 + 150) * 1024);
                    p.growth = i32((random_unit() * 3 + 3) * 1024);
                    p.lifetime = 30;
                    publish_particle(p);
                    source.timer = 0;
                }
                if (int(random_unit() * 10) == 1) {
                    RaceParticle part;
                    part.kind = RaceParticle::Kind::debris;
                    part.position = {scatter(pos[0], 100), i32(random_unit() * 100 + pos[1] + 200) * 1024,
                                     scatter(pos[2], 100)};
                    part.velocity = {i32((random_unit() * 20 - 10) * 1024),
                                     i32((random_unit() * 5 + 5) * 1024),
                                     i32((random_unit() * 20 - 10) * 1024)};
                    part.gravity = -460;
                    for (auto& spin : part.spin) spin = i32((random_unit() * 100 - 50) * 1024);
                    part.material = i32(random_unit() * 7 + 4);
                    part.lifetime = 60;
                    publish_particle(part);
                }
            }
            if (source.kind != 305) continue;
            if (++source.timer > 40 && !source.phase) source.phase = 1;
            if (!source.phase) continue;
            RaceParticle p;
            p.position = {scatter(pos[0], 50), pos[1] * 1024, scatter(pos[2], 50)};
            if (!(source.phase % 2)) {
                p.velocity[0] = i32((random_unit() * 2 - 1) * 1024);
                random_unit(); // The executable consumes a draw even with fixed lift.
                p.velocity[1] = 10240;
                p.velocity[2] = i32((random_unit() * 2 - 1) * 1024);
                p.frame_step = 399;
                p.size = i32((random_unit() * 150 + 100) * 1024);
                p.growth = i32((random_unit() * 3 + 3) * 1024);
                p.first_frame = 9;
                p.lifetime = 20;
                publish_particle(p);
            }
            if (++source.phase > 15) source.timer = source.phase = 0;
        }
        if (settings.game_mode == 3 && timing.countdown < 0) {
            for (std::size_t i = 0; i < racers.size(); ++i) {
                const auto& r = racers[i];
                if (r.current_standing_rank == pursuit.remaining && !r.in_wreck() &&
                    !r.has_quit_or_finished)
                    pursuit_trail(*this, i);
            }
        }
    }
    return true;
}
} // namespace rd
