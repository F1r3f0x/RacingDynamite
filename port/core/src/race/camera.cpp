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

// Race_UpdateWrongWayWarning and the road sign branch of Race_DrawPlayerHud.
void RaceWorldState::update_sign(std::size_t index) {
    auto& r = racers.at(index);
    r.sign_tile = -1;
    const auto sec = r.road_section_index;
    auto step = sec < 0 ? 0u - u32(sec) : u32(sec);
    if (step >= track.sequence.size()) return;
    const auto& road = track.sequence[step];
    const auto& link = sec < 0 ? road.alternate : road.forward;
    auto wrap = [](double angle) {
        angle = std::fmod(angle, turn);
        return angle < 0 ? angle + turn : angle;
    };
    const auto difference = std::abs(wrap(link.angle - pi / 2) - wrap(r.yaw));
    auto& timer = r.wrong_way_timer;
    if (difference > 2.0943951023932 && difference < 4.1887902047864)
        timer = std::min(120, i32(timer + timing.delta));
    else if (timer > 0)
        timer = i32(timer - timing.delta);

    if (r.has_quit_or_finished || timing.countdown != -1) return;
    if (timer > 25 && r.previous_section > sec) {
        r.sign_tile = 15;
        return;
    }
    if (std::size_t(link.placement) >= track.attributes.size()) return;
    int icon = track.attributes[link.placement].byte_24_31;
    if (icon <= 0) {
        r.sign_flash = 0;
        return;
    }
    ++r.sign_flash;
    if (r.sign_flash < 24 && (r.sign_flash / 4) % 2) return;
    constexpr int mirrored[] = {1, 0, 3, 2, 5, 4, 7, 6, 8, 9, 11, 10, 12, 13, 14, 15};
    int tile = std::min(icon, 16) - 1;
    r.sign_tile = settings.difficulty_tier == 3 ? mirrored[tile] : tile;
}

void RacerState::update_panels(f64 delta, f64 countdown, f64 elapsed) {
    const double target = gear * 4;
    gear_frame = std::clamp(target, gear_frame - delta * .5, gear_frame + delta * .5);
    if (turbo_active || turbo_charge < 20) {
        if (++turbo_flash > 1) turbo_flash = 0;
        turbo_icon = turbo_flash;
    } else if (turbo_charge >= 100) {
        if (++turbo_flash > 14) turbo_flash = 0;
        turbo_icon = turbo_flash < 7;
    } else {
        turbo_icon = 0;
    }
    start_panel = -1;
    if (countdown >= 50 && countdown < 200)
        start_panel = int(countdown / 50) - 1;
    else if (countdown == -1 && elapsed < 250)
        start_panel = 3;
}

namespace {
// Compact HUD sprites use palette index zero as a transparent pixel.
void blit(std::span<u8> dst, std::span<const u8> sheet, int pitch, int sx, int sy, int width, int height,
          int x, int y) {
    if (x < 0 || y < 0 || x + width > 320 || y + height > 200 || dst.size() < 320 * 200 || sx < 0 ||
        sy < 0 || sx + width > pitch || std::size_t((sy + height) * pitch) > sheet.size())
        return;
    for (int j = 0; j < height; ++j) {
        auto src = (sy + j) * pitch + sx;
        auto dest = (y + j) * 320 + x;
        for (int k = 0; k < width; ++k)
            if (sheet[src + k]) dst[dest + k] = sheet[src + k];
    }
}
} // namespace

void RaceRasterTables::draw_sign(std::span<u8> pixels, i32 center, i32 tile) const {
    if (tile >= 0 && tile < 16)
        blit(pixels, signs, 56, tile % 4 * 14, tile / 4 * 14, 14, 14, center - 7, 1);
}

void RaceRasterTables::draw_panels(std::span<u8> pixels, i32 left, i32 right, const RacerState& r) const {
    if (pixels.size() < 320 * 200 || left < 0 || right > 320 || right - left < 160) return;
    int center = (left + right) / 2;
    blit(pixels, small_panel, 123, int(r.gear_frame) * 13, 57, 13, 22, right - 13, 163);
    // The compact power triangles form a four-pixel-wide vertical bar.
    const int top = int(156 - std::clamp(r.turbo_charge, 0., 101.) / 4.2);
    for (int y = top; y < 156; ++y)
        std::fill_n(pixels.begin() + y * 320 + right - 10, 4, 215);
    blit(pixels, small_panel, 123, 21, 89, 10, 29, right - 12, 130);
    blit(pixels, small_panel, 123, 21 + r.turbo_icon * 10, 79, 10, 10, right - 12, 122);
    draw_sign(pixels, center, r.sign_tile);
    // Even the compact layout takes its four launch panels from the standard sheet.
    if (r.start_panel >= 0)
        blit(pixels, normal_panel, 227, 123, 139 + r.start_panel * 33, 104, 33, center - 48, 30);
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
        if (!load("S_SIGNS.PIC", 56, 56, tables.signs) ||
            !load("S_PANGFX.PIC", 123, 139, tables.small_panel) ||
            !load("N_PANGFX.PIC", 227, 271, tables.normal_panel))
            return false;
    }
    tables.transparency.resize(65536);
    gfx::generate_transparency_table(tables.transparency.data());
    return true;
}

bool Engine::render_grid() {
    auto& w = ctx_.world;
    auto& lisa = ctx_.lisa;
    auto& pixels = ctx_.primary_surface.pixels;
    const auto& tables = w.raster;
    const bool split = w.settings.game_splitscreen && !w.timing.merged_view;
    std::fill(pixels.begin(), pixels.end(), 0);
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        if (!w.update_camera(i)) return false;
        if (i > std::size_t(split)) continue;
        auto& c = w.cameras[i];
        const int left = split && !i ? 160 : 0, right = split && i ? 159 : 319;
        auto& camera = lisa.camera;
        camera.render_pass_options[0] = 0;
        camera.position = {c.cam_pos[0], c.cam_height, c.cam_pos[2]};
        camera.rotation = {c.elevation_smooth_offset + 420 + c.roll_offset, c.converted_yaw, 0};
        camera.projection_scale_x = 200;
        camera.projection_scale_y = 164;
        camera.depth_bias = 25;
        camera.screen_center_x = (left + right + 1) / 2;
        lisa.visibility_region = c.region;
        gfx::LisaRasterContext frame{pixels,       {left, 0, right, 199}, tables.table,
                                     tables.shade, tables.shade,          tables.transparency};
        if (!lisa.render_scene(frame.clip) || !lisa.execute_raster_commands(frame)) return false;
        w.update_sign(i);
        w.racers[i].update_panels(w.timing.delta, w.timing.countdown, w.timing.elapsed);
        tables.draw_panels(pixels, left, right + 1, w.racers[i]);
    }
    return true;
}
} // namespace rd
