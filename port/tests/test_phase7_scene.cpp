#include <rd/core/engine.hpp>
#include <rd/core/hal/vehicle_pose.h>
#include "../core/src/race/weather_c.h"
#include "../core/src/race/skid_audio.h"
#include "../core/src/race/shade_c.h"
#include "../core/src/race/pause_c.h"
#include "../core/src/race/particle_c.h"
#include "headless_backend.hpp"
#include <algorithm>
#include <bit>
#include <filesystem>
#include <rd/core/gfx/color.hpp>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <source_location>

using namespace rd;
namespace {
void check(bool ok, std::source_location here = std::source_location::current()) {
    if (!ok) throw std::runtime_error("scene check failed at line " + std::to_string(here.line()));
}
enum class Output { none, frames, grid_frames, projection, poses, strikes, lightning, obstacles, checkpoints, sources, textures, skids, skid_audio, scene, rays, surface, wheels, attachment, crush, hazards, footprints, smoke, shapes, landing, dirt, exhaust, contact, recovery, fragments, trails, pursuit, tumble, water };
void run(hal::IFileSystem& fs, int index, int detail, Output output = Output::none,
         int screen_width = 320, int screen_height = 200) {
    const bool dump = output == Output::scene;
    constexpr std::string_view names[] = {"CANADA",  "USA",     "CARIB", "BRAZIL",
                                          "AUSTRIA", "ICELAND", "JAPAN"};
    RaceWorldState w;
    auto& t = w.track;
    t.index = index;
    t.name = names[index];
    auto name = std::string(t.name);
    auto base = "LEVELS/" + name + "/" + name;
    std::vector<u8> bytes;
    check(fs.read_file(base + ".PLC", bytes) && formats::load_plc_file(bytes, t.placements));
    t.attributes = formats::unpack_plc_segments(t.placements);
    check(fs.read_file(base + ".MSH", t.meshes));
    check(fs.read_file(base + ".POS", bytes) &&
          formats::load_pos_file(bytes, t.placements.object_count, t.animations));
    check(t.build_road_sequence());
    w.settings.game_mode = 1;
    w.settings.game_splitscreen = 1;
    w.settings.obstacles_enabled = detail;
    w.settings.difficulty_tier = 3;
    w.settings.mipmapping_enabled = detail;
    w.players.resize(2);
    w.players[0].car_model_id = 7;
    w.players[1].car_model_id = 0;
    const bool frames = output == Output::frames || output == Output::grid_frames;
    if (frames) {
        w.settings.game_splitscreen = 0;
        w.players.resize(output == Output::grid_frames ? 6 : 1);
        for (std::size_t i = 1; i < w.players.size(); ++i) {
            w.players[i].car_model_id = int(i);
            w.players[i].controller_kind = 1;
        }
    }
    if (frames || output == Output::poses) check(bool(std::cin >> w.players[0].car_model_id));
    check(w.setup_vehicles(fs));
    if (output == Output::grid_frames) {
        w.settings.multiplayer_mode = 3;
        for (auto& player : w.players) {
            std::string name;
            check(bool(std::cin >> name) && name.size() < player.driver_name.size());
            player.driver_name.fill(0);
            std::copy(name.begin(), name.end(), player.driver_name.begin());
        }
        for (int slot : {1, 4}) w.players[slot].controller_kind = 2;
    }
    for (std::size_t i = 0; i < w.players.size(); ++i) {
        auto& r = w.racers[i];
        r.pos_x = frames ? 25600 : 25600 + i * 100;
        r.pos_y = 25.5;
        r.pos_z = 25600;
        r.pitch = -0.25;
        r.yaw = 1 + i;
        r.roll = 0.125;
    }
    gfx::LisaSystem lisa;
    hal::Palette256 palette{};
    check(w.setup_scene(fs, lisa, palette));
    check(w.scene.bind_texture_groups(t));
    if (output == Output::grid_frames) {
        gfx::SpriteAtlas atlas;
        gfx::FontSystem fonts;
        atlas.init();
        fonts.init();
        fonts.system_fonts[6] = fonts.load(fs, atlas, "FONTS/MINI.LFT");
        rd_font_menu(fonts.fonts.data());
        std::vector<u8> lookup(65536);
        for (unsigned i = 0; i < lookup.size(); ++i) lookup[i] = u8(i >> 8);
        check(w.draw_driver_names(lisa, fonts, atlas, lookup));
        const auto sheet = lisa.textures.sheets.at(8).mip_level(0);
        std::cout.write(reinterpret_cast<const char*>(sheet.data()), sheet.size());
        for (int i = 0; i < 6; ++i)
            check(w.scene.vehicles[i].name.object.valid() == (i == 1 || i == 4));
    }
    check(fs.read_file(base + ".SRF", bytes) && formats::load_srf_file(bytes, t.surface));
    if (output == Output::surface) {
        auto saved = formats::save_srf_file(t.surface);
        check(saved == bytes);
        std::cout.write(reinterpret_cast<const char*>(saved.data()), saved.size());
        t.surface.table1_indices.push_back(-1);
        check(formats::save_srf_file(t.surface).empty());
        t.surface.table1_indices.pop_back();
        t.surface.cells.pop_back();
        check(formats::save_srf_file(t.surface).empty());
        return;
    }
    if (output == Output::projection) {
        auto& scene = w.scene;
        int width, height;
        auto emit = [](std::span<const u8> mesh, int word) {
            BinaryReader reader(mesh);
            int x = 0, y = 0;
            check(reader.seek(4 * word) && reader.read_i32_le(x) && reader.read_i32_le(y));
            std::cout << x << ' ' << y << ' ';
        };
        int step = 0;
        while (std::cin >> width >> height) {
            scene.set_projection(width, height);
            const auto& scale = scene.projection;
            std::cout << scale.width << ' ' << scale.height << ' ';
            if (index == 6) {
                check(scene.flares.size() == 17);
                for (const auto& d : scene.flares)
                    emit(lisa.spatial_objects.at(d.object.value).binding.mesh, 12);
            } else {
                auto& snow = scene.weather;
                snow.active[0] = 1;
                snow.advance(std::span(w.racers).first(1), 10. * (++step), -1, w.ai_random, palette,
                             scale.width, scale.height, &w);
                emit(snow.meshes[0], 2 + step*6 + 7);
            }
            auto& orbit = scene.particle_pool[0];
            orbit = {};
            orbit.kind = RaceParticle::Kind::orbit;
            orbit.racer = 0;
            orbit.lifetime = 2;
            check(w.advance_particles(lisa));
            emit(scene.particle_geometry, 12);
            scene.set_projection(320, 200);
            check(w.advance_particles(lisa));
            emit(scene.particle_geometry, 12);
            std::cout << '\n';
        }
        check(std::cin.eof());
        return;
    }
    if (frames || output == Output::poses) {
        std::vector<u8> pixels(64000), table, shade, panel, transparent(65536);
        if (frames) {
            // Compare the track and car before simulating weather.
            for (auto& d : w.scene.weather.objects)
                if (d.runtime_state) check(lisa.remove_object_from_cell(d));
            check(fs.read_file(base + ".TAB", table) && fs.read_file(base + ".SHD", shade));
            check(fs.read_file(base + ".PAN", panel));
            gfx::generate_transparency_table(transparent.data());
            check(lisa.init_rasterizer_tables(320, 200));
            lisa.set_camera_viewport(320, 200);
            lisa.camera.render_pass_options[0] = 0;
            lisa.camera.zoom = 1;
        }
        int last_mode = -1;
        auto& car = w.scene.vehicles[0];
        auto& r = w.racers[0];
        w.timing.active = true;
        std::vector<const gfx::LisaObjectDescriptor*> parts{&car.body};
        for (auto& wheel : car.wheels) parts.push_back(&wheel);
        if (w.players[0].car_model_id == 7) parts.push_back(&car.projection);
        parts.push_back(&car.shadow);
        while (std::cin >> r.pos_x >> r.pos_y >> r.pos_z >> r.ground_y >> r.pitch >> r.yaw >>
               r.roll >> r.body_pitch >> r.body_roll >> r.wheel_angle) {
            check(w.move_vehicle(lisa, 0));
            if (output == Output::grid_frames) {
                for (std::size_t i = 1; i < w.racers.size(); ++i) {
                    auto& other = w.racers[i];
                    check(bool(std::cin >> other.pos_x >> other.pos_y >> other.pos_z >> other.ground_y >>
                               other.pitch >> other.yaw >> other.roll >> other.body_pitch >>
                               other.body_roll >> other.wheel_angle));
                    check(w.move_vehicle(lisa, i));
                }
            }
            if (frames) {
                auto& c = lisa.camera;
                check(bool(std::cin >> c.position[0] >> c.position[1] >> c.position[2] >>
                           c.rotation[0] >> c.rotation[1] >> c.rotation[2] >> c.render_pass_options[8]));
                int mode = -1, size = 0, split = 0, view = 0;
                check(bool(std::cin >> mode >> size >> split >> view));
                check(mode >= last_mode && mode < 3 && unsigned(size) < 4 && unsigned(split) <= 1 &&
                      view >= 0 && view <= split);
                gfx::LisaViewport clip{0, 0, 319, 199};
                if (mode >= 0) {
                    if (mode != last_mode) {
                        const auto display = rd_race_display(mode);
                        w.settings.resolution_mode = mode;
                        w.raster.width = display.width;
                        w.raster.height = display.height;
                        w.scene.set_projection(w.raster.width, w.raster.height);
                        w.scene.update_attachment_size(0);
                        check(lisa.init_rasterizer_tables(w.raster.width, w.raster.height));
                        pixels.resize(w.raster.width * w.raster.height);
                        w.cameras.resize(2);
                        last_mode = mode;
                    }
                    w.raster.set_viewports(size, split);
                    w.cameras[view].region = 0;
                    w.configure_viewport(lisa, view);
                    clip = w.raster.viewports[view];
                }
                std::fill(pixels.begin(), pixels.end(), 0);
                gfx::LisaRasterContext frame{pixels, clip, table, shade, panel, transparent};
                check(lisa.render_scene(frame.clip) && lisa.execute_raster_commands(frame));
                std::cout << c.candidate_count << ' ' << lisa.draw_commands.size();
                for (auto h : lisa.visible_objects) std::cout << ' ' << h.value;
                std::cout << '\n';
                std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
                continue;
            }
            for (auto d : parts) {
                const auto& obj = lisa.spatial_objects.at(d->object.value);
                check(obj.linked && obj.position == d->position);
                for (auto v : d->position) std::cout << v << ' ';
                for (int j = 0; j < 3; ++j) {
                    check(obj.parameter[j] == u16(d->parameter[j]));
                    std::cout << d->parameter[j] << ' ';
                }
                int next = -1;
                for (std::size_t j = 0; j < parts.size(); ++j)
                    if (obj.spatial_link == parts[j]->object) next = int(j);
                std::cout << next << ' ';
            }
            std::cout << '\n';
            auto emit = [&](const auto& part) {
                auto mesh = lisa.spatial_objects.at(part.object.value).binding.mesh;
                BinaryReader reader(mesh);
                i32 count;
                check(reader.read_i32_le(count) && count > 0 && mesh.size() >= 8 + 12u * count);
                std::cout.write(reinterpret_cast<const char*>(mesh.data()+8), count*12);
            };
            emit(car.shadow);
            for (auto& wheel : car.wheels) emit(wheel);
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::strikes) {
        w.physics.resize(2);
        auto& r = w.racers[0];
        auto& bolt = w.scene.particle_pool[0];
        bolt.kind = RaceParticle::Kind::lightning;
        bolt.position = {25600 * 1024, 25 * 1024, 25600 * 1024};
        bolt.lifetime = 6;
        check(w.advance_particles(lisa, &palette));
        const auto& obj = w.scene.scenery_particles[0];
        check(obj.runtime_state && w.scene.weather.lightning_active);
        lisa.visible_objects = {obj.object};
        int x, y, z, prior;
        while (std::cin >> x >> y >> z >> prior) {
            GroundQuery query;
            query.result.material = prior;
            std::array<i32, 3> at{x + 25600, y + 25, z + 25600};
            check(query.run(lisa, at, false, 50));
            const auto& hit = query.result;
            r.pos_x = at[0];
            r.pos_y = at[1];
            r.pos_z = at[2];
            w.ground.result.material = prior;
            check(w.terrain_event(lisa, 0) == int(hit.material == 301));
            std::cout << hit.material;
            if (hit.material == 301)
                for (const auto& point : hit.vertices)
                    for (auto v : point) std::cout << ' ' << v;
            std::cout << '\n';
        }
        r.pos_x = r.pos_z = 25600;
        r.pos_y = 25;
        w.ground.result.material = 0;
        lisa.visible_objects.clear();
        check(!w.terrain_event(lisa, 0));
        lisa.visible_objects = {obj.object};
        check(!w.terrain_event(lisa, 0));
        w.ground.result.material = 0;
        check(w.terrain_event(lisa, 0) == 1);
        r.airborne = 0;
        w.apply_terrain(0, 1);
        check(r.spin_ticks == 1);
        for (int i = 1; i < 6; ++i) check(w.advance_particles(lisa, &palette));
        check(!w.scene.weather.lightning_active && !w.terrain_event(lisa, 0));
        return;
    }
    if (output == Output::lightning) {
        audio::AudioEngine mixer;
        check(mixer.configure(44100, 6));
        check(w.load_sounds(fs, mixer) && w.start_scenery_sounds(mixer));
        check(w.sounds.environment(1) && w.sounds.environment(2));
        auto& weather = w.scene.weather;
        const int views = 1 + w.settings.game_splitscreen;
        auto dump = [](std::span<const u8> bytes) {
            for (u8 byte : bytes) std::cout << ' ' << int(byte);
        };
        for (int section = 60; section < 64; ++section) {
            const auto& pos = t.placements.objects.at(t.sequence[section].forward.placement);
            std::cout << pos.pos_x << ' ' << pos.pos_y << ' ' << pos.pos_z << '\n';
        }
        u32 seed;
        while (std::cin >> seed >> w.settings.game_splitscreen >> w.settings.obstacles_enabled) {
            const int count = 1 + w.settings.game_splitscreen;
            check(count <= views);
            palette = weather.clear_palette;
            w.ai_random = seed;
            w.timing.finish = -1;
            weather.active = {true, true};
            for (auto& r : w.racers) r.road_section_index = 60;
            weather.advance(std::span(w.racers).first(count), 0, -1, w.ai_random, palette, 65535, 65535, &w);
            auto& slots = w.scene.particle_pool;
            auto& bolt = slots[0];
            std::cout << w.ai_random << ' ' << weather.views[0].lightning << ' ' << weather.views[1].lightning
                      << ' ' << bolt.lifetime;
            for (auto v : bolt.position) std::cout << ' ' << v;
            std::cout << '\n';
            if (!bolt.lifetime) continue;
            check(bolt.kind == RaceParticle::Kind::lightning && !slots[1].lifetime);
            w.racers[0].pos_x = bolt.position[0] / 1024;
            w.racers[0].pos_z = bolt.position[2] / 1024;
            for (int tick = 0; tick < 50; ++tick) {
                check(w.advance_particles(lisa, &palette));
                std::cout << w.ai_random << ' ' << weather.lightning_active;
                for (int i = 0; i < 13; ++i) {
                    const auto& d = w.scene.scenery_particles[i];
                    const auto& binding = lisa.spatial_objects.at(d.object.value).binding;
                    check(bool(slots[i].lifetime) == bool(d.runtime_state));
                    if (tick >= (i == 0 ? 6 : i <= 8 ? 15 : 50)) continue;
                    std::cout << ' ' << d.runtime_state;
                    for (auto n : d.position) std::cout << ' ' << n;
                    for (auto n : d.parameter) std::cout << ' ' << n;
                    if (i || !tick) dump(binding.mesh);
                }
                if (tick < 6) dump({reinterpret_cast<const u8*>(palette.data()), sizeof(palette)});
                std::cout << '\n';
            }
            slots.fill({});
        }
        return;
    }
    if (output == Output::obstacles) {
        auto& records = w.scene.checkpoints;
        if (records.empty()) return;
        w.racers.resize(1);
        auto& r = w.racers[0];
        auto& p = w.physics[0];
        const auto model = w.players[0].car_model_id;
        std::cout << std::setprecision(17);
        for (auto value : w.models.at(model).bounds) std::cout << value << ' ';
        std::cout << '\n';
        const auto original = records;
        records.resize(1);
        for (int variant = 0; variant < 9; ++variant) {
            for (const auto& start : original) {
                auto& c = records[0];
                c = start;
                w.ai_random = 12345;
                p.yaw_rate = 0;
                p.obstacle_impact = 0;
                p.midpoint_velocity = {variant == 3 ? -23. : 23., 0.};
                r.yaw = variant == 1 ? .1 : variant == 2 ? .7 : 0;
                r.wrecked = variant == 5;
                r.submerged = variant == 6;
                r.rolling = variant == 7;
                if (variant == 8) {
                    // A stationary obstacle retains the preceding impact packet.
                    c.impulse_velocity = {-2.5, 1.25};
                    c.angular_velocity = .03125;
                    c.impact = 12;
                }
                r.pos_x = c.position[0] - w.models.at(model).bounds[1] * 1.1 - 12;
                r.pos_y = c.position[1] + (variant == 4 ? 50 : 0);
                r.pos_z = c.position[2] + 7;
                std::cout << "start " << r.pos_x << ' ' << r.pos_y << ' ' << r.pos_z << ' '
                          << c.position[0] << ' ' << c.position[2] << ' ' << c.mass << ' ' << c.inertia
                          << ' ' << c.position[1] << ' ' << r.yaw << ' ' << r.wrecked << ' '
                          << r.submerged << ' ' << r.rolling << ' ' << c.impulse_velocity[0] << ' '
                          << c.impulse_velocity[1] << ' ' << c.angular_velocity << ' ' << c.impact << ' '
                          << p.midpoint_velocity[0] << '\n';
                for (int tick = 0; tick < (variant ? 1 : 100); ++tick) {
                    check(w.update_checkpoints(lisa, nullptr));
                    const auto& g = w.ray_result;
                    std::cout << g.material;
                    for (auto n : g.normal_or_offset) std::cout << ' ' << n;
                    for (auto v : g.vertices) for (auto n : v) std::cout << ' ' << n;
                    std::cout << ' ' << c.active << ' ' << p.yaw_rate << ' ' << p.obstacle_impact;
                    for (const auto& v : {c.position, c.velocity, c.angle, c.spin})
                        for (double n : v) std::cout << ' ' << n;
                    std::cout << ' ' << c.angular_velocity << ' ' << c.impact << ' '
                              << c.impulse_velocity[0] << ' ' << c.impulse_velocity[1] << ' '
                              << w.ai_random << '\n';
                    if (!c.active) break;
                    r.pos_x = -1000;
                }
            }
        }
        return;
    }
    if (output == Output::checkpoints) {
        w.timing.finish = 120;
        std::cout << w.scene.checkpoints.size() << '\n';
        for (int tick = 0; tick < 60; ++tick) {
            check(w.update_checkpoints(lisa, nullptr));
            for (const auto& p : w.scene.particle_pool) {
                if (!p.lifetime || p.age) continue;
                check(p.texture == 3 && p.size == 0x64000 && p.lifetime == 2);
                std::cout << tick << ' ' << p.position[0] << ' ' << p.position[1] << ' '
                          << p.position[2] << ' ' << p.frame / 1024 << '\n';
            }
            check(w.advance_particles(lisa));
        }
        return;
    }
    if (output == Output::sources) {
        audio::AudioEngine mixer;
        check(mixer.configure(44100, 6));
        w.settings.sfx_volume = 10;
        check(w.load_sounds(fs, mixer) && w.start_scenery_sounds(mixer));
        check(w.sounds.scenery_voices.size() == w.scene.doppler.size());
        int live = 0;
        for (std::size_t i = 0; i < w.scene.doppler.size(); ++i) {
            const auto& source = w.scene.doppler[i];
            const auto* voice = mixer.resolve(w.sounds.scenery_voices[i]);
            if ((index == 3 && source.kind == 8) || (index == 6 && source.kind == 7)) {
                check(!voice && !w.sounds.environment(source.kind));
                continue;
            }
            check(voice && voice->sample == w.sounds.environment(source.kind));
            check(voice->frequency == 11000 && voice->loop_remaining == -1);
            const auto& p = w.scene.placements[source.placement].position;
            w.racers[0].pos_x = p[0];
            w.racers[0].pos_z = p[2];
            w.update_scenery_volumes(mixer);
            if (detail || t.animations.offsets[source.placement] == -1)
                check(voice->volume == (index == 4 && i < 2 ? 65536 : 49152));
            else check(!voice->volume);
            ++live;
        }
        std::cout << live << '\n';
        return;
    }
    if (output == Output::textures) {
        const auto& groups = w.scene.texture_groups;
        std::cout << groups.size() << '\n';
        for (const auto& group : groups) {
            std::cout << group.layers.size() << ' ' << group.current << ' ' << group.previous;
            for (auto value : group.coords) std::cout << ' ' << value;
            for (auto value : group.layers) std::cout << ' ' << value;
            for (auto value : group.items) std::cout << ' ' << value;
            std::cout << '\n';
        }
        // Compare against the initial mesh through a full cycle of
        // the longest marker in the shipped data. Emit only changed words.
        auto previous = t.meshes;
        for (int tick = 1; tick <= 202; ++tick) {
            if (tick == 182) check(w.scene.bind_texture_groups(t));
            w.scene.tick_textures(t);
            std::cout << tick << ' ' << w.scene.texture_ticks;
            for (const auto& group : groups)
                std::cout << ' ' << group.current << ' ' << group.previous;
            std::cout << '\n';
            if (previous == t.meshes) continue;
            for (std::size_t at = 0; at < t.meshes.size(); at += 4) {
                const auto value = detail::read_le_raw<u32>(t.meshes.data() + at);
                if (value != detail::read_le_raw<u32>(previous.data() + at))
                    std::cout << tick << ' ' << at << ' ' << value << '\n';
            }
            previous = t.meshes;
        }
        return;
    }
    if (output == Output::skid_audio) {
        audio::AudioEngine mixer;
        check(mixer.configure(44100, 6));
        w.settings.sfx_volume = 10;
        check(w.load_sounds(fs, mixer) && w.start_scenery_sounds(mixer));
        // Isolate the skid loop from engine, rolling and environment voices.
        check(mixer.configure(44100, 6));
        w.settings.tire_smoke_enabled = w.settings.skid_marks_enabled = 0;
        w.wheel_surfaces.resize(2);
        auto& hit = w.wheel_surfaces[0][2];
        auto& car = w.racers[0];
        car.speed_metric = 20;
        car.airborne = 0;
        car.rear_slip_angle = 1;
        w.physics[0].rear_point = {25600, 25600};
        auto step = [&](int mat) {
            hit.previous_material = hit.hit.material;
            hit.hit.material = mat;
            check(w.update_skids(lisa, 0, &mixer));
            return w.sounds.cars[0].skid;
        };
        auto handle = step(0);
        const auto* voice = mixer.resolve(handle);
        check(voice && voice->sample == w.sounds.skid(0) && voice->frequency == 12000 &&
              voice->volume == 65536 && voice->loop_remaining == -1);
        std::array<i16, 8820> pcm{};
        mixer.mix_frames(pcm);
        check(std::ranges::any_of(pcm, [](auto sample) { return sample != 0; }));
        check(step(0) == handle && mixer.resolve(handle)->frequency == 10500);
        auto next = step(1);
        check(next && next != handle && !mixer.resolve(handle)->frequency);
        check(mixer.resolve(next)->sample == w.sounds.skid(1) && mixer.resolve(next)->frequency == 14000);
        car.airborne = 1;
        check(!step(1) && !mixer.resolve(next)->frequency);
        mixer.mix_frames(pcm);
        check(mixer.active_slots().empty());
        car.airborne = 0;
        check(step(9) && mixer.resolve(w.sounds.cars[0].skid)->sample == w.sounds.skid(4));
        int mat, prev, was, valid, force;
        double slip, speed;
        while (std::cin >> mat >> prev >> was >> valid >> force >> slip >> speed) {
            int active = rd_skid_active(0, mat, slip, speed, force, 0);
            auto cmd = rd_skid_sound(active, was, valid, mat, prev, speed, -91.75, 128.5);
            std::cout << active << ' ' << (cmd.old_frequency < 0 ? 1234 : cmd.old_frequency)
                      << ' ' << cmd.sample << ' ' << cmd.loops << ' ' << cmd.volume << ' '
                      << cmd.frequency << ' ' << cmd.x << ' ' << cmd.z << '\n';
        }
        return;
    }
    if (output == Output::skids) {
        auto& s = w.scene;
        auto& wheel = w.models.at(7).wheels[0];
        wheel.tread_half_width = 3;
        wheel.offset_z = 6;
        w.wheel_surfaces.resize(2);
        auto& hits = w.wheel_surfaces[0];
        auto& r = w.racers[0];
        auto& body = w.physics[0];
        r.pos_y = 5;
        r.airborne = 0;
        body.rear_point = {25569.75, 25601.25};
        body.front_point = {25632.5, 25599.5};
        int active, distance;
        u32 seed;
        while (std::cin >> hits[2].hit.material >> hits[3].hit.material >> hits[0].hit.material >>
               hits[1].hit.material >> r.rear_slip_angle >> body.front_slip_angle >> r.speed_metric >>
               r.skid_ticks >> active >> w.settings.tire_smoke_enabled >> w.settings.skid_marks_enabled >>
               distance >> r.yaw >> r.roll >> seed) {
            s.skid_cursor = 699;
            w.ai_random = seed;
            s.particle_pool.fill({});
            body.trails = {};
            for (auto& trail : body.trails) {
                trail.active = active;
                trail.x = 25600 - distance;
                trail.z = 25600;
            }
            check(w.update_skids(lisa, 0));
            std::cout << s.skid_cursor << ' ' << w.ai_random;
            for (const auto& trail : body.trails) {
                std::cout << ' ' << trail.active;
                for (auto v : trail.edge_x) std::cout << ' ' << v;
                std::cout << ' ' << trail.y;
                for (auto v : trail.edge_z) std::cout << ' ' << v;
                std::cout << ' ' << trail.x << ' ' << trail.z;
            }
            for (std::size_t i = 699; i != s.skid_cursor; i = (i + 1) % 700) {
                check(s.skids[i].runtime_state != 0);
                BinaryReader mesh(std::span(s.skid_geometry).subspan(i * 196, 196));
                for (int j = 0; j < 46; ++j) {
                    i32 value;
                    check(mesh.read_i32_le(value));
                    std::cout << ' ' << value;
                }
            }
            for (auto& puff : s.particle_pool) {
                if (!puff.lifetime) break;
                for (auto v : puff.position) std::cout << ' ' << v;
                for (auto v : puff.velocity) std::cout << ' ' << v;
                std::cout << ' ' << puff.drag << ' ' << puff.frame_step << ' ' << puff.size << ' '
                          << puff.growth << ' ' << puff.lifetime;
            }
            std::cout << '\n';
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::rays) {
        i32 x{}, y{}, z{};
        while (std::cin >> x >> y >> z) {
            check(w.raycast(lisa, x, y, z));
            const auto& hit = w.ray_result;
            std::cout << hit.material;
            for (auto v : hit.normal_or_offset)
                std::cout << ' ' << v;
            for (auto& point : hit.vertices)
                for (auto v : point)
                    std::cout << ' ' << v;
            std::cout << ' ' << i32(hit.object.value) << ' ' << hit.section << ' ' << hit.kind << '\n';
        }
        return;
    }
    check(!w.raycast(lisa, -1024, 0, 0));
    check(!w.raycast(lisa, 0, 0, 52000));
    check(w.sample_wheels(lisa, 0));
    check(lisa.textures.sheets.size() >= 9);
    for (int slot = 0; slot < 9; ++slot) {
        auto& sheet = lisa.textures.sheets[slot];
        check(sheet.mip_level(0).size() % 65536 == 0);
        check(sheet.mip_level(2).size() == sheet.mip_level(0).size());
        if (slot == 1 || slot == 5) {
            const auto raw = slot == 1 ? 393280u : 32768u;
            const auto page = sheet.mip_level(0);
            check(page.size() == ((raw + 65535u) & ~65535u));
            check(std::all_of(page.begin() + raw, page.end(), [](u8 value) { return value == 0; }));
        }
        check(!sheet.mip_level(0).empty() && sheet.has_mipmaps() == (slot == 0 && detail));
    }
    auto& s = w.scene;
    check(s.vehicles.size() == 2 && s.arrows.size() == 2 && s.object_count > 15);
    check(s.skids.size() == 700 && s.scenery_particles.size() == 200);
    check(s.weather.objects.size() == (index == 0 || index == 4 ? 18u : 0u));
    check(s.weather.sound_samples[1] == (index == 0 ? 0 : index == 1 ? 2 : -1));
    for (int section = -125; section <= 125; ++section) {
        s.weather.update_bounds(index, 0, 1, section);
        check(s.weather.active[0] == ((index == 0 && section >= 46 && section <= 119) ||
                                      (index == 4 && std::abs(section) >= 29 && std::abs(section) <= 99) ||
                                      (index == 1 && std::abs(section) >= 1 && std::abs(section) <= 29)));
    }
    // Isolate the requested particle producer and its random stream.
    if (output == Output::pursuit || output == Output::fragments || output == Output::smoke)
        s.environment.clear();
    if (output == Output::pursuit) {
        s.particles.clear();
        s.checkpoints.clear(); // Countdown lights share the trail particle pool.
        w.settings.game_mode = 3;
        w.timing.delta = 1.1;
        w.timing.countdown = -1;
        w.racers[0].current_standing_rank = 1;
        w.racers[1].current_standing_rank = 2;
        for (int seed = 0; seed < 64; ++seed) {
            w.ai_random = seed;
            w.emitter_accumulator = 0;
            s.particle_pool.fill({});
            w.pursuit.remaining = seed % 2 + 1;
            auto& r = w.racers[seed % 2];
            r.vel_x = 1.25;
            r.vel_z = -.875;
            check(w.update_emitters(lisa));
            std::cout << w.models.at(w.players[seed % 2].car_model_id).bounds[0] << ' ' << w.ai_random;
            for (const auto& p : s.particle_pool) {
                if (!p.lifetime) continue;
                for (auto v : p.position) std::cout << ' ' << v;
                for (auto v : p.velocity) std::cout << ' ' << v;
                for (auto v : {p.drag, p.gravity, p.texture, p.frame, p.frame_step, p.size, p.growth})
                    std::cout << ' ' << v;
                for (auto v : p.vertex) std::cout << ' ' << v;
                for (auto v : p.rotation) std::cout << ' ' << v;
                std::cout << ' ' << p.age << ' ' << p.lifetime;
            }
            std::cout << '\n';
        }
        s.particle_pool.fill({});
        for (int state = 0; state < 5; ++state) {
            w.emitter_accumulator = 0;
            w.pursuit.remaining = 2;
            w.timing.countdown = state == 0 ? 0 : -1;
            w.settings.game_mode = state == 1 ? 1 : 3;
            w.racers[1].wrecked = state == 2;
            w.racers[1].rolling = state == 3;
            w.racers[1].has_quit_or_finished = state == 4;
            check(w.update_emitters(lisa) && !s.particle_pool[0].lifetime);
        }
        auto& victim = w.racers[1];
        victim.has_quit_or_finished = 0;
        victim.road_section_index = 1;
        w.racers[0].completed_laps = 1;
        check(w.update_elimination() == 1 && victim.eliminated);
        check(s.particle_pool[0].kind == RaceParticle::Kind::wreck && s.particle_pool[0].drag == 1);
        check(s.particle_pool[0].lifetime == 80 && !s.particle_pool[1].lifetime);
        for (int step = 0; step < 100; ++step) {
            check(w.advance_particles(lisa));
            if (step == 0) check(victim.wreck_sound && s.particle_pool[1].kind == RaceParticle::Kind::flare);
            if (step == 60) check(victim.return_sound);
            check(!s.vehicles[1].body.runtime_state && !victim.reset_to_road);
        }
        check(s.particle_pool[0].age == 79 && victim.wrecked);
        return;
    }
    if (output == Output::trails) {
        w.sounds.cars.resize(1);
        auto& car = w.racers[0];
        car.pos_x = 25000;
        car.pos_z = 25500;
        int fill, age, mode, drag;
        u32 seed;
        while (std::cin >> seed >> fill >> age >> mode >> drag) {
            RaceParticle part;
            part.kind = RaceParticle::Kind::debris;
            part.position = {25000*1024, 4025, 25500*1024};
            part.velocity = {-2099200, 511, 2099200};
            part.drag = drag;
            part.gravity = -90;
            part.rotation = {3600*1024-1, 0, 3600*1024};
            part.spin = {1, -1, 1};
            part.material = 197;
            part.fiery_trail = mode;
            part.lifetime = age+1;
            if (age) {
                s.particle_pool[2] = part;
                check(w.advance_debris(lisa, 2));
            }
            RaceParticle occupied;
            if (fill) {
                occupied.kind = RaceParticle::Kind(fill);
                occupied.lifetime = 40;
            }
            s.particle_pool.fill(occupied);
            part.age = age;
            s.particle_pool[2] = part;
            w.sounds.debris_sounds.clear();
            w.ai_random = seed;
            check(w.advance_debris(lisa, 2));
            const auto& updated = s.particle_pool[2];
            check(!updated.lifetime && !s.scenery_particles[2].runtime_state);
            for (auto pos : w.sounds.debris_sounds) check(pos[0] == 25000 && pos[1] == 25500);
            std::cout << w.ai_random << ' ' << w.sounds.debris_sounds.size() << ' '
                      << int(s.particle_pool[0].lifetime && s.particle_pool[0].kind == RaceParticle::Kind::smoke);
            for (auto v : updated.rotation) std::cout << ' ' << v;
            for (auto v : updated.velocity) std::cout << ' ' << v;
            std::cout << '\n';
        }
        return;
    }
    if (output == Output::fragments) {
        auto& r = w.racers[0];
        r.pos_x = 25000;
        r.pos_y = index == 1 ? 125 : 10;
        r.pos_z = 25500;
        r.airborne = 0;
        w.ai_random = 219;
        if (index == 1) {
            s.particles = {{0, 302, 0, 0}};
            s.placements[0].position = {25000, 125, 25500};
            w.timing.delta = 1.1;
            check(w.update_emitters(lisa));
        } else {
            w.apply_terrain(0, 1);
        }
        const auto& part = s.particle_pool[0];
        check(part.kind == RaceParticle::Kind::debris);
        const int life = part.lifetime;
        check(life == (index == 1 ? 60 : 30));
        for (int step = 0; step < life; ++step) {
            for (auto v : part.position) std::cout << v << ' ';
            for (auto v : part.velocity) std::cout << v << ' ';
            for (auto v : {part.drag, part.gravity}) std::cout << v << ' ';
            for (auto v : part.rotation) std::cout << v << ' ';
            for (auto v : part.spin) std::cout << v << ' ';
            std::cout << part.material << ' ' << part.texture - 4 << ' ' << part.fiery_trail
                      << ' ' << part.age << ' ' << part.lifetime << ' ';
            check(w.advance_particles(lisa));
            const auto& d = s.scenery_particles[0];
            check(bool(d.runtime_state) == (step + 1 < life));
            for (auto v : d.position) std::cout << v << ' ';
            for (auto v : d.parameter) std::cout << v << ' ';
            BinaryReader mesh(lisa.spatial_objects.at(d.object.value).binding.mesh);
            for (int i = 0; i < 21; ++i) {
                i32 word;
                check(mesh.read_i32_le(word));
                std::cout << word << ' ';
            }
            std::cout << w.ai_random;
            for (const auto& child : s.particle_pool) {
                if (!child.lifetime || child.kind != RaceParticle::Kind::smoke || child.age != 1) continue;
                std::cout << ' ' << child.velocity[1] << ' ' << child.texture << ' ' << child.frame_step
                          << ' ' << child.lifetime;
            }
            std::cout << '\n';
        }
        return;
    }
    if (output == Output::water) {
        auto& r = w.racers[0];
        auto& car = s.vehicles[0];
        t.sequence[2].forward = {0, 1.0};
        t.placements.objects[0] = {0, 0, 0, 0, 0};
        std::vector<u8> mesh(88);
        BinaryWriter out(mesh);
        for (int n : {3, 1, 0, 0, 0, 100, 0, 0, 0, 0, 100, 0, 0, 1, 2})
            check(out.write_i32_le(n));
        t.meshes = std::move(mesh);
        r.road_section_index = 0;
        r.pos_x = 10;
        r.pos_y = 20;
        r.pos_z = 30;
        r.ground_y = 15;
        r.airborne = 1;
        r.yaw = .5;
        w.ai_random = 12345;
        w.wheel_surfaces[0][0].hit.material = 101;
        const int landing_volume = w.step_vertical(0, 15);
        check(r.submerged && !r.wrecked && landing_volume);
        auto& job = s.particle_pool[0];
        check(job.kind == RaceParticle::Kind::water);
        std::cout.precision(17);
        for (int tick = 0; tick < 80; ++tick) {
            check(w.advance_particles(lisa));
            check(car.body.runtime_state == int(tick == 79) && r.splash_sound && !r.wreck_sound);
            std::cout << job.age << ' ' << r.reset_to_road << ' ' << w.ai_random << ' '
                      << r.pos_x << ' ' << r.pos_y << ' ' << r.pos_z << ' ' << r.yaw << '\n';
            if (tick >= 31) continue;
            for (int i = 1; i <= 12; ++i) {
                const auto& panel = s.particle_pool[i];
                const auto& obj = s.scenery_particles[i];
                check(panel.kind == RaceParticle::Kind::splash && obj.runtime_state == int(tick < 30));
                check(bool(panel.lifetime) == (tick < 30));
                const auto& binding = lisa.spatial_objects.at(obj.object.value).binding;
                check(binding.texture_sheet == 3);
                BinaryReader reader(binding.mesh);
                for (auto v : obj.position) std::cout << v << ' ';
                for (int j = 0; j < 36; ++j) {
                    i32 v;
                    check(reader.read_i32_le(v));
                    std::cout << v << ' ';
                }
                std::cout << panel.frame << ' ' << panel.age << '\n';
            }
        }
        check(!job.lifetime && !r.in_wreck() && r.reset_to_road && r.return_sound);
        return;
    }
    if (output == Output::tumble) {
        auto& r = w.racers[0];
        const auto& car = s.vehicles[0];
        t.sequence[2].forward = {0, 1.9};
        t.placements.objects[0] = {0, 0, 100, 20, 300};
        std::vector<u8> mesh(88);
        BinaryWriter out(mesh);
        for (int n : {3, 1, 0, 0, 0, 30, 0, 0, 0, 0, 30, 0x100000, 0, 1, 2})
            check(out.write_i32_le(n));
        t.meshes = std::move(mesh);
        r.road_section_index = 0;
        r.pos_x = 100;
        r.pos_y = 50;
        r.pos_z = 200;
        r.pitch = r.roll = 0;
        r.yaw = -.5;
        w.ai_random = 12345;
        w.apply_terrain(0, 304);
        check(r.rolling && !r.wrecked);
        auto& job = s.particle_pool[0];
        check(job.kind == RaceParticle::Kind::tumble && job.lifetime == 80);
        std::cout.precision(17);
        for (int step = 0; step < 80; ++step) {
            check(w.advance_particles(lisa));
            check(r.turbo_charge == 100 && !r.turbo_active && !r.wreck_sound);
            check(car.body.runtime_state == int(step < 30 || step == 79));
            check(car.shadow.runtime_state == car.body.runtime_state);
            check(car.projection.runtime_state == car.body.runtime_state);
            for (const auto& wheel : car.wheels) check(wheel.runtime_state == car.body.runtime_state);
            int spawned = 0;
            for (auto& p : s.particle_pool)
                if (p.kind == RaceParticle::Kind::orbit && p.age == 1) ++spawned;
            std::cout << job.age << ' ' << r.reset_to_road << ' ' << w.ai_random << ' ' << spawned
                      << ' ' << r.pos_x << ' ' << r.pos_y << ' ' << r.pos_z << ' ' << r.yaw << ' '
                      << r.pitch << ' ' << r.roll << ' ' << r.wreck_origin[0] << ' ' << r.wreck_origin[2]
                      << '\n';
        }
        check(!job.lifetime && r.reset_to_road && !r.rolling && r.return_sound);
        return;
    }
    if (output == Output::recovery) {
        auto& r = w.racers[0];
        auto& car = s.vehicles[0];
        auto& wheels = w.wheel_surfaces[0];
        for (auto& wheel : wheels)
            wheel.hit.material = 90;
        r.airborne = 1;
        for (int n = 0; n < 7; ++n)
            check(!w.update_offroad(0));
        r.airborne = 0;
        for (int n = 0; n < 5; ++n)
            check(!w.update_offroad(0));
        wheels[1].hit.material = 40;
        check(!w.update_offroad(0) && r.offroad_ticks == 0);
        wheels[1].hit.material = 90;
        for (int n = 0; n < 5; ++n)
            check(!w.update_offroad(0));
        check(w.update_offroad(0) && !r.wrecked);
        RaceParticle existing_wreck{};
        existing_wreck.kind = RaceParticle::Kind::wreck;
        existing_wreck.lifetime = 80;
        s.particle_pool.fill(existing_wreck);
        check(!w.begin_wreck(0) && r.wrecked);
        s.particle_pool.fill({});
        r.wrecked = false;

        constexpr double previous_speed = 132;
        r.speed_metric = previous_speed;
        check(w.begin_wreck(0) && r.wrecked);
        check(r.speed_metric == previous_speed);
        auto wreck = s.particle_pool[0];
        check(wreck.kind == RaceParticle::Kind::wreck && wreck.lifetime == 80);
        // Exercise the whole pool on the real track before substituting the fixture mesh.
        r.road_section_index = 87;
        auto visible = [&](RaceParticle::Kind kind) {
            int count = 0;
            for (std::size_t i = 0; i < s.particle_pool.size(); ++i) {
                const auto& part = s.particle_pool[i];
                if (part.lifetime && part.kind == kind && s.scenery_particles[i].runtime_state) ++count;
            }
            return count;
        };
        for (int tick = 0; tick < 160; ++tick) {
            check(w.advance_particles(lisa));
            if (tick == 0) {
                check(visible(RaceParticle::Kind::debris) == 15);
                check(visible(RaceParticle::Kind::flare) == 1);
            }
            if (tick == 60) check(visible(RaceParticle::Kind::orbit) == 10);
            if (tick == 79) {
                check(!r.wrecked && r.reset_to_road && car.body.runtime_state);
                auto& motion = w.physics[0];
                motion.front_delta = {7, -4};
                motion.rear_delta = {8, 3};
                motion.lateral_velocity = -3.5;
                motion.smoothed_steering = .25;
                motion.drift_mode = true;
                r.rpm = 97.25;
                r.needle_angle = 173;
                r.skid_ticks = 19;
                w.cameras[0].terrain_offset = -35;
                w.ground.result.material = 350;
                check(w.reset_vehicle(lisa, 0) && !r.reset_to_road && r.recoveries == 1);
                check(r.rpm == 0 && r.needle_angle == 173 && r.skid_ticks == 0);
                check(w.cameras[0].terrain_offset == 0);
                check(motion.lateral_velocity == -3.5 && !motion.smoothed_steering && !motion.drift_mode);
                check(w.ground.result.material >= 0 && w.ground.result.material < 350);
                for (const auto& wheel : wheels)
                    check(wheel.cached_material == w.ground.result.material);
                motion.snapshot_midpoint();
                check(motion.midpoint_velocity[0] == 0 && motion.midpoint_velocity[1] == 0);
            }
        }
        for (const auto& object : s.scenery_particles)
            check(!object.runtime_state);
        r.wrecked = true;
        // Isolate the parent update using the same two-face placement as the Windows fixture.
        t.sequence[3].forward = {1, 1.25};
        t.placements.objects[1] = {0, 0, -25500, 20, -25300};
        std::vector<u8> mesh(132);
        BinaryWriter out(mesh);
        for (int n : {3, 2, 1, 6, 3, 4, 9, 6, 7, 12, 9, 0x27ffff, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0x280000})
            check(out.write_i32_le(n));
        t.meshes = std::move(mesh);
        r.road_section_index = 1;
        r.pos_x = -99.75;
        r.pos_y = 20.125;
        r.pos_z = 718.875;
        r.yaw = -.5;
        wreck.position = {-3100, 101, 5010};
        std::cout.precision(17);
        for (int tick = 0; tick <= 81; ++tick) {
            const bool blocked = tick == 79;
            r.has_quit_or_finished = tick >= 80;
            r.follow_finished = tick == 81;
            w.racers[1].pos_x = blocked ? 104 : 500;
            w.racers[1].pos_y = 260;
            w.racers[1].pos_z = 306;
            w.ai_random = 5000;
            s.particle_pool.fill({});
            check(w.advance_wreck(lisa, wreck));
            check(r.turbo_charge == 100 && r.turbo_active == 0);
            check(car.body.runtime_state == int(tick == 81) &&
                  car.shadow.runtime_state == car.body.runtime_state);
            for (auto& wheel : car.wheels)
                check(wheel.runtime_state == car.body.runtime_state);
            check(car.projection.runtime_state == car.body.runtime_state);
            const auto emitted = std::count_if(s.particle_pool.begin(), s.particle_pool.end(),
                                               [](const auto& part) { return part.lifetime != 0; });
            std::cout << wreck.age << ' ' << r.reset_to_road << ' ' << w.ai_random << ' ' << emitted << ' '
                      << r.pos_x << ' ' << r.pos_y << ' ' << r.pos_z << ' ' << r.yaw << ' '
                      << w.cameras[0].height_offset << '\n';
        }
        check(!r.wrecked && r.reset_to_road && !wreck.lifetime);
        return;
    }
    if (output == Output::contact) {
        auto& r = w.racers[0];
        auto& p = w.physics[0];
        std::cout.precision(17);
        for (int n : w.models[7].bounds) std::cout << n << ' ';
        std::cout << '\n';
        while (std::cin >> r.pos_x >> r.pos_y >> r.pos_z >> r.yaw >> r.speed_metric) {
            p.raised_terrain = false;
            r.ground_y = r.pos_y - 5;
            r.vel_y = r.pitch = r.roll = 0;
            check(w.sample_wheels(lisa, 0));
            for (const auto& wheel : w.wheel_surfaces[0]) std::cout << wheel.hit.material << ' ';
            check(w.update_contact(lisa, 0));
            for (const auto& wheel : w.wheel_surfaces[0]) std::cout << wheel.hit.material << ' ';
            std::cout << p.half_footprint << ' ' << p.check_wall << ' ' << p.raised_terrain << ' '
                      << r.ground_y << ' ' << r.pitch << ' ' << r.roll << '\n';
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::exhaust) {
        auto& r = w.racers[0];
        r.pos_x = 25010;
        r.pos_y = 20;
        r.pos_z = 25530;
        r.vel_x = 1;
        r.vel_z = 2;
        r.yaw = .1;
        r.pitch = .2;
        r.roll = .3;
        w.timing.countdown = -1;
        int model, action;
        while (std::cin >> model >> w.timing.elapsed >> w.physics[0].speed >> r.high_throttle >> action) {
            w.players[0].car_model_id = model;
            w.models.at(model).bounds[0] = -6;
            check(bool(std::cin >> r.turbo_active >> r.turbo_counter >> r.turbo_charge >> w.ai_random));
            w.update_turbo(0, action);
            const auto count = std::count_if(s.particle_pool.begin(), s.particle_pool.end(),
                                             [](const auto& p) { return p.lifetime != 0; });
            std::cout << count << ' ' << w.ai_random << ' ' << r.turbo_counter << '\n';
            for (int age = 0; age < 50; ++age) {
                check(w.advance_particles(lisa));
                for (int i = 0; i < count; ++i) {
                    const auto& d = s.scenery_particles[i];
                    const auto& obj = lisa.spatial_objects.at(d.object.value);
                    if (s.particle_pool[i].age != age + 1) continue;
                    check(obj.linked == bool(s.particle_pool[i].lifetime));
                    std::cout << obj.binding.texture_sheet;
                    for (int x : d.position) std::cout << ' ' << x;
                    for (int x : d.parameter) std::cout << ' ' << x;
                    BinaryReader mesh(obj.binding.mesh);
                    for (int j = 0; j < 14; ++j) {
                        i32 word;
                        check(mesh.read_i32_le(word));
                        std::cout << ' ' << word;
                    }
                    std::cout << '\n';
                }
            }
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::dirt) {
        auto& r = w.racers[0];
        r.pos_x = 25010.25;
        r.pos_y = -2.125;
        r.pos_z = 25496.5;
        r.vel_x = 1.75;
        r.vel_z = -7.125;
        auto& wheels = w.models[7].wheels;
        for (int i = 0; i < 4; ++i) {
            wheels[i].offset_x = std::array{-2, 5, -11, 7}[i];
            wheels[i].offset_z = std::array{9, -13, 4, -3}[i];
        }
        auto& hits = w.wheel_surfaces[0];
        while (std::cin >> r.speed_metric >> r.airborne >> r.yaw >> w.ai_random >> w.force_dirt >>
               hits[0].hit.material >> hits[1].hit.material >> hits[2].hit.material >> hits[3].hit.material) {
            r.dirt_contact = 99;
            w.wheel_particles(0);
            std::cout << w.ai_random << ' ' << r.dirt_contact << '\n';
            for (int age = 0; age < 60; ++age) {
                check(w.advance_particles(lisa));
                for (std::size_t i = 0; i < s.particle_pool.size(); ++i) {
                    const auto& p = s.particle_pool[i];
                    if (p.age != age + 1) break;
                    const auto& d = s.scenery_particles[i];
                    check(d.runtime_state == int(age < 59));
                    for (int x : d.position) std::cout << x << ' ';
                    for (int v : d.parameter) std::cout << v << ' ';
                    BinaryReader mesh(lisa.spatial_objects.at(d.object.value).binding.mesh);
                    for (int j = 0; j < 26; ++j) {
                        i32 word;
                        check(mesh.read_i32_le(word));
                        std::cout << word << ' ';
                    }
                    for (int x : p.position) std::cout << x << ' ';
                    for (int x : p.velocity) std::cout << x << ' ';
                    for (int x : p.rotation) std::cout << x << ' ';
                    std::cout << p.size << ' ' << p.lifetime << '\n';
                }
            }
            s.particle_pool.fill({});
        }
        check(std::cin.eof());
        RaceParticle dirt;
        dirt.kind = RaceParticle::Kind::dirt;
        dirt.position = {25000 * 1024, 0, 25500 * 1024};
        dirt.spin = {2048, 4096, 3072};
        dirt.size = 125952;
        dirt.lifetime = 5;
        for (int i = 0; i < 200; ++i) check(w.publish_particle(dirt));
        check(!w.publish_particle(dirt));
        check(w.advance_particles(lisa) && w.advance_particles(lisa));
        check(s.scenery_particles[0].parameter[0] == 2);
        std::vector<u8> table, shade, alpha(65536), frame(64000, 133);
        check(fs.read_file(base + ".TAB", table) && fs.read_file(base + ".SHD", shade));
        check(lisa.init_rasterizer_tables(320, 200));
        auto& pass = lisa.camera.render_pass_options;
        pass[0] = pass[1] = pass[2] = 0;
        lisa.visible_submeshes = {{s.scenery_particles[0].object, 0, 4, 4}};
        lisa.vertices.clear();
        for (int x = 160; x < 164; ++x)
            lisa.vertices.push_back({x * 256, 100 * 256, 4096});
        gfx::LisaRasterContext ctx{frame, {0, 0, 319, 199}, table, shade, shade, alpha};
        check(lisa.render_scene(ctx.clip) && lisa.execute_raster_commands(ctx));
        check(std::count(frame.begin(), frame.end(), 133) == 63996);
        for (int x = 160; x < 164; ++x) check(frame[32000+x] == shade.at(123 * 256 + 133));
        RaceParticle smoke;
        smoke.position = dirt.position;
        smoke.lifetime = 3;
        smoke.size = 153600;
        check(w.publish_particle(smoke) && w.advance_particles(lisa));
        check(s.scenery_particles[0].parameter[0] == 0 && s.scenery_particles[1].parameter[0] == 4);
        check(w.advance_particles(lisa) && w.advance_particles(lisa));
        for (auto& obj : s.scenery_particles) check(!obj.runtime_state);
        return;
    }
    if (output == Output::landing) {
        auto& r = w.racers[0];
        r.pos_y = -2.125;
        w.physics[0].front_point = {25610.25, 25596.5};
        w.physics[0].rear_point = {25587.5, 25608.25};
        int primary, fallback, model;
        while (std::cin >> primary >> fallback >> r.landing_impact >> model >> r.yaw >> w.ai_random) {
            w.players[0].car_model_id = model;
            w.wheel_surfaces[0][2].hit.material = primary;
            w.wheel_surfaces[0][3].hit.material = fallback;
            s.particle_pool.fill({});
            w.wheel_particles(0);
            std::cout << std::abs(w.models.at(model).wheels[0].offset_z) << ' ' << w.ai_random;
            for (const auto& p : s.particle_pool) {
                if (!p.lifetime) break;
                for (int x : p.position) std::cout << ' ' << x;
                for (int v : p.velocity) std::cout << ' ' << v;
                for (int n : {p.drag, p.gravity, p.texture, p.frame, p.frame_step, p.size, p.growth,
                              p.first_frame, p.age, p.lifetime}) std::cout << ' ' << n;
            }
            std::cout << '\n';
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::shapes) {
        int kind, slot, lifetime, width, height, drag, vx, step, variant;
        while (std::cin >> kind >> slot >> lifetime >> width >> height >> drag >> vx >> step >> variant) {
            s.set_projection(width, height);
            auto& p = s.particle_pool.at(slot);
            p = {};
            p.kind = RaceParticle::Kind(kind);
            p.lifetime = lifetime;
            p.texture = kind == 4 ? 6 : 4;
            p.position = {25000 * 1024 + 999, -2019, 25500 * 1024 + 5};
            p.velocity = {vx, 512, -vx};
            p.drag = drag;
            p.gravity = -90;
            p.frame_step = step;
            p.size = 125952;
            p.growth = -97;
            p.material = variant;
            if (kind == 1) {
                p.first_frame = variant;
                p.vertex = {11, -12, 13};
                p.rotation = {10, 20, 30};
            }
            if (kind == 8) p.spin = {9, -11, 13};
            if (kind == 11) {
                p.racer = variant;
                p.rotation = {-1, 359*1024 + 1, -361*1024};
                p.spin = {-10240, 11263, 10240};
            }
            const auto& obj = s.scenery_particles.at(slot);
            const int length = kind == 8 ? 104 : kind == 2 ? 32 : 56;
            for (int age = 0; age < lifetime; ++age) {
                if (kind == 11) {
                    auto& car = w.racers.at(variant);
                    car.pos_x = 25000.25 + age;
                    car.pos_y = -20.75 + age;
                    car.pos_z = 25500.5 - age;
                }
                check(w.advance_particles(lisa));
                std::cout << s.projection.width << ' ' << s.projection.height << ' '
                          << obj.runtime_state << ' ' << p.age << ' ' << p.lifetime << ' ' << p.size;
                for (auto v : obj.position) std::cout << ' ' << v;
                for (auto v : obj.parameter) std::cout << ' ' << v;
                if (kind == 11) {
                    for (auto v : p.rotation) std::cout << ' ' << v;
                } else {
                    for (auto v : p.position) std::cout << ' ' << v;
                    for (auto v : p.velocity) std::cout << ' ' << v;
                }
                for (int i = 0; i < length; ++i)
                    std::cout << ' ' << int(s.particle_geometry.at(slot * 800 + i));
                std::cout << '\n';
            }
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::smoke) {
        s.set_projection(screen_width, screen_height);
        auto& r = w.racers[0];
        r.pos_x = 25000;
        r.pos_y = 125;
        r.pos_z = 25500;
        w.settings.game_splitscreen = 0;
        w.ai_random = 1;
        if (index == 0) {
            w.physics[0].rear_point = {24980, 25510};
            w.wheel_surfaces[0][2].hit.material = -1;
            w.wheel_surfaces[0][3].hit.material = 14;
            r.speed_metric = 300;
            w.wheel_particles(0);
        } else if (index == 2) {
            r.crushed_ticks = 1;
            w.update_crush(0);
        } else {
            s.particles = {{0, index == 1 ? 302 : 305, 2, index == 1 ? 0 : 2}};
            s.placements[0].position = {25000, 125, 25500};
            w.timing.delta = 1.1;
            check(w.update_emitters(lisa));
        }
        const auto& p = s.particle_pool[0];
        const int lifetime = p.lifetime;
        check(lifetime == (index == 0 ? 100 : index == 1 ? 30 : index == 2 ? 50 : 20));
        std::vector<u8> table, shade, alpha(65536), frame(64000, 133);
        check(fs.read_file(base + ".TAB", table) && fs.read_file(base + ".SHD", shade));
        gfx::generate_transparency_table(alpha.data());
        check(lisa.init_rasterizer_tables(320, 200));
        for (int step = 0; step < lifetime; ++step) {
            for (int x : p.position) std::cout << x << ' ';
            for (int v : p.velocity) std::cout << v << ' ';
            for (int n : {p.drag, p.gravity, p.texture, p.frame, p.frame_step, p.size, p.growth,
                          p.first_frame, p.age, p.lifetime}) std::cout << n << ' ';
            check(w.advance_particles(lisa));
            const auto& d = s.scenery_particles[0];
            const auto& obj = lisa.spatial_objects.at(d.object.value);
            check(obj.linked == (step + 1 < lifetime) && obj.binding.texture_sheet == u32(p.texture));
            for (auto x : d.position) std::cout << x << ' ';
            BinaryReader mesh(obj.binding.mesh);
            for (int i = 0; i < 14; ++i) {
                i32 word;
                check(mesh.read_i32_le(word));
                std::cout << word << ' ';
            }
            std::cout << '\n';
            if (!step) {
                auto& pass = lisa.camera.render_pass_options;
                pass[0] = pass[1] = pass[2] = 0;
                lisa.visible_submeshes = {{d.object, 0, 1, 1}};
                lisa.vertices = {{160 * 256, 100 * 256, 4096}};
                gfx::LisaRasterContext ctx{frame, {0, 0, 319, 199}, table, shade, shade, alpha};
                check(lisa.render_scene(ctx.clip) && lisa.execute_raster_commands(ctx));
                check(std::count(frame.begin(), frame.end(), 133) < 64000);
            }
        }
        check(!p.lifetime);
        RaceParticle puff;
        puff.lifetime = 2;
        puff.size = 153600;
        puff.position = {28500*1024, 0, 25500*1024};
        check(!w.publish_particle(puff));
        w.settings.game_splitscreen = 1;
        w.racers[1].pos_x = 28500;
        w.racers[1].pos_z = 25500;
        for (int i = 0; i < 200; ++i) check(w.publish_particle(puff));
        check(!w.publish_particle(puff));
        check(w.advance_particles(lisa) && w.advance_particles(lisa));
        for (auto& obj : s.scenery_particles) check(!obj.runtime_state);
        return;
    }
    if (output == Output::footprints) {
        std::vector<int> placement_by_handle(lisa.spatial_objects.size(), -1);
        for (auto& source : s.particles) {
            if (source.kind == 305) source.phase = 2;
            placement_by_handle.at(s.placements.at(source.placement).object.value) = source.placement;
        }
        auto& r = w.racers[0];
        while (std::cin >> r.pos_x >> r.pos_y >> r.pos_z) {
            lisa.visible_objects.clear();
            std::cout << w.terrain_event(lisa, 0);
            for (auto handle : lisa.visible_objects) {
                const int placement = placement_by_handle.at(handle.value);
                if (placement >= 0) std::cout << ' ' << placement;
            }
            std::cout << '\n';
        }
        check(std::cin.eof());
        return;
    }
    if (output == Output::hazards) {
        auto& r = w.racers[0];
        int count = 0;
        for (auto& source : s.particles) {
            if (source.kind != 300 && source.kind != 302 && source.kind != 303 && source.kind != 305) continue;
            const auto pos = s.placements.at(source.placement).position;
            r.pos_x = pos[0];
            r.pos_y = pos[1];
            r.pos_z = pos[2];
            if (source.kind == 300) {
                // Some meshes have an opening at the descriptor origin.
                bool hit = false;
                for (int dx = -80; dx <= 80 && !hit; dx += 5) {
                    r.pos_x = pos[0] + dx;
                    hit = w.terrain_event(lisa, 0) == 300;
                }
                check(hit);
                w.physics[0].rear_point = {12, 22};
                s.particle_pool.fill({});
                w.apply_terrain(0, 300);
                const auto& part = s.particle_pool[0];
                check(r.wrecked && part.kind == RaceParticle::Kind::wreck && part.lifetime == 80);
                check(part.position == std::array<i32, 3>{12 * 1024, pos[1] * 1024, 22 * 1024});
                r.wrecked = false;
                r.pos_y += 1000;
                check(w.terrain_event(lisa, 0) == 0);
                ++count;
                continue;
            }
            if (source.kind == 305) {
                check(w.terrain_event(lisa, 0) == 0);
                source.phase = 2;
            }
            const int event = w.terrain_event(lisa, 0);
            check(event == (source.kind == 305 ? 1 : source.kind - 300));
            r.pos_y += 1000;
            check(w.terrain_event(lisa, 0) == 0);
            r.pos_y = pos[1];
            r.ground_y = r.pos_y;
            r.airborne = r.spin_ticks = r.crushed_ticks = 0;
            r.vel_y = 0;
            w.apply_terrain(0, event);
            if (event == 1) {
                check(r.spin_ticks == 1 && r.vel_y == -8);
                for (int step = 2; step <= 80; ++step) {
                    w.apply_terrain(0, 0);
                    r.ease_body_angles();
                    check(r.spin_ticks == step && int(r.body_roll) == int(step * .078 * 572.957795130822));
                }
                w.apply_terrain(0, 0);
                check(!r.spin_ticks && r.body_roll == 0 && r.roll == 0);
            } else if (event == 2) {
                check(r.airborne && r.bounce_sound && r.vel_y <= -4.5 && r.vel_y > -7.5);
            } else {
                check(r.crushed_ticks == 2);
            }
            ++count;
        }
        std::cout << count << '\n';
        return;
    }
    if (dump)
        std::cout << s.checkpoints.size() << ' ' << s.doppler.size() << ' ' << s.environment.size() << ' '
                  << s.particles.size() << ' ' << s.flares.size() << '\n';
    for (u32 i = 0; i < s.object_count; ++i) {
        const auto& obj = lisa.spatial_objects.at(i);
        const auto& b = obj.binding;
        check(!b.mesh.empty() && obj.linked == (i < s.arrows.front().object.value ||
                                                i >= s.object_count - s.weather.objects.size()));
        if (!dump) continue;
        std::cout << b.texture_sheet << ' ' << b.option_a << ' ' << b.option_b << ' ' << b.option_c << ' '
                  << obj.linked;
        for (auto v : obj.position)
            std::cout << ' ' << v;
        for (auto v : obj.parameter)
            std::cout << ' ' << v;
        std::cout << '\n';
    }
    for (auto& stream : t.animations.tracks)
        formats::prepare_pos_cyclic_deltas(stream);
    check(w.advance_scenery(lisa, 27));
    check(w.advance_scenery(lisa, 28));
    check(w.advance_scenery(lisa, 1000));
    for (const auto& stream : t.animations.tracks) {
        const auto& d = s.placements.at(stream.object_index);
        if (d.runtime_state == 1) {
            auto& obj = lisa.spatial_objects.at(d.object.value);
            check(obj.position == d.position);
            for (int k = 0; k < 3; ++k)
                check(obj.parameter[k] == u16(d.parameter[k]));
        }
        if (!dump) continue;
        std::cout << stream.current_frame;
        for (auto v : d.position)
            std::cout << ' ' << v;
        for (auto v : d.parameter)
            std::cout << ' ' << v;
        std::cout << '\n';
    }
    if (!dump) {
        auto& car = s.vehicles[0];
        const auto original = s.streams.at(car.wheel_streams[0]);
        const auto& bound = lisa.spatial_objects.at(car.wheels[0].object.value).binding.mesh;
        w.timing.active = true;
        auto& r = w.racers[0];
        if (output == Output::crush) {
            auto& other = w.racers[1];
            auto snapshot = [&] {
                std::vector<u8> result;
                auto append = [&](const auto& part) {
                    auto bytes = lisa.spatial_objects.at(part.object.value).binding.mesh;
                    result.insert(result.end(), bytes.begin(), bytes.end());
                };
                append(car.body);
                for (auto& wheel : car.wheels) append(wheel);
                return result;
            };
            auto intact = snapshot();
            other.pos_x = r.pos_x + 25;
            w.collide_cars();
            check(!r.crushed_ticks && !other.crushed_ticks);
            other.pos_x -= .125;
            other.pos_y = r.pos_y + 70;
            w.collide_cars();
            check(!r.crushed_ticks && !other.crushed_ticks);
            other.pos_y -= .125;
            w.collide_cars();
            check(!r.crushed_ticks && other.crushed_ticks == 1);
            other.crushed_ticks = 0;
            r.vel_y = -1;
            r.wheel_angle = 35;
            w.collide_cars();
            check(r.crushed_ticks == 1 && !other.crushed_ticks);
            check(w.move_vehicle(lisa, 0));
            auto changed = snapshot();
            check(intact != changed && intact.size() == changed.size());
            for (int i = 2; i <= 201; ++i) {
                w.update_crush(0);
                check(r.crushed_ticks == std::min(i, 200));
            }
            check(w.move_vehicle(lisa, 0) && snapshot() == changed);
            other.pos_x = r.pos_x + 30;
            r.wheel_angle = 0;
            w.update_crush(0);
            check(!r.crushed_ticks && r.vel_y == -7);
            check(w.move_vehicle(lisa, 0) && snapshot() == intact);
            for (const auto& wheel : w.models[7].wheels)
                std::cout << wheel.offset_x << ' ' << wheel.offset_z << ' ';
            std::cout << '\n';
            for (const auto* bytes : {&intact, &changed})
                std::cout.write(reinterpret_cast<const char*>(bytes->data()), bytes->size());
            return;
        }
        if (output == Output::attachment) {
            auto mesh = lisa.spatial_objects.at(car.projection.object.value).binding.mesh;
            auto emit = [&] {
                check(mesh.size() == 140 && mesh.data() == s.streams.at(car.projection_stream).data());
                std::cout.write(reinterpret_cast<const char*>(mesh.data()), mesh.size());
            };
            emit();
            int width, height;
            while (std::cin >> width >> height >> r.vel_x >> r.vel_z >> r.previous_dx >> r.previous_dz >>
                   r.yaw >> r.lateral_lean >> r.longitudinal_lean >> r.pitch >> r.roll >> r.body_pitch >> r.body_roll) {
                s.set_projection(width, height);
                r.damp_body();
                s.update_attachment_size(0);
                check(w.move_vehicle(lisa, 0));
                emit();
            }
            check(std::cin.eof());
            return;
        }
        r.body_pitch = 37;
        r.body_roll = -21;
        for (int angle : {-35, -10, 0, 15, 40, 0}) {
            r.wheel_angle = angle;
            check(w.move_vehicle(lisa, 0));
            if (output == Output::wheels) {
                for (int j = 0; j < 2; ++j) {
                    const auto& wheel = w.models[7].wheels[j];
                    BinaryReader in(
                        lisa.spatial_objects.at(car.wheels[j].object.value).binding.mesh.subspan(8));
                    std::cout << angle << ' ' << j << ' ' << wheel.offset_x << ' ' << wheel.offset_z;
                    for (auto v : wheel.mesh.vertices) {
                        i32 x{}, y{}, z{};
                        check(in.read_i32_le(x) && in.read_i32_le(y) && in.read_i32_le(z) && y == v.y);
                        std::cout << ' ' << v.x - wheel.offset_x << ' ' << v.z - wheel.offset_z << ' ' << x
                                  << ' ' << z;
                    }
                    std::cout << '\n';
                }
            }
            check(car.body.parameter[0] == 37 && car.projection.parameter[2] == -21);
            check(std::equal(original.begin(), original.end(), bound.begin(), bound.end()) == (angle == 0));
        }
    }
    auto old = s.object_count;
    t.name = "MISSING";
    check(!w.setup_scene(fs, lisa, palette) && s.object_count == old && lisa.spatial_objects.at(0).linked);
}
void texture_group_bounds() {
    TrackData track;
    track.index = 0;
    RaceScene scene;
    scene.placements.resize(1);
    scene.placements[0].object.value = 0;
    track.placements.objects.push_back({0, 250});
    track.meshes.resize(8 + 44 * 4);
    BinaryWriter writer(track.meshes);
    check(writer.write_i32_le(0) && writer.write_i32_le(4));
    // Two markers for the first cell, one for the next layer, then a
    // non-group opcode. Both bounds of the first cell are inclusive.
    for (int i : {0, 0, 1, 2}) {
        int x = i * 0x4000;
        for (int v : {i == 2 ? 20 : 17, 0, 1, 2, x, 0, x + 0x4000, 0, x, 0x4000, i * 65536})
            check(writer.write_i32_le(v));
    }
    check(scene.bind_texture_groups(track));
    check(scene.texture_groups.size() == 1);
    const auto& group = scene.texture_groups.front();
    check(group.layers.size() == 3 && group.items == std::vector<u32>{8, 52, 0, 0, 96, 0});
    const auto original = track.meshes;
    scene.texture_ticks = 17;
    scene.tick_textures(track);
    check(scene.texture_ticks == 0 && group.current == 2 && group.previous == 1);
    check(detail::read_le_raw<u32>(track.meshes.data() + 96 + 40) == 0);
    for (int i = 0; i < 12; ++i) scene.tick_textures(track);
    check(track.meshes == original);
    track.meshes.resize(8 + 44 * 3 - 1);
    check(!scene.bind_texture_groups(track));
    check(scene.texture_groups.empty());
    track.placements.objects[0].submesh_offset = -1;
    check(!scene.bind_texture_groups(track));
    track.placements.objects[0].submesh_offset = 0;
    track.meshes[8] = 16;
    check(scene.bind_texture_groups(track) && scene.texture_groups.empty());
    scene.tick_textures(track);
    check(scene.texture_ticks == 1);
}
void pos_cycles() {
    formats::PosTrack stream;
    int failed;
    while (std::cin >> stream.frame_count >> stream.current_frame >> failed) {
        check(stream.frame_count > 0 && stream.frame_count <= 100000 && stream.current_frame >= 0 &&
              stream.current_frame <= stream.frame_count);
        stream.frames.resize(stream.frame_count);
        for (auto& f : stream.frames)
            check(bool(std::cin >> f.pos_x >> f.pos_y >> f.pos_z >> f.rot_x >> f.rot_y >> f.rot_z));
        formats::prepare_pos_cyclic_deltas(stream);
        for (const auto& f : stream.frames)
            std::cout << f.pos_x << ' ' << f.pos_y << ' ' << f.pos_z << ' '
                      << f.rot_x << ' ' << f.rot_y << ' ' << f.rot_z << '\n';
        std::array<i32, 3> position{25600, -127, 25600}, angles{};
        struct Target {
            i32* current;
            int fail;
            int moved_at;
        } target{&stream.current_frame, failed, -1};
        for (int i = 0; i <= stream.frame_count; ++i) {
            target.moved_at = -1;
            rd_pos_step(stream.frames.data(), stream.frame_count, &stream.current_frame,
                        position.data(), angles.data(), &target,
                        [](void* p) {
                            auto& t = *static_cast<Target*>(p);
                            t.moved_at = *t.current;
                            return t.fail;
                        },
                        [](const char* text) { std::cout << text; });
            std::cout << target.moved_at << ' ' << stream.current_frame;
            for (auto value : position) std::cout << ' ' << value;
            for (auto value : angles) std::cout << ' ' << value;
            std::cout << '\n';
        }
    }
    check(std::cin.eof());
}

struct AssetTrace final : hal::IFileSystem {
    headless::PosixCaseInsensitiveVfs assets{"build/port-assets/data"};
    mutable std::vector<std::string> paths;
    EngineContext* ctx = nullptr;
    mutable u32 free_handles = 0;
    mutable int initial_fonts = 0;
    int font_count() const {
        return std::count_if(ctx->fonts.fonts.begin(), ctx->fonts.fonts.end(),
                             [](const auto& f) { return f.in_use; });
    }
    int fail = 0;
    bool active = false, changing = false;
    bool request(std::string_view path) const {
        if (!active || !(path.starts_with("LEVELS/") || path == "CARS/CARS.MSH" ||
                         path == "CARS/CARS.PLC" || path.ends_with(".TEX") ||
                         (paths.size() >= 26 && (path.starts_with("FONTS/") || path.ends_with(".PIC")))))
            return true;
        if (paths.empty() && !path.ends_with(".COL")) return true;
        if (path == "FONTS/IGNITION.FNT") {
            free_handles = ctx->sprites.free_handle_count();
            initial_fonts = font_count();
        }
        paths.emplace_back(path);
        return int(paths.size()) != fail;
    }
    bool exists(std::string_view path) const override { return assets.exists(path); }
    bool file_size(std::string_view path, std::size_t& size) const override {
        if (changing) {
            size = 65537;
            return true;
        }
        return request(path) && assets.file_size(path, size);
    }
    bool read_file(std::string_view path, std::vector<u8>& bytes) const override {
        if (changing) {
            bytes.assign(path == "GENERAL/BOOM.TEX" ? 2 : 65539, 23);
            return true;
        }
        return request(path) && assets.read_file(path, bytes);
    }
    bool write_user_file(std::string_view, std::span<const u8>) override { return false; }
    std::vector<std::string> list_dir(std::string_view path) const override { return assets.list_dir(path); }
};

void asset_order(int track, int failure) {
    AssetTrace files;
    headless::FixedStepClock clock(16);
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &files;
    Engine game(ctx);
    formats::GstGhost ghost;
    ghost.track = track;
    ghost.records.resize(formats::kGstRecordCount);
    check(game.init());
    files.ctx = &ctx;
    files.fail = failure;
    files.active = true;
    const bool loaded = game.start_trial(formats::save_gst_ghost(ghost));
    check(loaded == !failure);
    for (const auto& path : files.paths) std::cout << path << '\n';
    if (failure) {
        check(!ctx.game.race_load_stage && ctx.world.load_error == files.paths.back());
        if (failure >= 27) {
            check(files.initial_fonts == files.font_count());
            check(files.free_handles == ctx.sprites.free_handle_count());
        }
        std::cout << "failed " << ctx.world.load_error << '\n';
    } else {
        check(ctx.game.race_load_stage == 2);
        const auto count = files.paths.size();
        check(count == 44);
        check(files.font_count() == files.initial_fonts + 9);
        for (const auto& group : ctx.world.instruments)
            for (auto id : group) {
                check(id >= 0 && ctx.fonts.fonts.at(id).in_use);
                const auto& f = ctx.fonts.fonts[id];
                std::cout << "font " << id << ' ' << f.in_use << ' ' << f.alignment << ' ' << f.field_08
                          << ' ' << f.is_proportional << ' ' << f.extra_spacing << ' ' << f.field_14
                          << ' ' << f.field_18 << ' ' << f.height << ' ' << f.spacing;
                for (auto present : f.glyph_present) std::cout << ' ' << int(present);
                for (auto width : f.widths) std::cout << ' ' << width;
                std::cout << '\n';
            }
        std::vector<u8> raw;
        const auto& staged = ctx.world.loading;
        const auto& raster = ctx.world.raster;
        check(files.assets.read_file(files.paths[26], raw) && raw == raster.bitmap_font.raw);
        const std::vector<u8>* sheets[] = {&raster.small_panel, &raster.normal_panel, &raster.wide_panel,
                                           &raster.wide_gears, &raster.signs[0], &raster.signs[1],
                                           &raster.signs[2], &staged.trophy_sheet};
        for (int i = 0; i < 8; ++i) {
            check(files.assets.read_file(files.paths[36 + i], raw));
            check(raw.size() == sheets[i]->size() + 846);
            check(std::equal(raw.begin() + 846, raw.end(), sheets[i]->begin()));
        }
        check(files.assets.read_file(files.paths[6], raw) && raw == staged.car_placements);
        check(files.assets.read_file(files.paths[7], raw) && raw == ctx.world.track.meshes);
        check(files.assets.read_file(files.paths[8], raw) && raw == staged.car_meshes);
        constexpr int slots[] = {0, 1, 3, 4, 5, 6, 7, 2};
        for (int i = 0; i < 8; ++i) {
            check(files.assets.read_file(files.paths[17 + i], raw));
            raw.resize((raw.size() + 65535) & ~std::size_t(65535));
            check(staged.pages[slots[i]] == raw);
        }
        for (int i = 0; i < 2; ++i) {
            clock.advance();
            check(game.tick());
        }
        check(!ctx.game.race_load_stage && ctx.game.in_race);
        for (std::size_t i = count; i < files.paths.size(); ++i)
            check(std::find(files.paths.begin(), files.paths.begin() + count, files.paths[i]) ==
                  files.paths.begin() + count);
        for (const auto& page : ctx.world.loading.pages) check(page.empty());
        check(!raster.debug_coords.enabled);
        ctx.world.settings.screen_size = 1;
        ctx.world.raster.debug_coords = {1, -234.25, 1000.75, 45, -17.23, 0.81};
        ctx.world.timing.countdown = -1;
        for (int i = 0; i < 3; ++i) {
            clock.advance();
            check(game.tick());
        }
        const auto& pixels = ctx.primary_surface.pixels;
        std::vector<u8> expected(pixels.size());
        const auto& font = raster.bitmap_font.raw;
        RdBitmapHud target{expected.data(), expected.size(), raster.width, font.data(), font.size()};
        rd_debug_coords(&target, &raster.debug_coords);
        check(std::count(expected.begin(), expected.end(), 21) > 0);
        for (std::size_t i = 0; i < expected.size(); ++i)
            if (expected[i]) check(pixels[i] == expected[i]);
    }
    game.shutdown();
    std::cout << "end\n";
}

void page_lengths() {
    RaceLoading loading;
    AssetTrace files;
    files.changing = true;
    std::string error;
    check(loading.load_pages(files, "TEST.TEX", error));
    for (int i = 0; i < 8; ++i) {
        const auto& page = loading.pages[i];
        const auto used = i == 0 ? 65539 : i == 6 ? 2 : 65537;
        check(page.size() == 131072);
        check(std::all_of(page.begin(), page.begin() + used, [](u8 b) { return b == 23; }));
        check(std::all_of(page.begin() + used, page.end(), [](u8 b) { return b == 0; }));
    }
}

void pos_bounds() {
    RaceWorldState w;
    gfx::LisaSystem lisa;
    auto& track = w.track.animations.tracks.emplace_back();
    track.frame_count = 1;
    track.frames.resize(1);
    auto& object = w.scene.placements.emplace_back();
    check(w.advance_scenery(lisa, 28) && !track.current_frame);
    object.runtime_state = 1;
    track.current_frame = 2;
    check(!w.advance_scenery(lisa, 56));
    track.current_frame = 0;
    track.frames.clear();
    check(!w.advance_scenery(lisa, 84));
}

void weather_visual_ticks() {
    RaceWorldState world;
    world.racers.resize(1);
    gfx::LisaSystem lisa;
    hal::Palette256 palette{};
    auto& weather = world.scene.weather;
    weather.type = 3;
    weather.active[0] = true;

    // The wind voice ramp advances only on completed visual ticks.
    world.timing.delta = .75;
    check(world.update_emitters(lisa, nullptr, &palette));
    check(weather.views[0].volume == 0);
    world.timing.delta = 1.5;
    check(world.update_emitters(lisa, nullptr, &palette));
    check(weather.views[0].volume == 5000);
}

void hazard_height_order() {
    RaceWorldState world;
    world.racers.resize(1);
    world.physics.resize(1);
    world.racers[0].pos_x = world.racers[0].pos_z = 2600;

    gfx::LisaSystem lisa;
    check(lisa.init_spatial_grid(10240, 10240, 2));
    world.scene.placements.resize(2);
    auto& far = world.scene.placements[0];
    auto& near = world.scene.placements[1];
    far.position = {2600, 196, 2600};
    near.position = {2680, 0, 2600};
    const auto mesh = std::bit_cast<std::array<u8, 88>>(std::array<i32, 22>{
        3, 1, -20, 0, -20, 20, 0, -20, 0, 0, 20, 0, 0, 1, 2});
    world.scene.particles = {{0, 304}, {1, 304}};
    check(lisa.create_dynamic_object(far, {mesh, 0, 304}));
    check(lisa.create_dynamic_object(near, {mesh, 0, 304}));

    check(lisa.move_dynamic_object(far));
    check(world.terrain_event(lisa, 0) == 0);
    check(lisa.move_dynamic_object(near));
    check(world.terrain_event(lisa, 0) == 304);
    check(lisa.remove_object_from_cell(far) && lisa.move_dynamic_object(far));
    check(world.terrain_event(lisa, 0) == 0);
}

} // namespace
int main(int argc, char** argv) {
    if (argc == 1) {
        weather_visual_ticks();
        hazard_height_order();
    }
    if (argc == 2 && std::string_view(argv[1]) == "--water-spray") {
        RdWaterSpray car{10, 5, 20, 0, 0, {1., 2., 3., 4.}, {.5, .6, .7, .8}, 0, 0, 0, {}, {}};
        while (std::cin >> car.speed >> car.yaw >> car.controller >> car.airborne >> car.ticks) {
            for (auto& material : car.current) check(bool(std::cin >> material));
            for (auto& material : car.recent) check(bool(std::cin >> material));
            SceneryParticle packets[2]{};
            u32 seed = 12345;
            const int count = rd_water_spray(&car, &seed, packets);
            std::cout << car.ticks << ' ' << seed << ' ' << count;
            for (const auto material : car.recent) std::cout << ' ' << material;
            for (int i = 0; i < count; ++i) {
                const auto words = std::bit_cast<std::array<i32, 25>>(packets[i]);
                for (int field = 0; field < 14; ++field) std::cout << ' ' << words[field];
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pos") {
        pos_cycles();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--asset-order") {
        int track, failure;
        while (std::cin >> track >> failure) asset_order(track, failure);
        return 0;
    }
    if (argc == 1) page_lengths();
    if (argc == 1) pos_bounds();
    if (argc == 1) texture_group_bounds();
    const std::filesystem::path root = "build/port-assets/data";
    headless::PosixCaseInsensitiveVfs fs(root);
    if (argc == 2 && std::string_view(argv[1]) == "--shade") {
        std::vector<u8> memory(3 * 65536);
        int src, l, t, r, b, dst, x, y, lut, pitch, stride;
        while (std::cin >> src >> l >> t >> r >> b >> dst >> x >> y >> lut >> pitch >> stride) {
            for (int i = 0; i < 65536; ++i) {
                memory[i] = u8(i >> 8);
                memory[65536 + i] = u8(i);
                memory[131072 + i] = u8((i >> 8) * 7 + i * 3 + 11);
            }
            // Select the preceding lookup cell for each output after the first.
            if (dst == 131072 + 256)
                for (int i = 0; i < 200; ++i) memory[dst + i] = u8(i ? i - 1 : 201);
            auto valid = [&](int pos, i64 col, i64 row, int step) {
                const auto offset = i64(pos) + i32(u32(row) * u32(step) + u32(col));
                return offset >= 0 && offset < i64(memory.size());
            };
            check(src >= 0 && dst >= 0 && src < int(memory.size()) && dst < int(memory.size()));
            check(lut >= 0 && lut <= 131072 && i64(r) - l <= 640 && i64(b) - t <= 600);
            for (int row = t; row < b && r > l; ++row) {
                check(valid(src, l, row, pitch) && valid(src, r - 1, row, pitch));
                check(valid(dst, x, i64(y) + row - t, stride) &&
                      valid(dst, i64(x) + r - l - 1, i64(y) + row - t, stride));
            }
            Race_ShadeBlit(memory.data() + src, l, t, r, b, memory.data() + dst, x, y,
                           memory.data() + lut, pitch, stride);
            std::cout.write(reinterpret_cast<const char*>(memory.data()), memory.size());
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pause-layout") {
        PauseInput v{};
        v.measure = [](void*, const char* text, int slot) {
            return int(std::string_view(text).size()) * 9 + slot;
        };
        std::vector<u8> scratch(PAUSE_BYTES);
        while (std::cin >> v.width >> v.height >> v.language >> v.mode >> v.network >> v.trial
                        >> v.demo >> v.page >> v.credits >> v.selection >> v.prompt >> v.music >> v.track) {
            PauseLayout layout{};
            std::ranges::fill(scratch, 0xa5);
            check(rd_pause_layout(&v, &layout, scratch.data()));
            check(scratch[PAUSE_OFFSET - 1] == 0xa5);
            check(std::ranges::all_of(std::span(scratch).subspan(PAUSE_OFFSET), [](u8 b) { return !b; }));
            std::cout << layout.first_batch;
            for (int i = 0; i < layout.panels_used; ++i) {
                const auto& p = layout.panels[i];
                std::cout << ' ' << p.x << ' ' << p.cell << ' ' << p.width << ' ' << p.offset << ' ' << p.alternate;
            }
            for (int i = 0; i < layout.labels_used; ++i) {
                const auto& t = layout.labels[i];
                std::cout << ' ' << t.x << ' ' << t.y << ' ' << t.font << ' ' << t.alignment;
                for (unsigned char c : std::string_view(t.text)) std::cout << ' ' << int(c);
                std::cout << " 0";
            }
            for (int i = 0; i < layout.icons_used; ++i)
                std::cout << ' ' << layout.icons[i].x << ' ' << layout.icons[i].y;
            std::cout << ' ' << layout.left << ' ' << layout.top << ' ' << layout.rows << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--wheel-math") {
        std::cout.precision(17);
        double pos_x, pos_z, yaw, scale, lx, lz;
        int half;
        GroundResult hit{};
        while (std::cin >> pos_x >> pos_z >> yaw >> scale >> lx >> lz >> half >> hit.material >>
               hit.normal_or_offset[0] >> hit.normal_or_offset[1] >> hit.normal_or_offset[2] >>
               hit.vertices[0][0] >> hit.vertices[0][1] >> hit.vertices[0][2] >>
               hit.vertices[1][0] >> hit.vertices[1][1] >> hit.vertices[1][2]) {
            std::string speed_token;
            check(bool(std::cin >> speed_token));
            const auto point = project_wheel_point(pos_x, pos_z, yaw, scale, lx, lz);
            const auto height = wheel_plane_height(point.x, point.z, hit, half != 0, false);
            std::cout << point.x << ' ' << point.z << ' ' << height;
            if (speed_token != "nan") std::cout << ' ' << footprint_scale(std::stod(speed_token));
            else std::cout << " nan";
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--recovery-easing") {
        double fraction;
        while (std::cin >> fraction) {
            const double value = rd_recovery_ease(fraction);
            std::cout.write(reinterpret_cast<const char*>(&value), sizeof(value));
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--weather-fade") {
        u8 colors[768];
        for (int i = 0; i < 768; ++i) colors[i] = u8(137 * i + 23);
        int red, green, blue, mode;
        double factor;
        while (std::cin >> red >> green >> blue >> factor >> mode) {
            i32 mask[256];
            for (int i = 0; i < 256; ++i) mask[i] = mode == 2 ? 1 : i % 3 - 1;
            const auto* result = Race_FadePalette(colors, red, green, blue, factor, mode ? mask : nullptr);
            std::cout.write(reinterpret_cast<const char*>(result), sizeof(colors));
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--weather-bounds") {
        int type, track, view, split, section, first, second;
        while (std::cin >> type >> track >> view >> split >> section >> first >> second) {
            RaceWeather weather;
            weather.type = type;
            weather.active = {first != 0, second != 0};
            weather.update_bounds(track, view, split, section);
            std::cout << weather.active[0] << ' ' << weather.active[1] << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--resolution-palette") {
        int type, active, split, faces;
        while (std::cin >> type >> active >> split >> faces) {
            RaceWeather weather;
            weather.type = type;
            weather.active[0] = active;
            weather.meshes[0].resize(8);
            BinaryWriter mesh(weather.meshes[0]);
            mesh.write_i32_le(2 * faces);
            mesh.write_i32_le(faces);
            auto* colors = reinterpret_cast<u8*>(weather.clear_palette.data());
            for (int i = 0; i < 768; ++i) colors[i] = u8(137 * i + 23);
            hal::Palette256 palette{};
            weather.restore_resolution_palette(palette, split);
            std::cout.write(reinterpret_cast<const char*>(palette.data()), sizeof(palette));
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--weather-cells") {
        double px, py, pz;
        while (std::cin >> px >> py >> pz) {
            RaceWeather weather;
            weather.type = 1;
            weather.tick = 100;
            weather.active[0] = 0;
            weather.objects.resize(9);
            weather.meshes[0].resize(40000);
            RacerState car;
            car.pos_x = px;
            car.pos_y = py;
            car.pos_z = pz;
            hal::Palette256 palette{};
            u32 seed = 12345;
            weather.advance({&car, 1}, 0, -1, seed, palette, 320, 240);
            for (const auto& d : weather.objects)
                for (auto x : d.position) std::cout << x << ' ';
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--weather") {
        int type, active, done, pairs, tick;
        double finish, elapsed, phase, speed;
        while (std::cin >> type >> active >> done >> pairs >> tick >> finish >> elapsed >> phase >> speed) {
            RaceWeather weather;
            weather.type = type;
            weather.tick = tick;
            weather.active[0] = active;
            weather.views[0].phase = phase;
            weather.objects.resize(9);
            auto& mesh = weather.meshes[0];
            mesh.resize(40000);
            BinaryWriter data(mesh);
            data.write_i32_le(pairs * (type == 1 ? 4 : 2));
            data.write_i32_le(pairs * 2);
            RacerState car;
            car.has_quit_or_finished = done;
            car.pos_x = 100;
            car.pos_y = 200;
            car.pos_z = 300;
            car.speed_metric = speed;
            car.motion_heading = .3;
            hal::Palette256 palette{};
            u32 seed = 12345;
            weather.advance({&car, 1}, elapsed, finish, seed, palette, 320, 240);
            auto& v = weather.views[0];
            std::cout << weather.tick << ' ' << v.x << ' ' << v.y << ' ' << v.volume << ' ' << seed;
            for (const auto& d : weather.objects)
                for (auto x : d.position) std::cout << ' ' << x;
            BinaryReader words(mesh);
            for (int j = 0; j < 74; ++j) {
                int value;
                check(words.read_i32_le(value));
                std::cout << ' ' << value;
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 1 && !std::filesystem::exists(root)) return 0;
    if (argc == 1) {
        run(fs, 0, 0);
        run(fs, 1, 1);
    } else {
        check(argc == 3);
        int index = std::stoi(argv[1]);
        check(index >= 0 && index < 7);
        const std::string_view mode(argv[2]);
        if (mode == "--projection") run(fs, index, 1, Output::projection);
        else if (mode == "--sources" || mode == "--sources-low") run(fs, index, mode == "--sources", Output::sources);
        else if (mode == "--strikes") run(fs, index, 1, Output::strikes);
        else if (mode == "--lightning") run(fs, index, 1, Output::lightning);
        else if (mode == "--obstacles") run(fs, index, 1, Output::obstacles);
        else if (mode == "--checkpoints" || mode == "--checkpoints-low") run(fs, index, mode == "--checkpoints", Output::checkpoints);
        else if (mode == "--textures" || mode == "--textures-low") run(fs, index, mode == "--textures", Output::textures);
        else if (mode == "--skid-audio") run(fs, index, 1, Output::skid_audio);
        else if (mode == "--skids") run(fs, index, 1, Output::skids);
        else if (mode == "--water") run(fs, index, 1, Output::water);
        else if (mode == "--tumble") run(fs, index, 1, Output::tumble);
        else if (mode == "--pursuit") run(fs, index, 1, Output::pursuit);
        else if (mode == "--fragment-trails") run(fs, index, 1, Output::trails);
        else if (mode == "--fragments") run(fs, index, 1, Output::fragments);
        else if (mode == "--recovery") run(fs, index, 1, Output::recovery);
        else if (mode == "--contact") run(fs, index, 1, Output::contact);
        else if (mode == "--exhaust") run(fs, index, 1, Output::exhaust);
        else if (mode == "--shapes") run(fs, index, 1, Output::shapes);
        else if (mode == "--dirt") run(fs, index, 1, Output::dirt);
        else if (mode == "--landing") run(fs, index, 1, Output::landing);
        else if (mode == "--smoke" || mode == "--smoke-scale") {
            if (mode == "--smoke-scale") {
                int width = 0, height = 0;
                check(bool(std::cin >> width >> height));
                run(fs, index, 1, Output::smoke, width, height);
            } else run(fs, index, 1, Output::smoke);
        }
        else if (mode == "--footprints") run(fs, index, 1, Output::footprints);
        else if (mode == "--hazards") run(fs, index, 1, Output::hazards);
        else if (mode == "--grid-frames") run(fs, index, 0, Output::grid_frames);
        else if (mode == "--vehicle-frames") run(fs, index, 0, Output::frames);
        else if (mode == "--poses") run(fs, index, 1, Output::poses);
        else if (mode == "--crush") run(fs, index, 1, Output::crush);
        else if (mode == "--attachment") run(fs, index, 1, Output::attachment);
        else if (mode == "--wheels") run(fs, index, 1, Output::wheels);
        else if (mode == "--surface") run(fs, index, 1, Output::surface);
        else if (mode == "--rays") run(fs, index, 1, Output::rays);
        else run(fs, index, std::stoi(argv[2]), Output::scene);
    }
}
