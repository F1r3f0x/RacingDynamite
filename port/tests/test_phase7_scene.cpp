#include "headless_backend.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace rd;
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("scene setup check failed");
}
enum class Output { none, scene, rays, wheels, attachment, crush, hazards, footprints };
void run(hal::IFileSystem& fs, int index, int detail, Output output = Output::none) {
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
    check(w.setup_vehicles(fs));
    for (int i = 0; i < 2; ++i) {
        auto& r = w.racers[i];
        r.pos_x = 25600 + i * 100;
        r.pos_y = 25.5;
        r.pos_z = 25600;
        r.pitch = -0.25;
        r.yaw = 1 + i;
        r.roll = 0.125;
    }
    gfx::LisaSystem lisa;
    hal::Palette256 palette{};
    check(w.setup_scene(fs, lisa, palette));
    check(fs.read_file(base + ".SRF", bytes) && formats::load_srf_file(bytes, t.surface));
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
        check(!sheet.mip_level(0).empty() && sheet.has_mipmaps() == (slot == 0 && detail));
    }
    auto& s = w.scene;
    check(s.vehicles.size() == 2 && s.arrows.size() == 2 && s.object_count > 15);
    check(s.skids.size() == 700 && s.scenery_particles.size() == 200);
    check(s.weather.objects.size() == (index == 0 || index == 4 ? 18u : 0u));
    check(s.weather.sound_samples[1] == (index == 0 ? 0 : index == 1 ? 2 : -1));
    for (int section = -125; section <= 125; ++section) {
        s.weather.update_bounds(0, section);
        check(s.weather.active[0] == ((index == 0 && section >= 46 && section <= 119) ||
                                      (index == 4 && std::abs(section) >= 29 && std::abs(section) <= 99) ||
                                      (index == 1 && std::abs(section) >= 1 && std::abs(section) <= 29)));
    }
    if (output == Output::footprints) {
        for (auto& source : s.particles)
            if (source.kind == 305) source.phase = 2;
        auto& r = w.racers[0];
        while (std::cin >> r.pos_x >> r.pos_y >> r.pos_z)
            std::cout << w.terrain_event(lisa, 0) << '\n';
        check(std::cin.eof());
        return;
    }
    if (output == Output::hazards) {
        auto& r = w.racers[0];
        int count = 0;
        for (auto& source : s.particles) {
            if (source.kind != 302 && source.kind != 303 && source.kind != 305) continue;
            const auto pos = s.placements.at(source.placement).position;
            r.pos_x = pos[0];
            r.pos_y = pos[1];
            r.pos_z = pos[2];
            if (source.kind == 305) {
                check(w.terrain_event(lisa, 0) == 0);
                source.phase = 2;
            }
            const int event = w.terrain_event(lisa, 0);
            check(event == (source.kind == 305 ? 1 : source.kind - 300));
            r.pos_y += 190;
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
            while (std::cin >> r.vel_x >> r.vel_z >> r.previous_dx >> r.previous_dz >> r.yaw >>
                   r.lateral_lean >> r.longitudinal_lean >> r.pitch >> r.roll >> r.body_pitch >> r.body_roll) {
                r.damp_body();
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
} // namespace
int main(int argc, char** argv) {
    const std::filesystem::path root = "build/port-assets/data";
    headless::PosixCaseInsensitiveVfs fs(root);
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
        if (mode == "--footprints") run(fs, index, 1, Output::footprints);
        else if (mode == "--hazards") run(fs, index, 1, Output::hazards);
        else if (mode == "--crush") run(fs, index, 1, Output::crush);
        else if (mode == "--attachment") run(fs, index, 1, Output::attachment);
        else if (mode == "--wheels") run(fs, index, 1, Output::wheels);
        else if (mode == "--rays") run(fs, index, 1, Output::rays);
        else run(fs, index, std::stoi(argv[2]), Output::scene);
    }
}
