#include <rd/core/hal/game_time.h>
#include <rd/core/race/turbo.h>
#include "skid_audio.h"
#include "obstacle_math.h"
#include "particle_c.h"
#include "weather_c.h"
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
RaceParticle RaceParticle::from_point(const SceneryParticle& packet) {
    RaceParticle p;
    p.kind = Kind::point;
    p.position = {packet.pos_x, packet.pos_y, packet.pos_z};
    p.velocity = {packet.vel_x, packet.vel_y, packet.vel_z};
    p.drag = packet.drag;
    p.gravity = packet.gravity;
    p.size = packet.field_24;
    p.growth = packet.field_28;
    p.material = packet.field_2c;
    p.age = packet.rot_x;
    p.lifetime = packet.rot_y;
    return p;
}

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
void emit_water_spray(RaceWorldState& world, std::size_t i) {
    if (i >= world.wheel_surfaces.size() || i >= world.players.size()) return;
    auto& r = world.racers[i];
    const auto& player = world.players[i];
    const auto& bounds = world.models.at(player.car_model_id).bounds;
    RdWaterSpray car{r.pos_x, r.pos_y, r.pos_z, r.yaw, r.speed_metric, {}, {},
                    player.controller_kind, r.airborne, r.water_spray_ticks, {}, {}};
    for (int wheel = 0; wheel < 4; ++wheel) {
        car.corner_x[wheel] = bounds[wheel >= 2] * 1.1;
        car.corner_z[wheel] = bounds[wheel == 0 || wheel == 3 ? 2 : 3] * 1.1;
        // The inner suspension pass can replace hit.material. Spray keeps the outer sample.
        car.current[wheel] = world.wheel_surfaces[i][wheel].outer_material;
        car.recent[wheel] = r.water_spray_surfaces[wheel];
    }
    SceneryParticle packets[2]{};
    const int count = rd_water_spray(&car, &world.ai_random, packets);
    r.water_spray_ticks = car.ticks;
    std::copy_n(car.recent, 4, r.water_spray_surfaces.begin());
    for (int j = 0; j < count; ++j)
        world.publish_particle(RaceParticle::from_point(packets[j]));
}

bool apply_shape(gfx::LisaSystem& lisa, gfx::LisaObjectDescriptor& object, std::span<const u8> mesh,
                 const WeatherPose& pose, RaceParticle& p) {
    if (pose.bind && !lisa.set_dynamic_object_mesh(
                         object, {mesh, pose.texture, pose.kind, pose.option_b, pose.radius}))
        return false;
    object.position = {pose.position_x, pose.position_y, pose.position_z};
    object.parameter = {pose.parameter_x, pose.parameter_y, pose.parameter_z};
    if (!(pose.movement == 2 ? lisa.update_object_spatial_grid(object) : lisa.move_dynamic_object(object)))
        return false;
    if (pose.remove) {
        p.lifetime = 0;
        return lisa.remove_object_from_cell(object);
    }
    return true;
}

bool advance_attached(gfx::LisaSystem& lisa, RaceWorldState& world, std::size_t i) {
    auto& scene = world.scene;
    auto& p = scene.particle_pool[i];
    auto& object = scene.scenery_particles.at(i);
    WeatherPose pose{};
    pose.runtime_state = object.runtime_state;
    if (p.kind == RaceParticle::Kind::splash) {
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
        RdSplash quad{};
        quad.type = 9;
        for (int n = 0; n < 4; ++n) {
            const int start = (p.splash_face % 2 ? 3 - n : n) * 3;
            quad.vertices[n] = {panel[start], panel[start + 1], panel[start + 2]};
        }
        quad.texture = p.texture;
        quad.anchor = {p.position[0], p.position[1], p.position[2]};
        quad.frame = p.frame;
        quad.step = p.frame_step;
        quad.age = p.age;
        quad.lifetime = p.lifetime;
        if (u32(i32(u32(p.frame) + u32(p.frame_step)) / 1024) >= 11) return false;
        rd_quad(&quad, &pose, mesh.data());
        p.frame = quad.frame;
        p.age = quad.age;
        return apply_shape(lisa, object, mesh, pose, p);
    }
    const auto& r = world.racers.at(p.racer);
    RdOrbit orbit{11, p.rotation[0], p.rotation[1], p.rotation[2], p.spin[0], p.spin[1], p.spin[2],
                  p.age, p.lifetime, r.pos_x, r.pos_y, r.pos_z};
    auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 56);
    rd_orbit(&orbit, &pose, mesh.data(), scene.projection.width, scene.projection.height);
    p.age = orbit.age;
    p.rotation = {orbit.angle_x, orbit.angle_y, orbit.angle_z};
    p.position = {pose.position_x * 1024, pose.position_y * 1024, pose.position_z * 1024};
    return apply_shape(lisa, object, mesh, pose, p);
}

