#include <rd/core/gfx/hud_layout.h>
#include <rd/core/gfx/menu_records.h>
#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/foundation/random.hpp>
#include <rd/core/math/scalar_math.hpp>

extern "C" float rd_hud_random(uint32_t* seed) {
    return rd::random_unit_float(*seed);
}

namespace rd {
// Race_AddNotification and Race_UpdateNotifications keep holes in the queue.
// The slot index controls the baseline, even when a lower slot has expired.
int RaceWorldState::notify(std::string_view text, i32 duration, i32 interval, i32 target) {
    return rd_notice_add(notifications.data(), text.data(), text.size(), duration, interval, target);
}

void RaceWorldState::tick_notifications() {
    rd_notice_tick(notifications.data());
}

std::array<RdRaceTextPosition, 5> RaceWorldState::notice_layout(int width, int layout) const {
    RdNoticeView views[2];
    for (int i = 0; i < 2; ++i) {
        const auto& v = raster.viewports[i];
        views[i] = {v.left, v.right + 1, v.bottom + 1};
    }
    std::array<RdRaceTextPosition, 5> output;
    rd_notice_draw(notifications.data(), views, width, layout, output.data());
    return output;
}

void RaceWorldState::check_records(std::size_t index) {
    constexpr const char* lap[] = {"LAP RECORD", "RUNDENREKORD", "RECORD SUL GIRO",
        "RECORD DE VUELTA", "VARV REKORD", "RECORD DU TOUR"};
    constexpr const char* track_time[] = {"TRACK RECORD", "STRECHENREKORD", "RECORD DELLA PISTA",
        "RECORD DE PISTA", "BAN REKORD", "RECORD DU CIRCUIT"};
    const auto& r = racers[index];
    const auto lang = std::min<u32>(5u, settings.language_id);
    const bool local = index == 0 || (index == 1 && settings.game_splitscreen);
    const int target = settings.game_splitscreen ? int(index) : -1;
    if (r.lap_best < timing.track_best) {
        timing.track_best = r.lap_best;
        if (local) notify(lap[lang], 80, 8, target);
    }
    if (local && r.completed_laps == 3 && settings.game_mode != 3 &&
        std::size_t(track.index) < settings.track_records.size() &&
        r.race_time_snapshot < settings.track_records.at(track.index)[0].times[0])
        notify(track_time[lang], 80, 8, target);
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
    const auto timer = r.wrong_way_timer = rd_warning_timer(link.angle, r.yaw, r.wrong_way_timer, timing.delta);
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

void RacerState::update_panels(f64 delta, f64 countdown, f64 elapsed, i32 paused, i32 network) {
    const auto panels = rd_hud_panels(gear, gear_frame, turbo_active, turbo_charge, turbo_flash,
                                      delta, countdown, elapsed, paused, network);
    gear_frame = panels.level;
    turbo_flash = panels.flash;
    turbo_icon = panels.icon;
    start_panel = panels.start;
}

namespace {
// Like Gfx_DrawSpriteNative, composite every texel through the track's
// panel table. Even row zero can remap the destination palette index.
void blit(gfx::LisaViewport clip, std::span<u8> dst, const RaceRasterTables& tables,
          std::span<const u8> sheet, int pitch, int sx, int sy, int width, int height,
          int x, int y) {
    const int stride = tables.width;
    if (tables.panel_lookup.size() != 65536 || stride <= 0 || sx < 0 || sy < 0 || sx + width > pitch ||
        std::size_t((sy + height) * pitch) > sheet.size()) return;
    const int rows = int(dst.size() / stride);
    const int first = std::max<i32>(clip.left, 0) - x;
    const int last = std::min<i32>({width, stride - x, clip.right + 1 - x});
    const int end = std::min<i32>({height, rows - y, clip.bottom + 1 - y});
    for (int j = std::max<i32>(0, std::max<i32>(clip.top, 0) - y); j < end; ++j) {
        auto src = (sy + j) * pitch + sx;
        auto dest = (y + j) * stride + x;
        for (int k = std::max(0, first); k < last; ++k) {
            auto& pixel = dst[dest + k];
            pixel = tables.panel_lookup[(int(sheet[src + k]) << 8) | pixel];
        }
    }
}
// Race_RebuildHudAssets selects rectangles in groups of four words.
void panel(gfx::LisaViewport clip, std::span<u8> pixels, const RaceRasterTables& tables,
           std::span<const u8> sheet,
           const RdHudLayout& layout, int rect, int x, int y) {
    const auto* src = layout.rectangles + 4 * rect;
    blit(clip, pixels, tables, sheet, layout.pitch, src[0], src[1], src[2], src[3], x, y);
}

const auto& instrument_sheet(const RaceRasterTables& tables) {
    if (tables.layout == 2) return tables.wide_panel;
    return tables.layout == 1 ? tables.normal_panel : tables.small_panel;
}
} // namespace

void RaceRasterTables::draw_sign(std::span<u8> pixels, gfx::LisaViewport clip, i32 tile, int top) const {
    const int center = (clip.left + clip.right + 1) / 2;
    const auto& h = rd_hud_layouts[layout];
    const auto* sign = h.rectangles + 136;
    if (tile >= 0 && tile < 16)
        blit(clip, pixels, *this, signs[layout], h.sign_pitch, sign[0] + tile % 4 * sign[2],
             sign[1] + tile / 4 * sign[3], sign[2], sign[3], center - sign[2] / 2,
             top + h.coordinates[27]);
}

void RaceRasterTables::draw_gear(std::span<u8> pixels, gfx::LisaViewport clip,
                                  const RdHudBounds& bounds, const RacerState& r) const {
    const auto& h = rd_hud_layouts[layout];
    const int gear = int(r.gear_frame);
    if (gear < 0 || gear > 8) return;
    panel(clip, pixels, *this, layout == 2 ? wide_gears : instrument_sheet(*this), h, 4 + gear,
          bounds.right + h.coordinates[3], bounds.bottom + h.coordinates[4]);
}

void RaceRasterTables::draw_panels(std::span<u8> pixels, gfx::LisaViewport clip,
                                    const RdHudBounds& bounds, const RacerState& r) const {
    const auto& h = rd_hud_layouts[layout];
    const auto& sheet = instrument_sheet(*this);
    panel(clip, pixels, *this, sheet, h, 27, bounds.right + h.coordinates[13],
          bounds.bottom + h.coordinates[14]);
    if (r.turbo_icon == 0 || r.turbo_icon == 1)
        panel(clip, pixels, *this, sheet, h, 28 + r.turbo_icon, bounds.right + h.coordinates[15],
              bounds.bottom + h.coordinates[16]);
    draw_sign(pixels, clip, r.sign_tile, bounds.top);
}

void RaceRasterTables::draw_start(std::span<u8> pixels, gfx::LisaViewport clip, int top, const RacerState& r) const {
    const int center = (clip.left + clip.right + 1) / 2;
    const auto& h = rd_hud_layouts[layout];
    const auto* src = h.rectangles + 132;
    if (r.start_panel >= 0 && r.start_panel < 4)
        blit(clip, pixels, *this, normal_panel, rd_hud_layouts[1].pitch, src[0],
             src[1] + r.start_panel * src[3], src[2], src[3],
             center - h.coordinates[24] / 2, top + h.coordinates[25]);
}

// Race_FormatLapTime truncates both the seconds and the fractional part.
std::string RacerState::clock_text(f64 seconds) {
    char text[48];
    rd_race_time(text, seconds);
    return text;
}

std::string RacerState::speed_text(f64 speed) {
    char text[16];
    rd_hud_speed(text, speed);
    return text;
}

// Race_DrawSpeedometer uses RPM for the needle and longitudinal speed for the digits.
std::array<gfx::LisaVertex, 3> RacerState::update_needle(i32 right, int bottom, int layout) {
    const auto* h = rd_hud_layouts[layout].coordinates;
    int points[6];
    rd_hud_needle(&needle_angle, rpm, right + h[9], bottom + h[10], h[11], h[12], points);
    auto vertex = [&](int i) { return gfx::LisaVertex{points[i] * 256, points[i + 1] * 256, 0}; };
    return {vertex(0), vertex(2), vertex(4)};
}

bool Engine::draw_hud(std::size_t index, const gfx::LisaRasterContext& frame) {
    auto& w = ctx_.world;
    const auto& t = w.raster;
    const bool skip_sw = ctx_.services.skip_software_race_render && !w.results.page &&
                         !ctx_.platform.race_paused;
    if (index >= 2 || index >= w.cameras.size() || index >= w.racers.size() || index >= w.physics.size() ||
        unsigned(t.layout) >= 3)
        return false;
    if (skip_sw) {
        auto& r = w.racers[index];
        const auto clip = frame.clip;
        const auto bounds = rd_hud_bounds(clip.left, clip.top, clip.right + 1, clip.bottom + 1,
                                          w.cameras[index].height_offset, ctx_.platform.race_paused,
                                          &w.ai_random);
        if (w.settings.game_mode == 3 && r.current_standing_rank == w.pursuit.remaining &&
            !r.has_quit_or_finished && !ctx_.platform.race_paused) {
            constexpr const char* warning[] = {"WARNING, YOU'RE LAST!", "SIE SIND LETZTER!",
                "ATTENZIONE, SEI ULTIMO", "AVISO, ERES EL ULTIMO", "VARNING, DU LIGGER SIST!",
                "ATTENTION, VOUS ETES DERNIER!"};
            w.notify(warning[std::min<u32>(5u, w.settings.language_id)], 0, 1,
                     w.settings.game_splitscreen ? int(index) : -1);
        }
        r.update_needle(bounds.dial_right, bounds.dial_bottom, w.raster.layout);
        r.update_panels(w.timing.delta, w.timing.countdown, w.timing.elapsed,
                        ctx_.platform.race_paused, w.settings.multiplayer_mode);
        w.update_sign(index);
        const auto finish = rd_finish_draw(&w.finish_hud, int(index), w.settings.game_mode,
                                           int(w.racers.size()), r.finish_position,
                                           r.has_quit_or_finished, w.timing.finish,
                                           clip.left, clip.right + 1, bounds.top, bounds.bottom,
                                           &w.ai_random);
        if (finish.place && finish.sound && ctx_.services.audio) {
            w.play_spatial(ctx_.mixer, 0, 4, finish.sound, 0, 65536, 22000, 0,
                           int(r.pos_x), int(r.pos_z));
        }
        return true;
    }
    if (t.panel_lookup.size() != 65536 || instrument_sheet(t).empty() ||
        (t.layout == 2 && t.wide_gears.empty()) || t.width <= 0 || t.height <= 0 ||
        t.width != ctx_.primary_surface.width || t.height != ctx_.primary_surface.height ||
        frame.framebuffer.size() != std::size_t(t.width) * t.height)
        return false;
    auto& r = w.racers[index];
    auto& renderer = ctx_.renderer_2d;
    auto pixels = frame.framebuffer;
    const auto& sheet = instrument_sheet(w.raster);
    const auto& h = rd_hud_layouts[w.raster.layout];
    const auto* coords = h.coordinates;
    const auto clip = frame.clip;
    const auto bounds = rd_hud_bounds(clip.left, clip.top, clip.right + 1, clip.bottom + 1,
                                      w.cameras[index].height_offset, ctx_.platform.race_paused, &w.ai_random);
    const auto [left, y0, right, bottom, dial_right, dial_bottom] = bounds;
    const int stride = ctx_.primary_surface.width, height = ctx_.primary_surface.height;
    if (!renderer.configure(pixels.data(), stride, stride, height, 8) || !renderer.set_clip(clip.left, clip.top, clip.right + 1, clip.bottom + 1))
        return false;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    auto text = [&](int font, int x, int y, std::string_view label) {
        return ctx_.fonts.draw_text(ctx_.sprites, renderer, label, w.hud_fonts[font], x, y) == 1;
    };
    const RdHudTimes times{r.completed_laps, r.current_standing_rank, r.has_quit_or_finished,
                           r.finish_position, r.race_time_snapshot, r.lap_elapsed,
                           {r.splits[0], r.splits[1], r.splits[2]}};
    RdHudReadout draws[8];
    const auto count = rd_hud_readouts(draws, &times, w.raster.layout, left, y0, bottom,
                                       w.settings.game_mode, int(w.racers.size()), w.replay.opponent_pose() != nullptr,
                                       w.pursuit.remaining, w.timing.countdown);
    for (int i = 0; i < count; ++i) {
        const auto& d = draws[i];
        if (d.handle < 3)
            panel(clip, pixels, w.raster, sheet, h, d.handle, d.x, d.y);
        else if (!text(d.handle >= 23 ? 1 : 0, d.x, d.y, d.label))
            return false;
    }
    if (w.settings.game_mode == 3 && r.current_standing_rank == w.pursuit.remaining &&
        !r.has_quit_or_finished && !ctx_.platform.race_paused) {
        constexpr const char* warning[] = {"WARNING, YOU'RE LAST!", "SIE SIND LETZTER!",
            "ATTENZIONE, SEI ULTIMO", "AVISO, ERES EL ULTIMO", "VARNING, DU LIGGER SIST!",
            "ATTENTION, VOUS ETES DERNIER!"};
        w.notify(warning[std::min<u32>(5u, w.settings.language_id)], 0, 1,
                 w.settings.game_splitscreen ? int(index) : -1);
    }
    panel(clip, pixels, w.raster, sheet, h, 3, dial_right + coords[5], dial_bottom + coords[6]);
    // The speedometer switches the rasterizer from scene shading to PAN
    // for both its needle and the following power bar.
    auto instruments = frame;
    instruments.lookup = w.raster.panel_lookup;
    gfx::LisaRasterCommand dial;
    dial.opcode = 15;
    dial.payload = 196;
    dial.vertices = r.update_needle(dial_right, dial_bottom, w.raster.layout);
    if (!ctx_.lisa.execute_raster_commands(instruments, {&dial, 1})) return false;
    panel(clip, pixels, w.raster, sheet, h, 26, dial_right + coords[7], dial_bottom + coords[8]);
    if (!text(2, clip.right + 1 + h.text[6], clip.bottom + 1 + h.text[7], r.speed_text(w.physics[index].speed)))
        return false;

    r.update_panels(w.timing.delta, w.timing.countdown, w.timing.elapsed,
                    ctx_.platform.race_paused, w.settings.multiplayer_mode);
    w.raster.draw_gear(pixels, clip, bounds, r);
    uint32_t packets[24];
    rd_hud_bar(packets, coords, t.layout, right, bottom, r.turbo_charge);
    std::array<gfx::LisaRasterCommand, 2> bar{};
    for (std::size_t i = 0; i < bar.size(); ++i) {
        const auto* packet = packets + 12 * i;
        auto& cmd = bar[i];
        cmd.opcode = packet[0];
        cmd.payload = packet[10];
        for (int j = 0; j < 3; ++j)
            cmd.vertices[j] = {i32(packet[1 + 3*j]), i32(packet[2 + 3*j]), 0};
    }
    if (!ctx_.lisa.execute_raster_commands(instruments, bar)) return false;
    w.update_sign(index);
    w.raster.draw_panels(pixels, clip, bounds, r);
    if (w.settings.game_mode == 3) {
        RdProgressCar cars[8]{};
        if (w.racers.size() > std::size(cars) || w.players.size() < w.racers.size()) return false;
        for (std::size_t i = 0; i < w.racers.size(); ++i) {
            const auto& car = w.racers[i];
            cars[i] = {int(w.players[i].car_model_id), car.road_section_index, car.current_standing_rank,
                       car.has_quit_or_finished, car.finish_position, car.elimination_frame};
        }
        RdProgressDraw draws[18];
        const int count = rd_progress_draw(&w.raster.progress, cars, int(w.racers.size()), int(index),
                                           clip.left, clip.top, w.settings.resolution_mode, int(w.track.splines.size()),
                                           w.timing.elapsed, draws);
        if (!count || !w.raster.result_sprites) return false;
        for (int i = 0; i < count; ++i)
            renderer.draw_sprite(*w.raster.result_sprites, draws[i].sprite, {draws[i].x, draws[i].y});
    }
    w.raster.draw_start(pixels, clip, y0, r);
    const auto finish = rd_finish_draw(&w.finish_hud, int(index), w.settings.game_mode, int(w.racers.size()),
                                       r.finish_position, r.has_quit_or_finished, w.timing.finish,
                                       clip.left, clip.right + 1, y0, bottom, &w.ai_random);
    if (finish.place) {
        const gfx::SpriteTransform transform{finish.scale, 0};
        renderer.draw_sprite(*w.raster.result_sprites, w.raster.finish_panels[finish.place - 1],
                             {finish.x, finish.y}, finish.scale ? &transform : nullptr);
        if (finish.sound && ctx_.services.audio) {
            w.play_spatial(ctx_.mixer, 0, 4, finish.sound, 0, 65536, 22000, 0, int(r.pos_x), int(r.pos_z));
        }
    }
    // Race_DrawNotifications draws inside the current player's clip. The original
    // system fonts 6 and 7 occupy slots 7 and 8 after the three instrument fonts.
    const int layout = w.settings.resolution_mode ? 7 : 6;
    const int font = layout + 1;
    const auto notices = w.notice_layout(stride, layout);
    for (std::size_t i = 0; i < w.notifications.size(); ++i) {
        const auto& slot = w.notifications[i];
        const auto [visible, x, y] = notices[i];
        if (!visible) continue;
        auto& alignment = ctx_.fonts.fonts[w.hud_fonts[font]].alignment;
        alignment = 1;
        const bool ok = text(font, x, y, slot.text);
        alignment = 0;
        if (!ok) return false;
    }
    return true;
}
} // namespace rd
