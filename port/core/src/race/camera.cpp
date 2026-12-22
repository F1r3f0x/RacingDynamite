#include <rd/core/gfx/hud_layout.h>
#include "viewport.h"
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
        if (!r.spin_ticks) c.target_pitch = r.roll;
    }
    if (r.in_wreck())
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

bool RaceRasterTables::load_progress_sprites() {
    if (!result_sprites) return false;
    auto load = [](void* data, int wide, int offset, int pitch, int width, int height) -> u32 {
        auto& tables = *static_cast<RaceRasterTables*>(data);
        const auto& sheet = wide ? tables.wide_gears : tables.normal_panel;
        if (offset < int(formats::kPicHeaderSize)) return 0;
        auto start = std::size_t(offset) - formats::kPicHeaderSize;
        if (start % pitch + width > std::size_t(pitch) ||
            start + (height - 1) * pitch + width > sheet.size()) return 0;
        gfx::SpriteDesc desc{nullptr, width, height, 0, sheet.data() + start, pitch};
        return tables.result_sprites->handle_op(&desc, 0);
    };
    rd_progress_assets(&progress, load, this);
    auto valid = [](u32 handle) { return handle != 0; };
    return progress.short_bar && progress.tall_bar && progress.leader &&
           std::ranges::all_of(progress.cars, valid) && std::ranges::all_of(progress.flashes, valid);
}