bool advance_shape(gfx::LisaSystem& lisa, RaceScene& scene, std::size_t slot) {
    auto& p = scene.particle_pool[slot];
    auto& object = scene.scenery_particles.at(slot);
    using Kind = RaceParticle::Kind;
    const bool dirt = p.kind == Kind::dirt;
    SceneryParticle state{};
    state.type = int(p.kind);
    state.pos_x = p.position[0];
    state.pos_y = p.position[1];
    state.pos_z = p.position[2];
    state.vel_x = p.velocity[0];
    state.vel_y = p.velocity[1];
    state.vel_z = p.velocity[2];
    state.drag = p.drag;
    state.gravity = p.gravity;
    const i32* uv = nullptr;
    if (dirt) {
        state.field_24 = p.size;
        state.field_28 = p.growth;
        state.field_2c = 1;
        state.rot_x = p.rotation[0];
        state.rot_y = p.rotation[1];
        state.rot_z = p.rotation[2];
        state.field_3c = p.spin[0];
        state.field_40 = p.spin[1];
        state.field_44 = p.spin[2];
        state.field_48 = p.age;
        state.field_4c = p.lifetime;
    } else {
        state.field_24 = p.texture;
        state.field_28 = p.frame;
        state.field_2c = p.frame_step;
        state.rot_x = p.size;
        state.rot_y = p.growth;
        if (p.kind == Kind::flare) {
            if (u32(p.frame / 1024) >= 15) return false;
            state.field_3c = p.age;
            state.field_40 = p.lifetime;
        } else {
            if (p.texture == 2) {
                if (u32(p.first_frame) > 8) return false;
                uv = rd_turbo_uv(p.first_frame);
            } else if (u32(p.frame / 1024) >= 9) return false;
            state.field_3c = p.vertex[0];
            state.field_40 = p.vertex[1];
            state.field_44 = p.vertex[2];
            state.field_48 = p.rotation[0];
            state.field_4c = p.rotation[1];
            state.life = p.rotation[2];
            state.field_54 = p.age;
            state.field_58 = p.lifetime;
        }
    }
    auto mesh = std::span(scene.particle_geometry).subspan(slot * 800, dirt ? 104 : 56);
    WeatherPose pose{};
    pose.runtime_state = object.runtime_state;
    rd_shape(&state, &pose, mesh.data(), scene.projection.width, scene.projection.height, p.first_frame, uv);
    p.position = {state.pos_x, state.pos_y, state.pos_z};
    p.velocity = {state.vel_x, state.vel_y, state.vel_z};
    if (dirt) {
        p.rotation = {state.rot_x, state.rot_y, state.rot_z};
        p.age = state.field_48;
        p.size = state.field_24;
    } else {
        p.frame = state.field_28;
        p.size = state.rot_x;
        p.age = p.kind == Kind::flare ? state.field_3c : state.field_54;
    }
    return apply_shape(lisa, object, mesh, pose, p);
}
} // namespace

