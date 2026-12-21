#include <algorithm>
#include <cmath>
#include <cstdio>
#include <rd/core/engine.hpp>

namespace rd {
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
    if (x < 0 || y < 0 || x + width > 320 || y >= 200 || dst.size() < 320 * 200 || sx < 0 || sy < 0 ||
        sx + width > pitch || std::size_t((sy + height) * pitch) > sheet.size())
        return;
    for (int j = 0; j < std::min(height, 200 - y); ++j) {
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
    blit(pixels, small_panel, 123, 21, 89, 10, 29, right - 12, 130);
    blit(pixels, small_panel, 123, 21 + r.turbo_icon * 10, 79, 10, 10, right - 12, 122);
    draw_sign(pixels, center, r.sign_tile);
    // Even the compact layout takes its four launch panels from the standard sheet.
    if (r.start_panel >= 0)
        blit(pixels, normal_panel, 227, 123, 139 + r.start_panel * 33, 104, 33, center - 48, 30);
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
std::array<gfx::LisaVertex, 3> RacerState::update_needle(i32 right) {
    needle_angle = std::min(270., needle_angle + (rpm * 2.7 - needle_angle) * .25);
    auto vertex = [&](double offset, int radius) {
        long double radians = (static_cast<long double>(needle_angle) + offset) * .017453292519943334;
        int x = int(std::cos(radians) * radius + (right - 24));
        int y = int(std::sin(radians) * radius + 184);
        return gfx::LisaVertex{x * 256, y * 256, 0};
    };
    return {vertex(180, 1), vertex(90, 12), vertex(0, 1)};
}

bool Engine::draw_hud(std::size_t index, const gfx::LisaRasterContext& frame) {
    auto& w = ctx_.world;
    auto& r = w.racers[index];
    auto& renderer = ctx_.renderer_2d;
    auto pixels = frame.framebuffer;
    const auto& sheet = w.raster.small_panel;
    const int left = frame.clip.left, right = frame.clip.right + 1;
    if (!renderer.configure(pixels.data(), 320, 320, 200, 8) || !renderer.set_clip(left, 0, right, 200))
        return false;
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    auto text = [&](int font, int x, int y, std::string_view label) {
        return ctx_.fonts.draw_text(ctx_.sprites, renderer, label, w.hud_fonts[font], x, y) == 1;
    };
    if (w.settings.game_mode != 3) {
        const bool running = w.timing.countdown == -1;
        blit(pixels, sheet, 123, 0, 0, 55, 8, left + 7, 7);
        if (!text(0, left + 7, 15, running ? r.clock_text(r.race_time_snapshot) : "--:--:--")) return false;
        blit(pixels, sheet, 123, 0, 8, 42, 8, left + 7, 24);
        for (int lap = 0; lap < 3 && lap <= r.completed_laps; ++lap) {
            const double time = lap < r.completed_laps ? r.splits[lap] : r.lap_elapsed;
            if (!text(0, left + 7, 32 + 10 * lap, running ? r.clock_text(time) : "--:--:--")) return false;
        }
    }
    if (w.racers.size() > 1 || w.replay.opponent_pose()) {
        auto rank = std::to_string(r.has_quit_or_finished ? r.finish_position : r.current_standing_rank);
        if (w.settings.game_mode != 3)
            blit(pixels, sheet, 123, 0, 16, 23, 8, left + 4, 173);
        else if (!r.has_quit_or_finished)
            rank += "/" + std::to_string(w.pursuit.remaining);
        if (!text(1, left + 4, 180, rank)) return false;
    }
    if (w.pursuit.last >= 0 && w.timing.elapsed < w.pursuit.message_until) {
        constexpr const char* suffix[] = {" IS OUT", " IST AUSGESCHIEDEN", " \310 FUORI", " ESTA FUERA",
                                          " bR UTE", " EST ELIMINE"};
        auto& name = w.players[w.pursuit.last].driver_name;
        std::string message(name.begin(), std::ranges::find(name, 0));
        message += suffix[std::min(5u, w.settings.language_id)];
        int width = ctx_.fonts.get_text_width(message, w.hud_fonts[4]);
        if (!text(4, std::max(left, (left + right - width) / 2), 80, message)) return false;
    }
    blit(pixels, sheet, 123, 0, 24, 41, 33, right - 41, 168);
    gfx::LisaRasterCommand dial;
    dial.opcode = 15;
    dial.lookup = gfx::LisaLookup::shade;
    dial.payload = 196;
    dial.vertices = r.update_needle(right);
    if (!ctx_.lisa.execute_raster_commands(frame, {&dial, 1})) return false;
    blit(pixels, sheet, 123, 0, 79, 8, 8, right - 27, 181);
    if (!text(2, right - 18, 189, r.speed_text(w.physics[index].speed))) return false;

    const int top = int(156 - r.turbo_charge / 4.2);
    auto point = [&](int dx, int y) { return gfx::LisaVertex{(right + dx) * 256, y * 256, 0}; };
    std::array<gfx::LisaRasterCommand, 2> bar{};
    for (auto& cmd : bar) {
        cmd.opcode = 15;
        cmd.lookup = gfx::LisaLookup::shade;
        cmd.payload = 215;
    }
    bar[0].vertices = {point(-10, 156), point(-10, top), point(-6, 156)};
    bar[1].vertices = {point(-6, 156), point(-10, top), point(-6, top)};
    if (!ctx_.lisa.execute_raster_commands(frame, bar)) return false;
    w.update_sign(index);
    r.update_panels(w.timing.delta, w.timing.countdown, w.timing.elapsed);
    w.raster.draw_panels(pixels, left, right, r);
    return true;
}
} // namespace rd
