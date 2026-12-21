#include <iomanip>
#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>

using namespace rd;
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("camera check failed");
}
void dump() {
    RaceWorldState w;
    w.track.sequence.assign(2, {{1, 0.25}, {1, 0.75}});
    w.track.attributes.resize(2);
    auto& r = w.racers.emplace_back();
    auto& c = w.cameras.emplace_back();
    while (std::cin >> w.timing.countdown >> r.yaw >> r.roll >> c.chase_camera_distance >>
           c.chase_target_height >> c.cam_height >> r.has_quit_or_finished >> r.road_section_index >>
           r.road_mode >> w.track.attributes[1].byte_16_23 >> r.wrecked >> r.follow_finished >>
           r.pitch_frozen >> c.elevation_smooth_offset) {
        w.camera_shake = true;
        c.cam_pos[0] = c.cam_pos[1] = c.cam_pos[2] = 0;
        c.reverse_pos = {};
        c.camera_yaw = r.yaw;
        c.reverse_yaw = r.yaw + 1;
        c.roll_offset = 10;
        c.camera_yaw_desired = r.yaw + 0.1;
        c.target_pitch = 0.05;
        c.reverse_desired = 3;
        c.terrain_offset = 20;
        r.pos_x = 100;
        r.pos_y = 50;
        r.pos_z = 200;
        r.speed_metric = 6;
        check(w.update_camera(0));
        std::cout << std::setprecision(17) << c.chase_camera_distance << ' ' << w.camera_shake;
        for (auto v : {c.cam_height, c.camera_yaw, c.reverse_yaw, c.roll_offset, c.elevation_smooth_offset,
                       c.converted_yaw, c.converted_reverse, c.cam_pos[0], c.cam_pos[1], c.cam_pos[2],
                       c.reverse_pos[0], c.reverse_pos[1], c.reverse_pos[2], c.camera_yaw_desired,
                       c.target_pitch, c.reverse_desired, c.terrain_offset})
            std::cout << ' ' << v;
        std::cout << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--panels") {
        RacerState car;
        double delta, countdown, elapsed;
        while (std::cin >> car.gear >> car.gear_frame >> car.turbo_active >> car.turbo_charge >>
               car.turbo_flash >> delta >> countdown >> elapsed) {
            car.update_panels(delta, countdown, elapsed);
            std::cout << std::setprecision(17) << car.gear_frame << ' ' << car.turbo_flash << ' '
                      << car.turbo_icon << ' ' << car.start_panel << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--signs") {
        RaceWorldState world;
        auto& car = world.racers.emplace_back();
        world.track.sequence.assign(2, {{0, 1.5707963267949}, {1, 3.5707963267949}});
        world.track.attributes.resize(2);
        int icon;
        while (std::cin >> car.road_section_index >> car.previous_section >> car.yaw >>
               car.wrong_way_timer >> world.timing.delta >> world.timing.countdown >>
               car.has_quit_or_finished >> icon >> car.sign_flash >> world.settings.difficulty_tier) {
            world.track.attributes[car.road_section_index < 0].byte_24_31 = icon;
            world.update_sign(0);
            std::cout << car.wrong_way_timer << ' ' << car.sign_flash << ' ' << car.sign_tile << '\n';
        }
        return 0;
    }
    RaceRasterTables raster;
    raster.signs.resize(56 * 56);
    raster.signs[42 * 56 + 42] = 12;
    raster.signs.back() = 13;
    std::vector<u8> frame(320 * 200, 7);
    for (auto x : {80, 160, 240}) {
        raster.draw_sign(frame, x, 15);
        check(frame[320 + x - 7] == 12 && frame[320 + x - 6] == 7 && frame[14 * 320 + x + 6] == 13);
    }
    if (argc == 2 && std::string_view(argv[1]) == "--dump") dump();
    raster.small_panel.assign(123 * 139, 0);
    raster.normal_panel.assign(227 * 271, 0);
    raster.small_panel[57 * 123 + 52] = 5;
    raster.small_panel[79 * 123 + 31] = 6;
    raster.normal_panel[238 * 227 + 123] = 8;
    RacerState car;
    car.gear = 1;
    car.turbo_charge = 100;
    car.update_panels(10, -1, 210);
    for (int left : {0, 160}) {
        raster.draw_panels(frame, left, left + 160, car);
        check(frame[163 * 320 + left + 147] == 5 && frame[122 * 320 + left + 148] == 6);
        check(frame[30 * 320 + left + 32] == 8 && frame[132 * 320 + left + 150] == 215);
        check(frame[131 * 320 + left + 150] == 7 && frame[156 * 320 + left + 150] == 7);
    }
    RaceWorldState w;
    auto& r = w.racers.emplace_back();
    auto& c = w.cameras.emplace_back();
    check(!w.update_camera(0));
    w.track.sequence.push_back({{0, 0}, {}});
    w.track.attributes.resize(1);
    c.chase_camera_distance = 400;
    check(w.update_camera(0));
    check(c.cam_pos[0] == -200 && c.reverse_pos[0] == 200 && c.cam_height == 200);
    r.road_section_index = -1;
    check(!w.update_camera(0));
}