bool RaceWorldState::advance_debris(gfx::LisaSystem& lisa, std::size_t slot) {
    auto& p = scene.particle_pool[slot];
    auto& obj = scene.scenery_particles.at(slot);
    SceneryParticle state{};
    state.type = 5;
    state.pos_x = p.position[0];
    state.pos_y = p.position[1];
    state.pos_z = p.position[2];
    state.vel_x = p.velocity[0];
    state.vel_y = p.velocity[1];
    state.vel_z = p.velocity[2];
    state.drag = p.drag;
    state.gravity = p.gravity;
    state.field_24 = p.rotation[0];
    state.field_28 = p.rotation[1];
    state.field_2c = p.rotation[2];
    state.rot_x = p.spin[0];
    state.rot_y = p.spin[1];
    state.rot_z = p.spin[2];
    state.field_3c = p.material;
    state.field_40 = p.texture - 4;
    state.field_44 = p.fiery_trail;
    state.field_48 = p.age;
    state.field_4c = p.lifetime;
    WeatherPose pose{};
    pose.runtime_state = obj.runtime_state;
    auto mesh = std::span(scene.particle_geometry).subspan(slot * 800, 84);
    const auto publish = [](void* context, const SceneryParticle* child) -> u32 {
        RaceParticle trail;
        trail.position = {child->pos_x, child->pos_y, child->pos_z};
        trail.velocity[1] = child->vel_y;
        trail.texture = child->field_24;
        trail.frame_step = child->field_2c;
        trail.size = child->rot_x;
        trail.growth = child->rot_y;
        trail.lifetime = child->field_58;
        return static_cast<RaceWorldState*>(context)->publish_particle(trail) ? 0u : ~0u;
    };
    if (rd_fragment(&state, &pose, mesh.data(), &ai_random, this, publish) && !sounds.cars.empty())
        sounds.debris_sounds.push_back({pose.position_x, pose.position_z});
    p.position = {state.pos_x, state.pos_y, state.pos_z};
    p.velocity = {state.vel_x, state.vel_y, state.vel_z};
    p.rotation = {state.field_24, state.field_28, state.field_2c};
    p.age = state.field_48;
    return apply_shape(lisa, obj, mesh, pose, p);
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
        if (p.kind == RaceParticle::Kind::dirt || p.kind == RaceParticle::Kind::smoke ||
            p.kind == RaceParticle::Kind::flare) {
            if (!advance_shape(lisa, scene, i)) return false;
            continue;
        }
        if (p.kind == RaceParticle::Kind::splash || p.kind == RaceParticle::Kind::orbit) {
            if (!advance_attached(lisa, *this, i)) return false;
            continue;
        }
        if (p.kind != RaceParticle::Kind::debris || !advance_debris(lisa, i)) return false;
    }
    return true;
}

// Race_SpawnEliminationParticles marks the last active car throughout Pursue.
static void pursuit_trail(RaceWorldState& world, std::size_t index) {
    const auto& r = world.racers[index];
    const auto rear = world.models.at(world.players[index].car_model_id).bounds[0];
    const RdTrailCar car{r.pos_x, r.pos_y, r.pos_z, r.vel_x, r.vel_z, r.pitch, r.yaw, r.roll, i32(rear)};
    SceneryParticle packets[3]{};
    const int count = rd_pursuit_trail(&car, &world.ai_random, packets);
    for (int i = 0; i < count; ++i) {
        const auto& src = packets[i];
        RaceParticle p;
        p.position = {src.pos_x, src.pos_y, src.pos_z};
        p.velocity = {src.vel_x, src.vel_y, src.vel_z};
        p.drag = src.drag;
        p.gravity = src.gravity;
        p.texture = src.field_24;
        p.frame = src.field_28;
        p.frame_step = src.field_2c;
        p.size = src.rot_x;
        p.growth = src.rot_y;
        p.vertex = {src.field_3c, src.field_40, src.field_44};
        p.rotation = {src.field_48, src.field_4c, src.life};
        p.age = src.field_54;
        p.lifetime = src.field_58;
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
            for (std::size_t racer = 0; racer < w.racers.size(); ++racer) {
                auto& r = w.racers[racer];
                r.ease_body_angles();
                emit_water_spray(w, racer);
                if (r.eliminated) r.elimination_frame = rd_progress_step(r.elimination_frame);
            }
            // The visual tick runs once per completed unit of the scenery
            // accumulator. Weather uses the shared random stream before
            // each scenery update, including frames with two visual ticks.
            if (c.palette) {
                auto& weather = w.scene.weather;
                const auto locals = std::span(w.racers).first(1 + w.settings.game_splitscreen);
                weather.advance(locals, w.timing.elapsed, w.timing.finish, w.ai_random,
                                *c.palette, w.scene.projection.width, w.scene.projection.height, &w);
                for (const auto& object : weather.objects) {
                    if (!c.lisa.update_object_spatial_grid(object)) {
                        w.load_error = "weather grid";
                        return false;
                    }
                }
                if (c.mixer) w.update_weather_audio(*c.mixer);
            }
            w.advance_results_animation();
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
