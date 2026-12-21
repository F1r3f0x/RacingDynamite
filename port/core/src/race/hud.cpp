#include <algorithm>
#include <cmath>
#include <cstdio>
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
    for (std::size_t i = 0; i < notifications.size(); ++i) {
        if (notifications[i].active) continue;
        notifications[i] = {true, std::string(text), duration, interval, 0, target};
        return int(i);
    }
    return -1;
}

void RaceWorldState::tick_notifications() {
    for (auto& slot : notifications) {
        if (!slot.active) continue;
        slot.elapsed = i32(u32(slot.elapsed) + 1);
        if (slot.elapsed > slot.duration) slot.active = false;
    }
}

bool RaceWorldState::Notification::visible() const {
    const auto period = i32(2u * u32(interval));
    return active && period && std::fmod(double(elapsed), double(period)) <= interval;
}

std::array<i32, 2> RaceWorldState::Notification::position(int slot, int width, int bottom, int layout) const {
    // Split viewport bounds are asymmetric. Player two ends one pixel before
    // the center divider and player one starts one pixel after it.
    const int x = target == -1 ? width / 2 : target == 0 ? 3 * (width / 4) : width / 4 - 1;
    return {x, bottom + (5 - layout) * (slot + 1) * 8};
}

void RaceWorldState::check_records(std::size_t index) {
    constexpr const char* lap[] = {"LAP RECORD", "RUNDENREKORD", "RECORD SUL GIRO",
        "RECORD DE VUELTA", "VARV REKORD", "RECORD DU TOUR"};
    constexpr const char* track_time[] = {"TRACK RECORD", "STRECHENREKORD", "RECORD DELLA PISTA",
        "RECORD DE PISTA", "BAN REKORD", "RECORD DU CIRCUIT"};
    const auto& r = racers[index];
    const auto lang = std::min(5u, settings.language_id);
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
    constexpr double pi = 3.1415926535898, turn = 2 * pi;
    auto wrap = [](double angle) {
        return wrap_range(angle, turn);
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
void blit(gfx::LisaViewport clip, std::span<u8> dst, int stride, std::span<const u8> sheet, int pitch, int sx, int sy, int width, int height,
          int x, int y) {
    if (stride <= 0 || sx < 0 || sy < 0 || sx + width > pitch ||
        std::size_t((sy + height) * pitch) > sheet.size()) return;
    const int rows = int(dst.size() / stride);
    const int first = std::max(clip.left, 0) - x;
    const int last = std::min({width, stride - x, clip.right + 1 - x});
    const int end = std::min({height, rows - y, clip.bottom + 1 - y});
    for (int j = std::max(0, std::max(clip.top, 0) - y); j < end; ++j) {
        auto src = (sy + j) * pitch + sx;
        auto dest = (y + j) * stride + x;
        for (int k = std::max(0, first); k < last; ++k)
            if (sheet[src + k]) dst[dest + k] = sheet[src + k];
    }
}
// Race_RebuildHudAssets uses different panel sheets, pivots and clock rows.
struct HudLayout {
    int pitch, sign_pitch, sign, time_width, lap_width, label_height, lap_y;
    int time_y, split_y, line, rank_x, rank_y, rank_width, rank_text_x, rank_text_y;
    int gear_x, gear_y, gear_w, gear_h, gear_src_y, gear_columns;
    int dial_x, dial_y, dial_w, dial_h, hub_x, hub_y, base, radius;
    int unit_x, unit_y, unit_src_x, unit_src_y, unit_size, speed_x, speed_y;
    int power_x, power_y, power_src_x, power_src_y, power_w, power_h;
    int icon_y, icon_src_y, icon_h, icon_delta, bar_left, bar_right, bar_y;
    double divisor;
};
constexpr HudLayout layouts[] = {
    {123,56,14,55,42,8,24, 15,32,10,4,27,23,4,20, 13,37,13,22,57,9,
     41,32,41,33,24,16,1,12, 27,19,0,79,8,18,11, 12,70,21,89,10,29,
     78,79,10,10,10,6,44,4.2},
    {227,112,28,83,70,12,33, 20,46,13,8,55,27,8,40, 28,73,22,39,100,9,
     88,69,78,64,56,37,3,26, 62,43,109,139,14,44,29, 23,130,46,159,21,58,
     150,139,20,42,19,7,79,2.1},
    {256,256,56,161,129,24,66, 40,98,26,12,110,64,16,80, 56,146,45,76,56,5,
     176,138,157,130,110,72,6,52, 125,87,0,202,29,88,56, 46,260,161,88,45,111,
     304,0,44,0,38,10,156,1.0},
};

const auto& instrument_sheet(const RaceRasterTables& tables) {
    if (tables.layout == 2) return tables.wide_panel;
    return tables.layout == 1 ? tables.normal_panel : tables.small_panel;
}
} // namespace

void RaceRasterTables::draw_sign(std::span<u8> pixels, gfx::LisaViewport clip, i32 tile, int top) const {
    const int center = (clip.left + clip.right + 1) / 2;
    const auto& h = layouts[layout];
    if (tile >= 0 && tile < 16)
        blit(clip, pixels, width, signs, h.sign_pitch, tile % 4 * h.sign, tile / 4 * h.sign,
             h.sign, h.sign, center - h.sign / 2, top + (layout == 2 ? 2 : 1));
}

void RaceRasterTables::draw_gear(std::span<u8> pixels, gfx::LisaViewport clip,
                                   const RdHudBounds& bounds, const RacerState& r) const {
    const auto& h = layouts[layout];
    const auto& sheet = instrument_sheet(*this);
    const int right = bounds.right, bottom = bounds.bottom;
    const int gear = int(r.gear_frame);
    blit(clip, pixels, width, layout == 2 ? wide_gears : sheet, h.pitch, gear % h.gear_columns * h.gear_w,
         h.gear_src_y + gear / h.gear_columns * h.gear_h, h.gear_w, h.gear_h,
         right - h.gear_x, bottom - h.gear_y);
}

void RaceRasterTables::draw_panels(std::span<u8> pixels, gfx::LisaViewport clip,
                                   const RdHudBounds& bounds, const RacerState& r) const {
    const auto& h = layouts[layout];
    const auto& sheet = instrument_sheet(*this);
    const int right = bounds.right, bottom = bounds.bottom;
    blit(clip, pixels, width, sheet, h.pitch, h.power_src_x, h.power_src_y, h.power_w, h.power_h,
         right - h.power_x, bottom - h.power_y);
    blit(clip, pixels, width, sheet, h.pitch, h.power_src_x + r.turbo_icon * h.icon_delta,
         h.icon_src_y + (layout == 2 ? r.turbo_icon * h.icon_h : 0), h.power_w, h.icon_h,
         right - h.power_x, bottom - h.icon_y);
    draw_sign(pixels, clip, r.sign_tile, bounds.top);
}

void RaceRasterTables::draw_start(std::span<u8> pixels, gfx::LisaViewport clip, int top, const RacerState& r) const {
    const int center = (clip.left + clip.right + 1) / 2;
    if (r.start_panel >= 0)
        blit(clip, pixels, width, normal_panel, 227, 123, 139 + r.start_panel * 33, 104, 33,
             center - 48, top + (layout == 2 ? 60 : 30));
}

// Race_FormatLapTime truncates both the seconds and the fractional part.
std::string RacerState::clock_text(f64 seconds) {
    const int minutes = std::min(99, int(static_cast<long double>(seconds) * (1. / 60)));
    const int whole = int(seconds);
    const int hundredths = int((static_cast<long double>(seconds) - whole) * 100);
    char text[48];
    std::snprintf(text, sizeof(text), "%02d:%02d:%02d", minutes, whole - minutes * 60, hundredths);
    return text;
}

std::string RacerState::speed_text(f64 speed) {
    char text[16];
    std::snprintf(text, sizeof(text), "%03d", int(std::abs(static_cast<long double>(speed) * 3.6)));
    return text;
}

// Race_DrawSpeedometer uses RPM for the needle and longitudinal speed for the digits.
std::array<gfx::LisaVertex, 3> RacerState::update_needle(i32 right, int bottom, int layout) {
    const auto& h = layouts[layout];
    int points[6];
    rd_hud_needle(&needle_angle, rpm, right - h.hub_x, bottom - h.hub_y, h.base, h.radius, points);
    auto vertex = [&](int i) { return gfx::LisaVertex{points[i] * 256, points[i + 1] * 256, 0}; };
    return {vertex(0), vertex(2), vertex(4)};
}

bool Engine::draw_hud(std::size_t index, const gfx::LisaRasterContext& frame) {
    auto& w = ctx_.world;
    auto& r = w.racers[index];
    auto& renderer = ctx_.renderer_2d;
    auto pixels = frame.framebuffer;
    const auto& sheet = instrument_sheet(w.raster);
    const auto& h = layouts[w.raster.layout];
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
    if (w.settings.game_mode != 3) {
        const bool running = w.timing.countdown == -1;
        blit(clip, pixels, stride, sheet, h.pitch, 0, 0, h.time_width, h.label_height, left + 7, y0 + 7);
        if (!text(0, left + 7, y0 + h.time_y, running ? r.clock_text(r.race_time_snapshot) : "--:--:--")) return false;
        blit(clip, pixels, stride, sheet, h.pitch, 0, h.label_height, h.lap_width, h.label_height, left + 7, y0 + h.lap_y);
        for (int lap = 0; lap < 3 && lap <= r.completed_laps; ++lap) {
            const double time = lap < r.completed_laps ? r.splits[lap] : r.lap_elapsed;
            if (!text(0, left + 7, y0 + h.split_y + h.line * lap, running ? r.clock_text(time) : "--:--:--")) return false;
        }
    }
    if (w.racers.size() > 1 || w.replay.opponent_pose()) {
        auto rank = std::to_string(r.has_quit_or_finished && w.settings.game_mode != 3
                                       ? r.finish_position : r.current_standing_rank);
        if (w.settings.game_mode != 3)
            blit(clip, pixels, stride, sheet, h.pitch, 0, 2 * h.label_height, h.rank_width, h.label_height, left + h.rank_x, bottom - h.rank_y);
        else if (!r.has_quit_or_finished)
            rank += "/" + std::to_string(w.pursuit.remaining);
        if (!text(1, left + h.rank_text_x, bottom - h.rank_text_y, rank)) return false;
    }
    if (w.settings.game_mode == 3 && r.current_standing_rank == w.pursuit.remaining &&
        !r.has_quit_or_finished && !ctx_.platform.race_paused) {
        constexpr const char* warning[] = {"WARNING, YOU'RE LAST!", "SIE SIND LETZTER!",
            "ATTENZIONE, SEI ULTIMO", "AVISO, ERES EL ULTIMO", "VARNING, DU LIGGER SIST!",
            "ATTENTION, VOUS ETES DERNIER!"};
        w.notify(warning[std::min(5u, w.settings.language_id)], 0, 1,
                 w.settings.game_splitscreen ? int(index) : -1);
    }
    blit(clip, pixels, stride, sheet, h.pitch, 0, 3 * h.label_height, h.dial_w, h.dial_h, dial_right - h.dial_x, dial_bottom - h.dial_y);
    gfx::LisaRasterCommand dial;
    dial.opcode = 15;
    dial.lookup = gfx::LisaLookup::shade;
    dial.payload = 196;
    dial.vertices = r.update_needle(dial_right, dial_bottom, w.raster.layout);
    if (!ctx_.lisa.execute_raster_commands(frame, {&dial, 1})) return false;
    blit(clip, pixels, stride, sheet, h.pitch, h.unit_src_x, h.unit_src_y, h.unit_size, h.unit_size, dial_right - h.unit_x, dial_bottom - h.unit_y);
    if (!text(2, clip.right + 1 - h.speed_x, clip.bottom + 1 - h.speed_y, r.speed_text(w.physics[index].speed))) return false;

    r.update_panels(w.timing.delta, w.timing.countdown, w.timing.elapsed);
    w.raster.draw_gear(pixels, clip, bounds, r);
    const int base = bottom - h.bar_y;
    const int top = int(base - r.turbo_charge / h.divisor);
    auto point = [&](int dx, int y) { return gfx::LisaVertex{(right + dx) * 256, y * 256, 0}; };
    std::array<gfx::LisaRasterCommand, 2> bar{};
    for (auto& cmd : bar) {
        cmd.opcode = 15;
        cmd.lookup = gfx::LisaLookup::shade;
        cmd.payload = 215;
    }
    bar[0].vertices = {point(-h.bar_left, base), point(-h.bar_left, top), point(-h.bar_right, base)};
    bar[1].vertices = {point(-h.bar_right, base), point(-h.bar_left, top), point(-h.bar_right, top)};
    if (!ctx_.lisa.execute_raster_commands(frame, bar)) return false;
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
            const int volume = w.spatial_volume(int(r.pos_x), int(r.pos_z), 65536);
            ctx_.mixer.play(w.sounds.misc(finish.sound), {volume, 22000});
        }
    }
    // Race_DrawNotifications draws inside the current player's clip. The original
    // system fonts 6 and 7 occupy slots 7 and 8 after the three instrument fonts.
    const int layout = w.settings.resolution_mode ? 7 : 6;
    const int font = layout + 1;
    for (std::size_t i = 0; i < w.notifications.size(); ++i) {
        const auto& slot = w.notifications[i];
        if (!slot.visible() || (slot.target != -1 && slot.target != int(index))) continue;
        const auto [x, y] = slot.position(int(i), stride, clip.bottom + 1, layout);
        auto& alignment = ctx_.fonts.fonts[w.hud_fonts[font]].alignment;
        alignment = 1;
        const bool ok = text(font, x, y, slot.text);
        alignment = 0;
        if (!ok) return false;
    }
    return true;
}
} // namespace rd