bool Engine::prepare_raster(bool refresh) {
    auto& w = ctx_.world;
    auto& tables = w.raster;
    constexpr int widths[] = {320, 640, 800}, heights[] = {200, 480, 600};
    const int mode = w.settings.resolution_mode;
    if (mode < 0 || mode > 2 || w.settings.screen_size < 0 || w.settings.screen_size > 3)
        return false;
    const auto name = std::string(w.track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    if ((!refresh && (!ctx_.services.vfs->read_file(base + ".TAB", tables.table) ||
                      !ctx_.services.vfs->read_file(base + ".SHD", tables.shade))) ||
        !ctx_.lisa.init_rasterizer_tables(widths[mode], heights[mode])) {
        w.load_error = base + " raster tables";
        return false;
    }
    tables.width = widths[mode];
    tables.height = heights[mode];
    w.scene.set_projection(tables.width, tables.height);
    if (w.replay.ghost.records.empty()) {
        // Race_InitScene publishes a layout for each mode, size and split flag.
        const int size = w.results.page ? 0 : w.settings.screen_size;
        const int layout = rd_select_hud_layout(mode, size, bool(w.settings.game_splitscreen));
        if (layout < 0) return false;
        if (refresh && tables.layout == layout) return true;
        tables.layout = layout;
        constexpr const char* instruments[][3] = {
            {"FONTS/YELLOW_S.LFT", "FONTS/POS_S.LFT", "FONTS/SPEED_S.LFT"},
            {"FONTS/YELLOW.LFT", "FONTS/POS.LFT", "FONTS/SPEED.LFT"},
            {"FONTS/YELLOW_H.LFT", "FONTS/POS_H.LFT", "FONTS/SPEED_H.LFT"}};
        if (!refresh) {
            for (int group = 0; group < 3; ++group) {
                for (int i = 0; i < 3; ++i) {
                    const char* path = instruments[group][i];
                    auto& id = w.instruments[group][i];
                    id = ctx_.fonts.load(*ctx_.services.vfs, ctx_.sprites, path);
                    if (id < 0) {
                        w.load_error = path;
                        return false;
                    }
                }
            }
        }
        const auto& group = w.instruments[layout];
        const auto& system = ctx_.fonts.system_fonts;
        w.hud_fonts = {group[0], group[1], group[2], system[0], system[1], system[4],
                       system[3], system[6], system[7]};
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
        std::vector<u8> trophies, podium;
        const int sign_pitch = rd_hud_layouts[layout].sign_pitch;
        constexpr const char* signs[] = {"S_SIGNS.PIC", "N_SIGNS.PIC", "H_SIGNS.PIC"};
        if (!load(signs[layout], sign_pitch, sign_pitch, tables.signs) ||
            (layout == 2 && (!load("H_PAN1.PIC", 256, 256, tables.wide_panel) ||
                             !load("H_PAN2.PIC", 256, 320, tables.wide_gears))))
            return false;
        if (refresh) return true;
        if (!load("S_PANGFX.PIC", 123, 139, tables.small_panel) ||
            !load("N_PANGFX.PIC", 227, 271, tables.normal_panel) || !load("POKAL.PIC", 207, 426, trophies))
            return false;
        if (w.settings.game_mode == 3) {
            // A split or reduced viewport may use a smaller instrument layout
            // while the progress bar still follows the screen resolution.
            if (layout != 2 && !load("H_PAN2.PIC", 256, 320, tables.wide_gears)) return false;
            if (!tables.load_progress_sprites()) {
                w.load_error = "Pursue overlay sprites";
                return false;
            }
        }
        // Race_InitHudAssets places the three finish panels immediately
        // after the game-over sprite. The pivot is in 8.8 coordinates.
        if (!load("N_SYSG_2.PIC", 242, 172, podium)) return false;
        constexpr int offsets[] = {999, 0x567e, 0x56d7};
        for (int i = 0; i < 3; ++i) {
            gfx::SpriteDesc desc{nullptr, 89, 84, 0, podium.data() + (offsets[i] - 0x34e),
                                 242, 0x2c00, 0x2a00};
            tables.finish_panels[i] = tables.result_sprites->handle_op(&desc, 0);
            if (!tables.finish_panels[i]) return false;
        }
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

// The viewport and scenery sound listener use the same three cameras per track.
const RaceWorldState::FlybyPose& RaceWorldState::flyby_pose(int angle) const {
    static constexpr FlybyPose flyby[] = {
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
    return flyby[track.index * 3 + angle];
}

void RaceWorldState::set_race_view(gfx::LisaCamera& camera, std::size_t view) const {
    if (!results.cinematic || (view && results.angle == 3)) {
        const auto& r = racers[view];
        if (orbit_view) {
            camera.position = {r.pos_x - 150 * std::cos(r.yaw), r.pos_y + 100, r.pos_z - 150 * std::sin(r.yaw)};
            double yaw = 900 - r.yaw * 572.957795130822;
            while (yaw < 0) yaw += 3600;
            while (yaw >= 3599) yaw -= 3600;
            camera.rotation = {150, yaw, 0};
        } else {
            cameras[view].set_view(camera, r.rear_view);
        }
        return;
    }
    if (results.angle == 3) {
        cameras[results.leader].set_view(camera, true);
        return;
    }
    const auto& pose = flyby_pose(view ? 0 : results.angle);
    camera.position = {pose.x, pose.y + std::sin(timing.elapsed * .05) * 8, pose.z};
    constexpr double scale = 180. * 3.1830988618379;
    camera.rotation = {pose.pitch * scale, pose.yaw * scale, 0};
}

void RaceWorldState::update_view_zoom(gfx::LisaCamera& camera) {
    if (!wave_view) return;
    wave_phase += 0.1f;
    camera.zoom = std::sin(double(wave_phase));
}

// Race_InitGraphicsScene stores exclusive right and bottom bounds. Lisa
// takes inclusive endpoints. The projection centers ignore the split gutter.
void RaceRasterTables::set_viewports(int size, bool split) {
    constexpr double scales[] = {1., .8, .6, .5};
    const int half = int(width * scales[size] * (split ? .5 : 1.)) / 2;
    const int vertical = size == 3 ? int(height * .83) / 2 : height / 2;
    view_count = split ? 2 : 1;
    for (int i = 0; i < view_count; ++i) {
        const int center = split ? (i ? 1 : 3) * (width / 4) : width / 2;
        viewports[i] = {center - half + (split && !i), height / 2 - vertical,
                        center + half - 1 - (split && i), height / 2 + vertical - 1};
    }
}

int RaceRasterTables::draw_background(std::span<u8> pixels, int track, int section,
                                      bool orbit, int projection) const {
    if (width <= 0 || height <= 0 || pixels.size() != std::size_t(width) * height ||
        unsigned(track) >= 7 || view_count < 1 || view_count > 2) return -1;
    RdPlayerView views[2]{};
    for (int i = 0; i < view_count; ++i) {
        const auto& v = viewports[i];
        if (v.left < 0 || v.top < 0 || v.right >= width || v.bottom >= height ||
            (track == 2 && v.top > height - (height / 200) * 25)) return -1;
        views[i] = {v.left, v.top, v.right + 1, v.bottom + 1};
    }
    return rd_viewport_background(pixels.data(), width, height, views, view_count == 2,
                                  orbit, track, section, projection);
}

void RaceWorldState::configure_viewport(gfx::LisaSystem& lisa, std::size_t view) const {
    const bool split = raster.view_count == 2;
    const auto mode = settings.resolution_mode;
    constexpr int distance[] = {164, 425, 550};
    auto& camera = lisa.camera;
    camera.render_pass_options[0] = 0;
    camera.projection_scale_x = mode ? distance[mode] : 200;
    camera.projection_scale_y = distance[mode];
    camera.depth_bias = mode ? 10 : 25;
    camera.screen_center_x = split ? (view ? 1 : 3) * (raster.width / 4) : raster.width / 2;
    camera.screen_center_y = raster.height / 2;
    // The finish flyby clears only the primary view's section filter.
    lisa.visibility_region = view ? cameras[view].region :
        (timing.finish < 120 ? cameras[results.leader].region : 0);
}

bool RaceWorldState::render_viewport(gfx::LisaSystem& lisa, std::size_t view, const gfx::LisaRasterContext& frame) {
    if (view >= scene.arrows.size()) return false;
    auto& arrow = scene.arrows[view];
    // Each starting-grid arrow belongs to just one pass, even when both
    // cars are in view. Unlink on raster errors as well as successful draws.
    if (rd_viewport_arrow(timing.countdown) && !arrow.runtime_state && !lisa.move_dynamic_object(arrow))
        return false;
    const bool drawn = lisa.render_scene(frame.clip) && lisa.execute_raster_commands(frame);
    if (arrow.runtime_state && !lisa.remove_object_from_cell(arrow)) return false;
    return drawn;
}

bool Engine::render_grid() {
    auto& w = ctx_.world;
    auto& lisa = ctx_.lisa;
    auto& pixels = ctx_.primary_surface.pixels;
    auto& tables = w.raster;
    const bool split = w.settings.game_splitscreen && !w.timing.merged_view;
    // Race_UpdateResultsUi expands a reduced race view to the full display.
    // Keep the menu preference for the next race.
    tables.set_viewports(w.results.page ? 0 : w.settings.screen_size, split);
    w.update_view_zoom(lisa.camera);
    std::fill(pixels.begin(), pixels.end(), 0);
    lisa.camera.projection_mode = tables.draw_background(
        pixels, w.track.index, w.racers.at(w.results.leader).road_section_index,
        w.orbit_view, lisa.camera.projection_mode);
    if (lisa.camera.projection_mode < 0) return false;
    if (!ctx_.platform.race_paused)
        for (std::size_t i = 0; i < w.racers.size(); ++i)
            if (!w.update_camera(i)) return false;
    for (std::size_t i = 0; i <= std::size_t(split); ++i) {
        const auto clip = tables.viewports[i];
        w.set_race_view(lisa.camera, i);
        w.configure_viewport(lisa, i);
        gfx::LisaRasterContext frame{pixels, clip, tables.table,
                                     tables.shade, tables.shade, tables.transparency};
        if (!w.render_viewport(lisa, i, frame)) return false;
        if ((!w.racers[i].has_quit_or_finished || w.timing.finish <= 120) && !draw_hud(i, frame))
            return false;
    }
    return true;
}
} // namespace rd
