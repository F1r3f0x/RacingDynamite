#include <rd/core/results_c.h>
#include <rd/core/gfx/hud_layout.h>
#include "viewport.h"
#include "chase_camera.h"
#include <algorithm>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>

namespace rd {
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
    // Racer +0x110 is the third Lisa angle. Windows calls it pitch in
    // the chase routine and roll when publishing the vehicle pose.
    const RdChaseRacer input{r.pos_x, r.pos_y, r.pos_z, r.yaw, r.roll, r.speed_metric,
                             r.wrecked, r.submerged, r.rolling, section, r.road_mode,
                             r.has_quit_or_finished, r.spin_ticks, r.follow_finished};
    RdChaseConfig state{c.cam_height, c.camera_yaw, c.reverse_yaw, c.roll_offset, c.elevation_smooth_offset,
                        c.chase_target_height, c.chase_camera_distance, c.converted_yaw, c.converted_reverse,
                        c.cam_pos[0], c.cam_pos[1], c.cam_pos[2], c.reverse_pos[0], c.reverse_pos[1],
                        c.reverse_pos[2], c.camera_yaw_desired, c.target_pitch, c.reverse_desired, c.terrain_offset};
    camera_shake = rd_update_chase(&state, &input, timing.countdown, road.forward.angle,
                                   road.alternate.angle, attr.byte_16_23, camera_shake);
    c.cam_height = state.height;
    c.camera_yaw = state.yaw;
    c.reverse_yaw = state.reverse_yaw;
    c.roll_offset = state.roll_offset;
    c.elevation_smooth_offset = state.smoothing_offset;
    c.chase_camera_distance = state.distance;
    c.converted_yaw = state.converted_yaw;
    c.converted_reverse = state.converted_reverse_yaw;
    c.cam_pos[0] = state.target_x;
    c.cam_pos[1] = state.target_y;
    c.cam_pos[2] = state.target_z;
    c.reverse_pos = {state.reverse_x, state.reverse_y, state.reverse_z};
    c.camera_yaw_desired = state.target_yaw;
    c.target_pitch = state.target_pitch;
    c.reverse_desired = state.target_reverse_yaw;
    c.terrain_offset = state.terrain_offset;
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

// Finish Race_InitGraphicsScene once the new surface has replaced the loading screen.
bool Engine::reset_raster() {
    const auto& tables = ctx_.world.raster;
    auto& surface = ctx_.primary_surface;
    if (surface.width != tables.width || surface.height != tables.height) return false;
    gfx::LisaRasterContext frame{surface.pixels, {0, 0, tables.width - 1, tables.height - 1},
                                 tables.table, tables.shade, tables.panel_lookup, tables.transparency};
    if (!ctx_.lisa.reset_scene(frame) || !ctx_.lisa.init_rasterizer_bridge(tables.width, tables.height))
        return false;
    last_race_projection_ = ctx_.world.scene.projection;
    return true;
}

bool Engine::prepare_raster(bool refresh) {
    auto& w = ctx_.world;
    auto& tables = w.raster;
    const int mode = w.settings.resolution_mode;
    const auto display = rd_race_display(mode);
    if (!display.width || w.settings.screen_size < 0 || w.settings.screen_size > 3)
        return false;
    const auto name = std::string(w.track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    if (tables.table.size() != 65536 || tables.shade.size() != 65536 || tables.panel_lookup.size() != 65536 ||
        !ctx_.lisa.init_rasterizer_bridge(display.width, display.height)) {
        w.load_error = base + " raster tables";
        return false;
    }
    tables.width = display.width;
    tables.height = display.height;
    w.scene.set_projection(tables.width, tables.height);
    if (w.replay.ghost.records.empty()) {
        // Race_InitScene publishes a layout for each mode, size and split flag.
        const int size = w.results.page ? 0 : w.settings.screen_size;
        const int layout = rd_select_hud_layout(mode, size, bool(w.settings.game_splitscreen));
        if (layout < 0) return false;
        if (refresh && tables.layout == layout) return true;
        tables.layout = layout;
        const auto& group = w.instruments[layout];
        const auto& system = ctx_.fonts.system_fonts;
        w.hud_fonts = {group[0], group[1], group[2], system[0], system[1], system[4],
                       system[3], system[6], system[7]};
        if (refresh) return true;
        const auto& trophies = w.loading.trophy_sheet;
        if (trophies.size() != 207 * 426) {
            w.load_error = "POKAL.PIC";
            return false;
        }
        if (w.settings.game_mode == 3) {
            if (!tables.load_progress_sprites()) {
                w.load_error = "Pursue overlay sprites";
                return false;
            }
        }
        // Race_InitHudAssets places the three finish panels immediately
        // after the game-over sprite. The pivot is in 8.8 coordinates.
        const auto& podium = ctx_.menu_graphics.podium_pixels;
        if (podium.size() != 242 * 172) {
            w.load_error = "N_SYSG_2.PIC";
            return false;
        }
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
    return true;
}

void ChaseCameraConfig::set_view(gfx::LisaCamera& camera, bool rear, bool secondary) const {
    RdVehicleCamera cfg{};
    cfg.height = cam_height;
    cfg.height_offset = height_offset;
    cfg.smoothing = elevation_smooth_offset;
    cfg.pitch = pitch_base;
    cfg.roll = roll_offset;
    cfg.yaw = converted_yaw;
    cfg.rear_yaw = converted_reverse;
    std::ranges::copy(cam_pos, cfg.forward);
    std::ranges::copy(reverse_pos, cfg.rear);
    rd_viewport_chase(camera.position.data(), camera.rotation.data(), &cfg, rear, secondary);
}

void RaceWorldState::begin_finish() {
    timing.finish = 0;
    results.angle = 3;
    results.debounce = 100;
}

void RaceWorldState::update_finish_leader() {
    std::array<RdLeaderEntry, 8> entries;
    for (std::size_t i = 0; i < racers.size(); ++i)
        entries.at(i) = {racers[i].current_standing_rank, racers[i].has_quit_or_finished};
    // Windows uses a stale stack word if all candidates are excluded.
    // Use zero for that word. The viewport immediately resets the leader.
    const int count = int(racers.size());
    const int best = rd_update_leader(entries.data(), count, settings.game_mode, 0,
                                      &results.leader, &results.debounce);
    if (best == count + 1) results.angle = results.leader = 0;
}

void RaceWorldState::set_race_view(gfx::LisaCamera& camera, std::size_t view) const {
    if (!results.cinematic || (view && results.angle == 3)) {
        const auto driver = view ? view : std::size_t(results.leader);
        const auto& r = racers[driver];
        if (orbit_view) {
            rd_viewport_orbit(camera.position.data(), camera.rotation.data(), r.pos_x, r.pos_y, r.pos_z, r.yaw);
        } else {
            cameras[driver].set_view(camera, r.rear_view, view != 0);
        }
        return;
    }
    if (results.angle == 3) {
        cameras[results.leader].set_view(camera, true);
        return;
    }
    rd_viewport_flyby(camera.position.data(), camera.rotation.data(), track.index,
                       view ? 0 : results.angle, timing.elapsed);
}

void RaceWorldState::update_view_zoom(gfx::LisaCamera& camera) {
    if (wave_view) camera.zoom = rd_viewport_zoom(&wave_phase);
}

// Race_InitGraphicsScene stores exclusive right and bottom bounds. Lisa
// takes inclusive endpoints. The projection centers ignore the split gutter.
void RaceRasterTables::set_viewports(int size, bool split) {
    RdPlayerView views[2]{};
    view_count = rd_player_views(views, width, height, size, split);
    for (int i = 0; i < view_count; ++i) {
        const auto& v = views[i];
        viewports[i] = {v.left, v.top, v.right - 1, v.bottom - 1};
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
    const auto display = rd_race_display(settings.resolution_mode);
    auto& camera = lisa.camera;
    camera.render_pass_options[0] = 0;
    camera.projection_scale_x = display.scale_x;
    camera.projection_scale_y = display.scale_y;
    camera.depth_bias = display.depth_bias;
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
    const bool drawn = lisa.render_scene(frame.clip, &ai_random) && lisa.execute_raster_commands(frame);
    if (arrow.runtime_state && !lisa.remove_object_from_cell(arrow)) return false;
    return drawn;
}

namespace {
// Matches the projection mode side effect inside decomp/src/race_viewport.c
// without filling the software framebuffer.
int race_projection_mode(int track, int section, int current) noexcept {
    switch (track) {
        case 0:
            if (section > 0x24 && section < 0x2e) return 0x1e;
            if (section > 0x7c && section < 0x8c) return 0x23;
            return 0;
        case 1:
            return (section > -0x7c && section < -0x71) ? 0x1e : 0;
        case 3:
            if (section > 0 && section < 0x1e) return 0x19;
            if (section > 0xbb && section < 0xc5) return 0x1e;
            return 0;
        case 4:
            return (section > 6 && section < 0x0e) ? 0x23 : 0;
        case 5:
            return (section > 0x1b && section < 0x46) ? 0x1e : 0;
        default:
            return current;
    }
}
} // namespace

bool Engine::render_grid(int screen_size) {
    auto& w = ctx_.world;
    auto& lisa = ctx_.lisa;
    auto& pixels = ctx_.primary_surface.pixels;
    auto& tables = w.raster;
    const bool split = w.settings.game_splitscreen && !w.timing.merged_view;
    const bool skip_sw = ctx_.services.skip_software_race_render && !w.results.page &&
                         !ctx_.platform.race_paused;
    tables.set_viewports(screen_size, split);
    w.update_view_zoom(lisa.camera);
    if (skip_sw) {
        lisa.camera.projection_mode = race_projection_mode(
            w.track.index, w.racers.at(w.results.leader).road_section_index,
            lisa.camera.projection_mode);
        for (std::size_t i = 0; i <= std::size_t(split); ++i) {
            const auto clip = tables.viewports[i];
            w.set_race_view(lisa.camera, i);
            w.configure_viewport(lisa, i);
            if (on_viewport) on_viewport(i);
            gfx::LisaRasterContext frame{pixels, clip, tables.table,
                                         tables.shade, tables.panel_lookup, tables.transparency};
            if ((!w.racers[i].has_quit_or_finished || w.timing.finish <= 120) && !draw_hud(i, frame))
                return false;
        }
        return true;
    }
    if (ctx_.platform.race_paused) std::fill(pixels.begin(), pixels.end(), 0);
    lisa.camera.projection_mode = tables.draw_background(
        pixels, w.track.index, w.racers.at(w.results.leader).road_section_index,
        w.orbit_view, lisa.camera.projection_mode);
    if (lisa.camera.projection_mode < 0) return false;
    for (std::size_t i = 0; i <= std::size_t(split); ++i) {
        const auto clip = tables.viewports[i];
        w.set_race_view(lisa.camera, i);
        w.configure_viewport(lisa, i);
        gfx::LisaRasterContext frame{pixels, clip, tables.table,
                                     tables.shade, tables.panel_lookup, tables.transparency};
        if (!w.render_viewport(lisa, i, frame)) return false;
        if (on_viewport) on_viewport(i);
        if ((!w.racers[i].has_quit_or_finished || w.timing.finish <= 120) && !draw_hud(i, frame))
            return false;
    }
    const auto& font = tables.bitmap_font.raw;
    const RdBitmapHud hud{pixels.data(), pixels.size(), tables.width, font.data(), font.size()};
    rd_debug_coords(&hud, &tables.debug_coords);
    return true;
}
} // namespace rd
