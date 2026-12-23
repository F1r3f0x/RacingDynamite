#include "weather_c.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <rd/core/context.hpp>
#include <rd/core/foundation/random.hpp>

namespace rd {
namespace {
void fade(hal::Palette256& out, const hal::Palette256& original, int pairs) {
    static_assert(sizeof(original) == 768);
    const auto* rgb = reinterpret_cast<const u8*>(original.data());
    const auto* result = Race_FadePalette(rgb, 34, 34, 49, pairs * .02 * .5, nullptr);
    std::memcpy(out.data(), result, sizeof(out));
}
} // namespace

void RaceWeather::update_bounds(i32 track, i32 view, i32 split, i32 section) {
    rd_weather_bounds(track, type, view, split, section, active.data());
}

void RaceWeather::restore_resolution_palette(hal::Palette256& palette, bool split) const {
    const auto& mesh = meshes[0];
    const auto faces = mesh.size() >= 8 ? detail::read_le_raw<i32>(mesh.data() + 4) : 0;
    rd_resolution_palette(reinterpret_cast<u8*>(palette.data()),
                          reinterpret_cast<const u8*>(clear_palette.data()), active[0], split, type, faces);
}

// Race_UpdateWeatherGeometry keeps a single mesh per view. Each of its nine
// spatial objects borrows the same storage while the vertices change.
void RaceWeather::advance(std::span<const RacerState> local, double elapsed, double finish, u32& seed,
                          hal::Palette256& palette, int projection_x, int projection_y, RaceWorldState* world) {
    if (!type || local.empty()) return;
    auto random = [&](int limit) { return int(double(random_unit_float(seed)) * limit); };
    bool ended = local.front().has_quit_or_finished && finish >= 120 && type != 3;
    bool update = tick + 2 < elapsed;
    const bool rain = type == 1;
    for (auto& view : views) view.thunder = view.lightning = false;
    for (std::size_t i = 0; i < local.size(); ++i) {
        auto& view = views[i];
        const auto vehicle = world && !i ? std::size_t(world->results.leader) : i;
        const auto& r = world ? world->racers.at(vehicle) : local[i];
        if (type == 3) continue;
        auto* mesh = meshes[i].data();
        auto get = [&](int word) { return detail::read_le_raw<i32>(mesh + 4 * word); };
        auto set = [&](int word, i32 value) { detail::write_le_raw<i32>(mesh + 4 * word, value); };
        if (ended) {
            if (local.back().has_quit_or_finished && get(1) > 0) {
                set(1, 0);
                palette = clear_palette;
            }
            continue;
        }
        int pairs = get(1) / 2;
        const bool add = active[i] && finish < 0;
        if (update && (add ? pairs < 50 : pairs > 0)) {
            const int stride = rain ? 12 : 6;
            if (add) {
                if (rain && local.size() == 1) fade(palette, clear_palette, pairs);
                int x = random(1000), y = -random(800), z = random(1000);
                BinaryWriter writer(std::span<u8>(meshes[i]).subspan(4 * (2 + pairs * stride)));
                for (int h : {y, y - 800}) {
                    for (int v : {x, h, z})
                        writer.write_i32_le(v);
                    if (rain)
                        for (int v : {x + 4, h + 60, z})
                            writer.write_i32_le(v);
                }
                ++pairs;
            } else {
                --pairs;
                if (rain && local.size() == 1) fade(palette, clear_palette, pairs);
            }
            set(0, pairs * (rain ? 4 : 2));
            set(1, pairs * 2);
            BinaryWriter faces(std::span<u8>(meshes[i]).subspan(4 * (2 + pairs * stride)));
            for (int j = 0; j < pairs * 2; ++j) {
                // Opcode 13 resolves the active shading table at draw time.
                if (rain) {
                    for (int v : {13, 2 * j, 2 * j + 1, 0x7700, 0x7b00, 0})
                        faces.write_i32_le(v);
                } else {
                    for (int v :
                         {7, j, 0, 0x7500, 0x1f00, 0x9400, 0, projection_x * 100, projection_y * 100})
                        faces.write_i32_le(v);
                }
            }
        }
        if (rain && get(0) > 0) {
            view.x += 5;
            view.y -= 25;
            view.thunder = random(100) == 0 && finish < 0;
        } else if (!rain && get(0) > 0) {
            view.phase += .11781;
            if (view.phase > 6.2831853071796) view.phase -= 6.2831853071796;
            view.x = int(std::sin(view.phase) * 20);
            view.y -= 5;
            const double velocity = r.speed_metric * (1. / 3) + 3;
            int dx = int(-std::cos(r.motion_heading) * velocity),
                dz = int(-std::sin(r.motion_heading) * velocity);
            // The final pair also changes the first sprite's UV coordinates.
            for (int j = 0; j < pairs; ++j) {
                int base = 2 + j * 6;
                for (int offset : {3, 9}) {
                    set(base + offset, get(base) + dx);
                    set(base + offset + 2, get(base + 2) + dz);
                }
            }
        }
        if (view.y < -800) {
            view.x = 0;
            view.y += 800;
        }
        // Windows keeps the cell subtraction and scaling in x87 extended
        // precision before __ftol (0x434fb8..0x434ff1).
        const int cell_x = int(static_cast<long double>(r.pos_x) * static_cast<long double>(.001));
        const int cell_y = int(static_cast<long double>(r.pos_y) - 200.0L);
        const int cell_z = int(static_cast<long double>(r.pos_z) * static_cast<long double>(.001));
        for (int j = 0; j < 9; ++j) {
            auto& d = objects[9 * i + j];
            d.position = {(cell_x + j % 3 - 1) * 1000 + view.x, cell_y + view.y,
                          (cell_z + j / 3 - 1) * 1000};
            d.parameter = {};
        }
        view.volume = int(get(0) * .01 * 65536);
        if (rain && active[i] && world &&
            (world->settings.game_mode == 0 || world->settings.obstacles_enabled) && !random(200)) {
            // Windows reuses the viewport index for the 0..3 road lookahead.
            // A strike in the first view can skip the second view this tick.
            i = random(4);
            const auto& track = world->track;
            auto road = std::size_t(std::abs(i64(r.road_section_index))) + i;
            if (road >= track.sequence.size()) road = i;
            if (road >= track.sequence.size()) continue;
            const auto id = track.sequence[road].forward.placement;
            const auto& pos = track.placements.objects.at(id);
            RaceParticle bolt;
            bolt.kind = RaceParticle::Kind::lightning;
            bolt.racer = vehicle;
            auto scatter = [&](i32 coord) {
                return i32((coord + 25600. + double(random_unit_float(seed)) * 200 - 100) * 1024);
            };
            bolt.position = {scatter(pos.pos_x), i32(0u - u32(pos.pos_y) * 1024u), scatter(pos.pos_z)};
            bolt.lifetime = 6;
            world->publish_particle(bolt);
            view.lightning = true;
        }
    }
    if (!ended && type != 3 && update) tick = int(elapsed);
    if (type == 1 || type == 3)
        for (std::size_t i = 0; i < local.size(); ++i) {
            int& volume = views[i].volume;
            if (active[i] && volume < 30000) volume += 2500;
            if (!active[i] && volume > 0) volume = std::max(0, volume - 2500);
        }
}

extern "C" float rd_weather_random(uint32_t* seed) { return random_unit_float(*seed); }

bool RaceWorldState::advance_lightning(gfx::LisaSystem& lisa, std::size_t slot, hal::Palette256* palette) {
    auto& part = scene.particle_pool[slot];
    auto& obj = scene.scenery_particles[slot];
    SceneryParticle p{};
    p.pos_x = part.position[0];
    p.pos_y = part.position[1];
    p.pos_z = part.position[2];
    WeatherPose pose{};
    pose.runtime_state = obj.runtime_state;
    std::span<const u8> geometry;
    if (part.kind == RaceParticle::Kind::lightning) {
        geometry = {rd_lightning_mesh(), 652};
        p.type = 6;
        p.vel_y = part.age;
        p.vel_z = part.lifetime;
        LightningFrame frame{};
        frame.pending = scene.weather.lightning_active;
        frame.pose = pose;
        rd_lightning(&p, &ai_random, settings.game_splitscreen + 1,
                     reinterpret_cast<const u8*>(scene.weather.clear_palette.data()), &frame);
        pose = frame.pose;
        scene.weather.lightning_active = frame.pending;
        if (palette && frame.changed) std::memcpy(palette->data(), frame.palette, sizeof(*palette));
        part.age = p.vel_y;
        for (int i = 0; i < frame.count; ++i) {
            const auto& child = frame.children[i];
            if (child.type == 2) {
                publish_particle(RaceParticle::from_point(child));
                continue;
            }
            RaceParticle next;
            next.position = {child.pos_x, child.pos_y, child.pos_z};
            next.velocity = {child.vel_x, child.vel_y, child.vel_z};
            next.drag = child.drag;
            next.gravity = child.gravity;
            next.texture = child.field_24;
            next.frame_step = child.field_2c;
            next.size = child.rot_x;
            next.growth = child.rot_y;
            next.lifetime = child.field_58;
            publish_particle(next);
        }
    } else {
        p.type = 2;
        p.vel_x = part.velocity[0];
        p.vel_y = part.velocity[1];
        p.vel_z = part.velocity[2];
        p.drag = part.drag;
        p.gravity = part.gravity;
        p.field_24 = part.size;
        p.field_28 = part.growth;
        p.field_2c = part.material;
        p.rot_x = part.age;
        p.rot_y = part.lifetime;
        auto mesh = std::span(scene.particle_geometry).subspan(slot * 800, 32);
        rd_point(&p, &pose, mesh.data());
        geometry = mesh;
        part.position = {p.pos_x, p.pos_y, p.pos_z};
        part.velocity = {p.vel_x, p.vel_y, p.vel_z};
        part.size = p.field_24;
        part.age = p.rot_x;
    }
    if (pose.bind && !lisa.set_dynamic_object_mesh(
                         obj, {geometry, 0, pose.kind, pose.option_b, pose.radius}))
        return false;
    obj.position = {pose.position_x, pose.position_y, pose.position_z};
    obj.parameter = {pose.parameter_x, pose.parameter_y, pose.parameter_z};
    if (!(pose.movement == 2 ? lisa.update_object_spatial_grid(obj) : lisa.move_dynamic_object(obj)))
        return false;
    if (pose.remove) {
        part.lifetime = 0;
        return lisa.remove_object_from_cell(obj);
    }
    return true;
}
} // namespace rd
