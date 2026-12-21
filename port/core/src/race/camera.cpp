#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>

namespace rd {
namespace {
constexpr double pi = 3.1415926535898, turn = 2 * pi;
double follow(double& angle, double target) {
    auto difference = angle - target;
    if (difference > pi) difference -= turn;
    if (difference < -pi) difference += turn;
    angle -= difference * 0.125;
    if (angle >= turn) angle -= turn;
    if (angle <= 0) angle += turn;
    auto converted = 900 - angle * 572.957795130822;
    if (converted < 0) converted += 3600;
    if (converted > 3599) converted -= 3600;
    return converted;
}
} // namespace

bool RaceWorldState::update_camera(std::size_t index) {
    const auto& r = racers.at(index);
    auto& c = cameras.at(index);
    const auto section = r.road_section_index;
    auto step = section < 0 ? 0u - u32(section) : u32(section);
    if (step >= track.sequence.size()) return false;
    const auto& road = track.sequence[step];
    const auto& link = section < 0 ? road.alternate : road.forward;
    if (std::size_t(link.placement) >= track.attributes.size()) return false;
    const auto& attr = track.attributes[link.placement];
    c.region = attr.nibble_12_15;
    const auto divisor = timing.countdown < 0 ? 10. : 25.;
    if (!r.has_quit_or_finished || r.follow_finished) {
        const auto dx = std::cos(c.camera_yaw) * c.chase_camera_distance * 0.5;
        const auto dz = std::sin(c.camera_yaw) * c.chase_camera_distance * 0.5;
        c.cam_pos[0] = r.pos_x - dx;
        c.cam_pos[1] = r.pos_y;
        c.cam_pos[2] = r.pos_z - dz;
        c.reverse_pos = {r.pos_x + dx, r.pos_y, r.pos_z + dz};
        c.camera_yaw_desired = r.yaw;
        c.reverse_desired = r.yaw + pi;
        // Windows config +0xb0 takes racer +0x110, the third Lisa rotation.
        if (!r.pitch_frozen) c.target_pitch = r.roll;
    }
    if (r.wrecked || r.rolling)
        c.roll_offset += (150 - c.roll_offset) * (1. / 30);
    else
        c.roll_offset *= 0.98;
    c.converted_yaw = follow(c.camera_yaw, c.camera_yaw_desired);
    c.converted_reverse = follow(c.reverse_yaw, c.reverse_desired);
    const double angle = r.road_mode == 3 ? (road.forward.angle + road.alternate.angle) * 0.5 : link.angle;
    const double look =
        r.has_quit_or_finished ? 0. : (std::cos(((c.camera_yaw - angle) - pi * 0.5) * 2 + pi) + 1) * 50;
    double work = r.rolling ? 0. : c.target_pitch * 114.59155902616439;
    if (std::abs(c.elevation_smooth_offset) > 3600) camera_shake = false;
    c.elevation_smooth_offset += ((c.cam_height - c.chase_target_height - c.cam_pos[1]) * 0.5 + look * 3 +
                                  work - c.elevation_smooth_offset) /
                                 divisor;
    const int terrain = attr.byte_16_23;
    if (terrain < 1)
        work = 0;
    else if (terrain <= 10)
        work = -50 * terrain;
    else if (terrain <= 20)
        work = (terrain - 10) * 50;
    // Both comparisons run, including when the first adjustment overshoots.
    if (c.terrain_offset < work) c.terrain_offset += r.speed_metric * (1. / 3);
    if (c.terrain_offset > work) c.terrain_offset -= r.speed_metric * (1. / 3);
    c.cam_height +=
        (c.chase_target_height - ((-2 * look - c.cam_pos[1]) + c.terrain_offset + c.cam_height)) / divisor;
    c.cam_height = std::max(c.cam_height, c.cam_pos[1] + 200);
    // The x87 path keeps the binary64 rate in extended precision until
    // truncation. With zero lookahead a distance of 500 becomes 489.
    const long double distance = c.chase_camera_distance;
    c.chase_camera_distance = i32((400.L - 2 * look - distance) * 0.1 + distance);
    return true;
}

bool Engine::prepare_raster() {
    auto& w = ctx_.world;
    auto& tables = w.raster;
    const auto name = std::string(w.track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    if (!ctx_.services.vfs->read_file(base + ".TAB", tables.table) ||
        !ctx_.services.vfs->read_file(base + ".SHD", tables.shade) ||
        !ctx_.lisa.init_rasterizer_tables(320, 200)) {
        w.load_error = base + " raster tables";
        return false;
    }
    if (w.replay.ghost.records.empty()) {
        constexpr const char* fonts[] = {"FONTS/YELLOW_S.LFT",
                                         "FONTS/POS_S.LFT",
                                         "FONTS/SPEED_S.LFT",
                                         "BALTAZAR/DATA/RED_DARK.LFT",
                                         "BALTAZAR/DATA/RED_LITE.LFT",
                                         "BALTAZAR/DATA/RED_GREY.LFT",
                                         "BALTAZAR/DATA/BLUELITE.LFT",
                                         "FONTS/MINI.LFT",
                                         "FONTS/SMALL.LFT"};
        for (std::size_t i = 0; i < std::size(fonts); ++i) {
            w.hud_fonts[i] = ctx_.fonts.load(*ctx_.services.vfs, ctx_.sprites, fonts[i]);
            if (w.hud_fonts[i] < 0) {
                w.load_error = fonts[i];
                return false;
            }
            if (i >= 3) ctx_.fonts.fonts[w.hud_fonts[i]].is_proportional = 1;
        }
        auto load = [&](const char* name, int width, int height, std::vector<u8>& pixels) {
            std::vector<u8> bytes;
            formats::PicImage sheet;
            if (!ctx_.services.vfs->read_file(name, bytes) || !formats::load_pic_image(bytes, sheet) ||
                sheet.width != width || sheet.height != height) {
                w.load_error = name;
                return false;
            }
            pixels = std::move(sheet.pixels);
            return true;
        };
        std::vector<u8> trophies;
        if (!load("S_SIGNS.PIC", 56, 56, tables.signs) ||
            !load("S_PANGFX.PIC", 123, 139, tables.small_panel) ||
            !load("N_PANGFX.PIC", 227, 271, tables.normal_panel) || !load("POKAL.PIC", 207, 426, trophies))
            return false;
        // The four leagues use different rows and pivots in POKAL.PIC.
        constexpr int top[] = {0, 103, 197, 333};
        constexpr int widths[] = {61, 61, 69, 61};
        constexpr int heights[] = {103, 94, 136, 93};
        const auto tier = w.settings.difficulty_tier;
        const int width = widths[tier], height = heights[tier];
        for (int i = 0; i < 3; ++i) {
            const auto* image = trophies.data() + top[tier] * 207 + i * width;
            gfx::SpriteDesc trophy{nullptr,           width, height, 0, image, 207, (width / 2) * 256,
                                   (height / 2) * 256};
            tables.trophies[i] = tables.result_sprites->handle_op(&trophy, 0);
            if (!tables.trophies[i]) return false;
        }
    }
    tables.transparency.resize(65536);
    gfx::generate_transparency_table(tables.transparency.data());
    return true;
}

void ChaseCameraConfig::set_view(gfx::LisaCamera& camera, bool rear) const {
    const auto* point = rear ? reverse_pos.data() : cam_pos;
    camera.position = {point[0], cam_height + height_offset, point[2]};
    camera.rotation = {elevation_smooth_offset + pitch_base + roll_offset,
                       rear ? converted_reverse : converted_yaw, 0};
}

void RaceWorldState::begin_finish() {
    timing.finish = 0;
    results.angle = 3;
    results.debounce = 100;
}

void RaceWorldState::update_finish_leader() {
    const bool pursue = settings.game_mode == 3;
    int best = pursue ? 1 : int(racers.size()) + 1;
    int candidate = -1;
    for (std::size_t i = 0; i < racers.size(); ++i) {
        const auto& car = racers[i];
        if (car.has_quit_or_finished) continue;
        const int rank = car.current_standing_rank;
        if (pursue ? rank > best : rank < best) {
            best = rank;
            candidate = int(i);
        }
    }
    if (candidate < 0) {
        // The viewport discards the original routine's stale candidate here.
        results.angle = results.leader = 0;
    } else if (candidate == results.leader) {
        results.debounce = 0;
    } else if (++results.debounce > 20) {
        results.leader = candidate;
    }
}

void RaceWorldState::set_race_view(gfx::LisaCamera& camera, std::size_t view) const {
    if (!results.cinematic || (view && results.angle == 3)) {
        cameras[view].set_view(camera, racers[view].rear_view);
        return;
    }
    if (results.angle == 3) {
        cameras[results.leader].set_view(camera, true);
        return;
    }
    // Three fixed positions per course, in the order used by Race_RenderViewportFrame.
    struct Pose {
        float x, y, z, pitch, yaw;
    };
    static constexpr Pose flyby[] = {
        {27271.0f, 1380.0f, 24168.0f, 1.0f, 1.71000004f},
        {25496.0f, 685.0f, 29226.0f, 0.74000001f, 4.67000008f},
        {20893.0f, 930.0f, 21161.0f, 0.860000014f, 0.460000008f},
        {25763.0f, 2415.0f, 25466.0f, 1.09000003f, 3.95000005f},
        {25467.0f, 580.0f, 28550.0f, 0.639999986f, 4.51999998f},
        {27824.0f, 930.0f, 23659.0f, 0.810000002f, 5.86999989f},
        {29574.0f, -396.0f, 24628.0f, 1.10000002f, 0.810000002f},
        {30184.0f, -397.0f, 21494.0f, 0.949999988f, 5.84000015f},
        {23627.0f, -745.0f, 29066.0f, 0.819999993f, 4.9000001f},
        {19066.0f, 895.0f, 25362.0f, 0.949999988f, 2.42000008f},
        {25317.0f, 1035.0f, 21688.0f, 1.05999994f, 4.88000011f},
        {27566.0f, -220.0f, 32713.0f, 0.75999999f, 3.17000008f},
        {25187.0f, 245.0f, 24708.0f, 0.939999998f, 0.270000011f},
        {29237.0f, 155.0f, 23979.0f, 0.910000026f, 5.11000013f},
        {23877.0f, 1265.0f, 20036.0f, 1.02999997f, 2.3499999f},
        {26833.0f, 290.0f, 27697.0f, 0.779999971f, 0.280000001f},
        {21149.0f, 660.0f, 26885.0f, 0.870000005f, 0.409999996f},
        {19892.0f, 190.0f, 24149.0f, 0.75f, 5.03999996f},
        {26307.0f, 510.0f, 28597.0f, 0.879999995f, 4.71000004f},
        {29128.0f, 160.0f, 25507.0f, 0.649999976f, 0.74000001f},
        {21943.0f, 475.0f, 24885.0f, 0.839999974f, 6.11999989f},
    };
    const auto& pose = flyby[track.index * 3 + (view ? 0 : results.angle)];
    camera.position = {pose.x, pose.y + std::sin(timing.elapsed * .05) * 8, pose.z};
    constexpr double scale = 180. * 3.1830988618379;
    camera.rotation = {pose.pitch * scale, pose.yaw * scale, 0};
}

bool Engine::render_grid() {
    auto& w = ctx_.world;
    auto& lisa = ctx_.lisa;
    auto& pixels = ctx_.primary_surface.pixels;
    const auto& tables = w.raster;
    const bool split = w.settings.game_splitscreen && !w.timing.merged_view;
    std::fill(pixels.begin(), pixels.end(), 0);
    for (std::size_t i = 0; i < w.racers.size(); ++i)
        if (!w.update_camera(i)) return false;
    for (std::size_t i = 0; i <= std::size_t(split); ++i) {
        const int left = split && !i ? 160 : 0, right = split && i ? 159 : 319;
        auto& camera = lisa.camera;
        camera.render_pass_options[0] = 0;
        w.set_race_view(camera, i);
        camera.projection_scale_x = 200;
        camera.projection_scale_y = 164;
        camera.depth_bias = 25;
        camera.screen_center_x = (left + right + 1) / 2;
        lisa.visibility_region = w.timing.finish >= 120 ? 0 : w.cameras[i].region;
        gfx::LisaRasterContext frame{pixels,       {left, 0, right, 199}, tables.table,
                                     tables.shade, tables.shade,          tables.transparency};
        if (!lisa.render_scene(frame.clip) || !lisa.execute_raster_commands(frame)) return false;
        if ((!w.racers[i].has_quit_or_finished || w.timing.finish <= 120) && !draw_hud(i, frame))
            return false;
    }
    return true;
}
} // namespace rd
