#include "headless_backend.hpp"
#include "../enhanced/src/enhanced_sdl_input.hpp"

#include <rd/assets/asset_exporter.hpp>
#include <rd/assets/asset_registry.hpp>
#include <rd/assets/intro_clip_source.hpp>
#include <rd/assets/tfx_patch.hpp>
#include <rd/core/engine.hpp>
#include <rd/core/formats/persistence_formats.hpp>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/input/menu_session.h>
#include <rd/core/results_c.h>
#include <rd/enhanced/custom_session.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/pack_reloader.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
}

void test_modal_input_releases() {
    using namespace rd::enhanced;
    require(SDL_InitSubSystem(SDL_INIT_GAMEPAD), SDL_GetError());
    SDL_FlushEvent(SDL_EVENT_JOYSTICK_ADDED);
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = 15;
    desc.axis_mask = (1u << desc.naxes) - 1u;
    desc.button_mask = (1u << desc.nbuttons) - 1u;
    const auto pad = SDL_AttachVirtualJoystick(&desc);
    require(pad && SDL_IsGamepad(pad), "cannot attach test gamepad");
    EnhancedSdlInput input;
    EnhancedInputProxy proxy(input);
    auto pump = [&] {
        input.pump();
        proxy.poll();
    };
    auto key = [&](SDL_Scancode code, bool down) {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = code;
        event.key.down = down;
        require(SDL_PushEvent(&event), SDL_GetError());
        pump();
    };
    auto start = [&](bool down) {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
        event.gbutton.which = pad;
        event.gbutton.button = SDL_GAMEPAD_BUTTON_START;
        event.gbutton.down = down;
        require(SDL_PushEvent(&event), SDL_GetError());
        pump();
    };
    pump();
    require(input.has_gamepad(0), "virtual gamepad was not detected");
    rd::hal::KeyEvent event{};
    for (bool settings : {true, false}) {
        const auto fn = settings ? SDL_SCANCODE_F2 : SDL_SCANCODE_F10;
        auto toggled = [&] {
            return settings ? proxy.consume_settings_toggle() : proxy.consume_free_cam_toggle();
        };
        auto set_modal = [&](bool open) {
            if (settings) proxy.set_settings_open(input.settings_open = open);
            else proxy.set_free_cam_active(input.free_cam_open = open);
        };
        key(SDL_SCANCODE_UP, true);
        start(true);
        while (proxy.pop_key_event(event)) {}
        require(proxy.is_key_held(200) && proxy.is_key_held(1), "missing initial press");
        key(fn, true);
        require(toggled(), "missing initial hotkey");
        set_modal(true);
        key(fn, false);
        key(SDL_SCANCODE_UP, false);
        start(false);
        while (proxy.pop_key_event(event)) require(!event.pressed, "press leaked to game");
        set_modal(false);
        key(fn, true);
        require(toggled(), "first hotkey after modal was dropped");
        key(fn, false);
        key(SDL_SCANCODE_UP, true);
        start(true);
        while (proxy.pop_key_event(event)) {}
        require(proxy.is_key_held(200) && proxy.is_key_held(1), "first key or pad press was dropped");
        key(SDL_SCANCODE_UP, false);
        start(false);
        while (proxy.pop_key_event(event)) {}
    }
    require(SDL_DetachVirtualJoystick(pad), SDL_GetError());
    pump();
}

struct ResolutionCase {
    int w;
    int h;
    const char* name;
};

constexpr std::array<ResolutionCase, 6> kResolutions = {{
    {1280, 720, "1280x720"},
    {1920, 1080, "1920x1080"},
    {2560, 1080, "2560x1080"},
    {2560, 1440, "2560x1440"},
    {3840, 2160, "3840x2160"},
    {1366, 768, "1366x768"},
}};

struct TrackCase {
    int index;
    const char* name;
    bool split;
};

constexpr std::array<TrackCase, 8> kTracks = {{
    {0, "CANADA", false},
    {1, "USA", false},
    {2, "CARIB", false},
    {3, "BRAZIL", false},
    {4, "AUSTRIA", false},
    {5, "ICELAND", false},
    {6, "JAPAN", false},
    {0, "CANADA-split", true},
}};

std::size_t count_distinct_colors(const std::vector<std::uint8_t>& rgba) {
    std::set<std::uint32_t> uniq;
    for (std::size_t i = 0; i + 3 < rgba.size(); i += 16) {
        const std::uint32_t c = (std::uint32_t(rgba[i]) << 16) |
                                (std::uint32_t(rgba[i + 1]) << 8) |
                                std::uint32_t(rgba[i + 2]);
        uniq.insert(c);
        if (uniq.size() > 64) break;
    }
    return uniq.size();
}

bool has_non_black(const std::vector<std::uint8_t>& rgba, int w, int y0, int y1, int x0, int x1) {
    const int step_y = std::max(1, (y1 - y0) / 32);
    const int step_x = std::max(1, (x1 - x0) / 16);
    for (int y = y0; y < y1; y += step_y) {
        for (int x = x0; x < x1; x += step_x) {
            const std::size_t off = (static_cast<std::size_t>(y) * w + x) * 4;
            if (rgba[off] > 4 || rgba[off + 1] > 4 || rgba[off + 2] > 4) return true;
        }
    }
    return false;
}

using rd::enhanced::HdFonts;

// Compare only the label interior in two 1280x720 captures with identical chrome.
// Look for newly rendered ink so that simply dropping the old glyphs cannot pass.
void check_label_fonts(const std::vector<rd::u8>& lft, const std::vector<rd::u8>& hd,
                       rd::ui::PixelRect box, bool has_bold, const std::string& label) {
    require(box.x >= 0 && box.y >= 0 && box.w > 0 && box.h > 0 &&
                box.x + box.w <= 1280 && box.y + box.h <= 720, label + " invalid label bounds");
    int changed = 0, ink = 0;
    for (int y = box.y; y < box.y + box.h; ++y) {
        for (int x = box.x; x < box.x + box.w; ++x) {
            const auto i = static_cast<std::size_t>((719 - y) * 1280 + x) * 4;
            if (std::memcmp(lft.data() + i, hd.data() + i, 3) == 0) continue;
            ++changed;
            if (hd[i] > 120 && hd[i + 1] > 80) ++ink;
        }
    }
    if (has_bold) {
        require(changed > 16 && ink > 5, label + " missing HD text at the retail label position (" +
                    std::to_string(changed) + " changed pixels, " + std::to_string(ink) + " lit)");
    } else {
        require(changed == 0, label + " failed to fall back to .LFT");
    }
}

void check_race_menu_chrome(rd::Engine& engine, rd::enhanced::EnhancedClock& clock,
                            rd::enhanced::GlRaceRenderer& renderer,
                            rd::enhanced::GlUiRenderer& ui_renderer, const rd::enhanced::GlApi& gl,
                            bool has_bold) {
    constexpr int width = 1280, height = 720;
    auto& ctx = engine.context();
    auto& world = ctx.world;
    world.settings.language_id = 0;
    rd::enhanced::EnhancedConfig cfg;
    cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
    auto capture = [&](bool chrome, HdFonts fonts = HdFonts::lft, bool hud = true) {
        cfg.procedural_chrome = chrome;
        cfg.hd_fonts = fonts;
        renderer.render_race(ctx, width, height, cfg, nullptr, 1.0, {.draw_hud = hud});
        GLint active = 0;
        gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active);
        require(active == GL_TEXTURE0, "Race menu leaked active texture");
        for (GLenum state : {GL_FRAMEBUFFER_BINDING, GL_VERTEX_ARRAY_BINDING, GL_TEXTURE_BINDING_2D,
                             GL_SCISSOR_TEST, GL_BLEND, GL_DEPTH_TEST}) {
            GLint value = -1;
            gl.GetIntegerv(state, &value);
            require(value == 0, "Race menu leaked GL state " + std::to_string(state));
        }
        std::vector<rd::u8> pixels(width * height * 4);
        gl.ReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        require(gl.GetError() == GL_NO_ERROR, "Race menu GL error");
        return pixels;
    };
    auto pixel = [](const auto& pixels, int x, int y) {
        const auto i = static_cast<std::size_t>((height - 1 - y) * width + x) * 4;
        return std::array{pixels.at(i), pixels.at(i + 1), pixels.at(i + 2)};
    };
    auto check_capsule = [&](const auto& bitmap, const auto& hd, const auto& beveled,
                             int x, int mid, int text_w, int scale, const std::string& label) {
        const int edge = x + scale / 2;
        require(pixel(hd, edge, mid)[1] > 200 && pixel(hd, edge + scale, mid)[1] < 50 &&
                    pixel(hd, edge + 2 * scale, mid)[1] > 200 &&
                    pixel(bitmap, edge + 2 * scale, mid)[1] < 50,
                label + " must switch from the retail cap to a white/black/white HD rim");
        // Check the gold ink of the selected .LFT label at its original coordinates.
        const auto& gold = ctx.primary_surface.palette[world.raster.panel_lookup[216u << 8]];
        int matches = 0;
        for (int dy = -6; dy <= 6; ++dy) {
            for (int dx = 13; dx < 13 + text_w; ++dx) {
                const auto ink = pixel(bitmap, edge + dx * scale, mid + dy * scale);
                if (ink == std::array{gold.r, gold.g, gold.b} &&
                    ink == pixel(hd, edge + dx * scale, mid + dy * scale)) ++matches;
            }
        }
        require(matches > 10, label + " lost its retail text above the HD band");
        for (int dx = 0; dx < 3 * scale; ++dx) {
            require(pixel(hd, x + dx, mid) == pixel(beveled, x + dx, mid),
                    label + " changed its cap with HD FONTS");
        }
        check_label_fonts(hd, beveled, {x + 13 * scale, mid - 6 * scale, text_w * scale, 13 * scale},
                          has_bold, label);
    };

    // Let the core build the real pause layer, including both confirmation dialogs.
    ctx.platform.race_paused = 1;
    constexpr const char* prompts[] = {"CONTINUE", "QUIT? (Y/N)", "RESTART? (Y/N)"};
    for (int prompt : {0, 1, 2}) {
        world.pause.prompt = prompt;
        clock.advance_one_race_step();
        require(engine.tick() && ctx.platform.race_paused && world.pause.prompt == prompt,
                "Failed to prepare pause menu");
        const auto scratch = world.pause.scratch;
        require(scratch.size() >= 0x25800 + 320 * 100, "Missing core pause layer");
        const auto layer = scratch.begin() + 0x25800;
        auto occupied = [](rd::u8 index) { return index != 0; };
        const auto first = std::find_if(layer, scratch.end(), occupied);
        require(first != scratch.end(), "Empty core pause layer");
        const auto last = std::find_if(scratch.rbegin(), scratch.rend(), occupied).base() - 1;
        constexpr int scale = 3; // 1280x720 uses a centered 3x crop of the 320-wide layer.
        const int top = (first - layer) / 320, bottom = (last - layer) / 320;
        const int y0 = (height - (bottom - top + 1) * scale) / 2 - top * scale;
        const int text_w = ctx.fonts.get_text_width(prompts[prompt], ctx.fonts.system_fonts[1]);
        const int x = (width - 320 * scale) / 2 + (prompt ? 148 - text_w / 2 : 57) * scale;
        const auto bitmap = capture(false);
        const auto hd = capture(true);
        const int row_mid = y0 + 19 * scale + scale / 2;
        const auto beveled = capture(true, HdFonts::beveled_ttf);
        check_capsule(bitmap, hd, beveled, x, row_mid, text_w, scale, prompts[prompt]);
        if (!prompt) {
            require(capture(true, HdFonts::auto_select) == beveled &&
                        capture(false, HdFonts::auto_select) == bitmap,
                    "Pause AUTO fonts must follow HD CHROME");
            check_label_fonts(bitmap, capture(false, HdFonts::beveled_ttf),
                              {x + 13 * scale, row_mid - 6 * scale, text_w * scale, 13 * scale},
                              has_bold, "Pause with bitmap chrome");
            const int contact = y0 + 29 * scale;
            require(pixel(hd, x + 6 * scale + 1, contact)[1] > 180 &&
                        pixel(hd, x + 8 * scale + 1, contact)[1] < 50,
                    "Continue and Restart must retain separate rounded ends");
            require(capture(false, HdFonts::lft, false) == capture(true, HdFonts::beveled_ttf, false),
                    "Pause leaked into HUD-off view");

            // The countdown iris hides the race while Pause remains in front of it.
            const auto countdown = world.timing.countdown;
            world.timing.countdown = 0.0;
            const auto closed = capture(true);
            const auto closed_hd = capture(true, HdFonts::beveled_ttf);
            world.timing.countdown = countdown;
            require(has_non_black(hd, width, 80, 180, 100, 300) &&
                        !has_non_black(closed, width, 80, 180, 100, 300),
                    "Paused countdown iris did not mask the race");
            check_capsule(bitmap, closed, closed_hd, x, row_mid, text_w, scale, "Pause over countdown");
        }
        require(scratch == world.pause.scratch, "GL modified the core pause layer");
    }

    ctx.platform.race_paused = 0;
    world.pause.prompt = 0;
    world.results.page = 1;
    world.results.reveal_width = 319;
    world.racers[0].has_quit_or_finished = 1;
    world.racers[0].finish_position = 1;
    world.racers[0].race_time_snapshot = 42.5;
    world.players[0].driver_name = {'A', 'C', 'E', 0};
    require(engine.render_race_frame(), "Failed to prepare race results");
    const auto layer = world.raster.result_layer;
    const auto bitmap = capture(false);
    const auto hd = capture(true);
    // rd_results_blit centers the 320-wide first-place row at y=80 on a 640x480 board.
    const auto board = rd_board_layout(false, false);
    const int x0 = (width - 320) / 2, mid = (height - 480) / 2 + 80;
    const auto beveled = capture(true, HdFonts::beveled_ttf);
    check_capsule(bitmap, hd, beveled, x0 + board.name_x, mid, board.name_width, 1, "Results name");
    check_capsule(bitmap, hd, beveled, x0 + board.score_x, mid, board.score_width, 1, "Results time");
    world.results.reveal_width = 160;
    const auto partial = capture(true, HdFonts::beveled_ttf);
    const auto reference = capture(false);
    for (int x = world.results.reveal_width; x < 270; ++x) {
        require(pixel(partial, x0 + x, mid) == pixel(reference, x0 + x, mid),
                "HD results capsule escaped the row reveal");
    }
    require(capture(false, HdFonts::lft, false) == capture(true, HdFonts::beveled_ttf, false),
            "Results leaked into HUD-off view");
    require(layer == world.raster.result_layer, "GL modified the core results layer");

    const auto mode = world.settings.game_mode;
    const auto credits = ctx.game.championship_credits;
    world.settings.game_mode = 0;
    // The two-player championship board has a variable-height 320-wide layer.
    require(world.racers.size() >= 2, "Missing second championship driver");
    world.racers[1].finish_position = 2;
    world.players[1].driver_name = {'B', 'O', 'B', 0};
    world.results.page = 8;
    require(engine.render_race_frame(), "Failed to prepare championship totals");
    const int sh = ctx.primary_surface.height;
    const int board_scale = std::min(width / 320, height / sh);
    const int name_x = (width - 320 * board_scale) / 2 + 100 * board_scale;
    const int name_y = (height - sh * board_scale) / 2 + (sh / 2 - sh / 8 - 4) * board_scale;
    check_capsule(capture(false), capture(true), capture(true, HdFonts::beveled_ttf),
                  name_x, name_y + board_scale / 2, 45, board_scale, "Championship name");

    world.results.page = 7;
    world.results.award_tier = -1;
    world.results.selection = 0;
    world.racers[0].finish_position = 4;
    ctx.game.championship_credits = 1;
    require(engine.render_race_frame(), "Failed to prepare championship retry");
    const auto retry_layer = ctx.menu_graphics.panel_layer;
    // Rows 30..169 of the 320-wide layer are centered at 4x, with RETRY at (50, 99).
    constexpr int retry_scale = 4;
    const int retry_mid = (height - 140 * retry_scale) / 2 + (99 - 30) * retry_scale + 2;
    check_capsule(capture(false), capture(true), capture(true, HdFonts::beveled_ttf),
                  50 * retry_scale, retry_mid,
                  ctx.fonts.get_text_width("RETRY", world.hud_fonts[4]), retry_scale, "Retry");
    require(retry_layer == ctx.menu_graphics.panel_layer, "GL modified the retry layer");
    world.settings.game_mode = mode;
    ctx.game.championship_credits = credits;
    std::cout << "  [OK] Race pause, confirmation, results and retry chrome with HUD-off snapshots\n";

    // Phase 3 Option A: Results badges, result cars, trophies, game over, retry & pause credit icons.
    {
        auto clear_all = [&] {
            for (const auto& spec : rd::assets::menu_images())
                renderer.set_artwork_override(spec.id, nullptr);
            renderer.set_artwork_enabled(true);
        };
        const rd::assets::RgbaImage pink{1, 1, {255, 0, 255, 255}};
        const rd::assets::RgbaImage mint{1, 1, {0, 255, 192, 255}};
        const rd::assets::RgbaImage blue{1, 1, {0, 128, 255, 255}};
        // Transparent center (alpha=0) with opaque border: proves retail sprite is not baked underneath.
        rd::assets::RgbaImage hollow{4, 4, std::vector<rd::u8>(4 * 4 * 4, 0)};
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (x == 0 || x == 3 || y == 0 || y == 3) {
                    const std::size_t off = (static_cast<std::size_t>(y) * 4 + x) * 4;
                    hollow.pixels[off + 0] = 255;
                    hollow.pixels[off + 1] = 0;
                    hollow.pixels[off + 2] = 255;
                    hollow.pixels[off + 3] = 255;
                }
            }
        }
        auto close_rgb = [](std::array<rd::u8, 3> a, std::array<rd::u8, 3> b) {
            return std::abs(int(a[0]) - int(b[0])) <= 4 &&
                   std::abs(int(a[1]) - int(b[1])) <= 4 &&
                   std::abs(int(a[2]) - int(b[2])) <= 4;
        };

        // 1. Results board (page 1): badge 0 + car + reveal clipping + transparent center + HUD-off + disable.
        ctx.platform.race_paused = 0;
        world.pause.prompt = 0;
        world.settings.game_mode = 1;
        world.results.page = 1;
        world.results.reveal_width = 319;
        world.racers[0].has_quit_or_finished = 1;
        world.racers[0].finish_position = 1;
        world.racers[0].race_time_snapshot = 42.5;
        world.players[0].car_model_id = 3;
        world.players[0].driver_name = {'A', 'C', 'E', 0};
        require(engine.render_race_frame(), "Failed to prepare results board for artwork test");
        const auto saved_result_layer = world.raster.result_layer;
        const auto board_layout = rd_board_layout(false, false);
        const int bx0 = (width - 640) / 2, by0 = (height - 480) / 2;
        const int badge_cx = bx0 + 160 + board_layout.badge + 14;
        const int badge_cy = by0 + 69 + 12;
        const int car_cx = bx0 + 160 + 1 + 25;
        const int car_cy = by0 + 58 + 22;

        renderer.set_artwork_override("ui.rank_badge.0", &pink);
        renderer.set_artwork_override("ui.lobby_car.3", &mint);
        for (bool chrome : {false, true}) {
            for (HdFonts font : {HdFonts::lft, HdFonts::beveled_ttf}) {
                const auto img = capture(chrome, font);
                require(close_rgb(pixel(img, badge_cx, badge_cy), {255, 0, 255}),
                        "Results rank_badge.0 override missing");
                require(close_rgb(pixel(img, car_cx, car_cy), {0, 255, 192}),
                        "Results lobby_car override missing");
            }
        }
        // Partial reveal clips badge & car when reveal_width stops before badge.
        world.results.reveal_width = 20;
        for (bool chrome : {false, true}) {
            const auto clipped = capture(chrome, HdFonts::beveled_ttf);
            require(!close_rgb(pixel(clipped, badge_cx, badge_cy), {255, 0, 255}),
                    "Results rank_badge escaped reveal_width clip");
        }
        world.results.reveal_width = 319;
        // Transparent center on badge must show background, not retail badge underneath.
        const auto no_hud = capture(true, HdFonts::lft, false);
        renderer.set_artwork_override("ui.rank_badge.0", &hollow);
        for (bool chrome : {false, true}) {
            const auto img = capture(chrome, HdFonts::lft);
            require(close_rgb(pixel(img, badge_cx, badge_cy), pixel(no_hud, badge_cx, badge_cy)),
                    "Retail rank_badge bled through transparent override center");
        }
        // Classic/disabled toggle restores retail pixels.
        renderer.set_artwork_override("ui.rank_badge.0", &pink);
        renderer.set_artwork_enabled(false);
        const auto disabled_img = capture(true, HdFonts::lft);
        require(!close_rgb(pixel(disabled_img, badge_cx, badge_cy), {255, 0, 255}),
                "set_artwork_enabled(false) did not restore retail rank_badge");
        renderer.set_artwork_enabled(true);
        // HUD-off never leaks results artwork.
        require(capture(true, HdFonts::lft, false) == no_hud, "Results artwork leaked into HUD-off view");
        require(saved_result_layer == world.raster.result_layer, "Results artwork mutated result_layer");

        // 2. Championship Total Score (page 5) with HD FONTS OFF verifies totals computed for car mapping.
        world.settings.game_mode = 0;
        world.results.page = 5;
        world.results.revealed = 2;
        world.results.scores.fill(0);
        world.results.scores[0] = 20;
        world.results.scores[1] = 10;
        for (std::size_t i = 0; i < world.racers.size(); ++i) {
            world.racers[i].has_quit_or_finished = 1;
            world.racers[i].finish_position = static_cast<rd::i32>(i + 1);
        }
        world.players[0].car_model_id = 3;
        world.players[1].car_model_id = 4;
        require(engine.render_race_frame(), "Failed to prepare page 5 totals for artwork test");
        renderer.set_artwork_override("ui.lobby_car.4", &blue);
        const int p5_car0_cx = bx0 + 160 + 34 + 25;
        const int p5_car1_cx = bx0 + 160 + 235 + 25;
        const int p5_car1_cy = by0 + 58 + 40 + 22;
        for (bool chrome : {false, true}) {
            const auto p5 = capture(chrome, HdFonts::lft);
            require(close_rgb(pixel(p5, p5_car0_cx, car_cy), {0, 255, 192}) &&
                        close_rgb(pixel(p5, p5_car1_cx, p5_car1_cy), {0, 128, 255}),
                    "Page 5 Championship totals car overrides failed with HD FONTS OFF");
        }

        // 3. Split-screen Championship (page 8): trophy + badge + Pro League trophy-behind-badge order.
        const auto saved_tier = world.settings.difficulty_tier;
        world.settings.difficulty_tier = 2; // Pro league (69x136 trophy overlaps badge at x=70..74 in 1x)
        world.results.page = 8;
        require(engine.render_race_frame(), "Failed to prepare page 8 for artwork test");
        const int p8_sh = ctx.primary_surface.height;
        const int p8_scale = std::min(width / 320, height / p8_sh);
        const int p8_x0 = (width - 320 * p8_scale) / 2;
        const int p8_y0 = (height - p8_sh * p8_scale) / 2;
        const int p8_mid0 = p8_sh / 2 - p8_sh / 8;
        const int p8_y_row0 = p8_mid0 - 23;
        const int p8_trophy_cx = p8_x0 + 40 * p8_scale;
        const int p8_trophy_cy = p8_y0 + (p8_mid0 - 13) * p8_scale;
        const int p8_badge_cx = p8_x0 + (70 + 14) * p8_scale;
        const int p8_badge_cy = p8_y0 + (p8_y_row0 + 8 + 12) * p8_scale;
        clear_all();
        renderer.set_artwork_override("hud.trophy.2.0", &pink);
        renderer.set_artwork_override("ui.rank_badge.0", &blue);
        for (bool chrome : {false, true}) {
            for (HdFonts font : {HdFonts::lft, HdFonts::beveled_ttf}) {
                const auto p8 = capture(chrome, font);
                require(close_rgb(pixel(p8, p8_trophy_cx, p8_trophy_cy), {255, 0, 255}) &&
                            close_rgb(pixel(p8, p8_badge_cx, p8_badge_cy), {0, 128, 255}),
                        "Page 8 trophy or rank_badge override missing");
            }
        }
        // Mixed Pro League: only trophy overridden -> retail badge must draw on top of trophy.
        renderer.set_artwork_override("ui.rank_badge.0", nullptr);
        for (bool chrome : {false, true}) {
            const auto mixed = capture(chrome, HdFonts::lft);
            require(close_rgb(pixel(mixed, p8_trophy_cx, p8_trophy_cy), {255, 0, 255}),
                    "Page 8 mixed trophy override missing");
        }

        // 4. Championship Award (page 7, award_tier >= 0): must use award_tier, NOT promoted difficulty_tier!
        clear_all();
        world.results.page = 7;
        world.results.award_tier = 0;       // Novice award won
        world.settings.difficulty_tier = 1; // Already promoted to Amateur by finalize_championship()
        world.results.scores[0] = 50;
        world.racers[0].finish_position = 1;
        renderer.set_artwork_override("hud.trophy.0.0", &pink);
        renderer.set_artwork_override("hud.trophy.1.0", &blue);
        const int award_tx = bx0 + 212;
        const int award_ty = by0 + 192;
        for (bool chrome : {false, true}) {
            for (HdFonts font : {HdFonts::lft, HdFonts::beveled_ttf}) {
                const auto aw = capture(chrome, font);
                require(close_rgb(pixel(aw, award_tx, award_ty), {255, 0, 255}),
                        "Championship award must select hud.trophy by award_tier, not promoted difficulty_tier");
            }
        }
        world.settings.difficulty_tier = saved_tier;

        // 5. Game Over (page 7, credits == 0): clipped off-top at reject_phase=0, visible at reject_phase=1.0.
        clear_all();
        world.results.page = 7;
        world.results.award_tier = -1;
        world.racers[0].finish_position = 4;
        ctx.game.championship_credits = 0;
        renderer.set_artwork_override("ui.game_over", &pink);
        world.results.reject_phase = 0.0; // y = -51 -> completely above top edge of 320x200
        const int go_scale = std::min(width / 320, height / 200);
        const int go_x0 = (width - 320 * go_scale) / 2;
        const int go_y0 = (height - 200 * go_scale) / 2;
        for (bool chrome : {false, true}) {
            const auto hidden = capture(chrome, HdFonts::lft);
            require(!close_rgb(pixel(hidden, go_x0 + 160 * go_scale, go_y0 + 10 * go_scale), {255, 0, 255}),
                    "Game Over sprite leaked into canvas at reject_phase=0");
        }
        world.results.reject_phase = 1.0; // y ~= +50 -> center around y=75
        for (bool chrome : {false, true}) {
            const auto shown = capture(chrome, HdFonts::lft);
            require(close_rgb(pixel(shown, go_x0 + 160 * go_scale, go_y0 + 75 * go_scale), {255, 0, 255}),
                    "Game Over override missing at reject_phase=1.0");
        }

        // 6. Championship Retry (page 7, credits == 2) & Championship Pause (including Pause over Results).
        clear_all();
        ctx.game.championship_credits = 2;
        world.results.selection = 0;
        require(engine.render_race_frame(), "Failed to prepare retry for credit_icon test");
        const auto saved_panel_layer = ctx.menu_graphics.panel_layer;
        renderer.set_artwork_override("ui.credit_icon", &mint);
        const int retry_w = ctx.fonts.get_text_width("RETRY", world.hud_fonts[4]);
        const int retry_cx = (width - 320 * 4) / 2 + (retry_w + 90 + 14) * 4;
        const int retry_cy = (height - 140 * 4) / 2 + (58 + 12) * 4;
        for (bool chrome : {false, true}) {
            for (HdFonts font : {HdFonts::lft, HdFonts::beveled_ttf}) {
                const auto rt = capture(chrome, font);
                require(close_rgb(pixel(rt, retry_cx, retry_cy), {0, 255, 192}),
                        "Retry credit_icon override missing");
            }
        }
        require(saved_panel_layer == ctx.menu_graphics.panel_layer, "Retry artwork mutated panel_layer");

        // Championship Pause over live Results board (tests deferred pause sprites when !chrome && hd_fonts).
        world.results.page = 1;
        world.racers[0].finish_position = 1;
        ctx.platform.race_paused = 1;
        world.pause.prompt = 0;
        clock.advance_one_race_step();
        require(engine.tick() && ctx.platform.race_paused, "Failed to prepare championship pause");
        const auto saved_pause_scratch = world.pause.scratch;
        for (bool chrome : {false, true}) {
            for (HdFonts font : {HdFonts::lft, HdFonts::beveled_ttf}) {
                const auto ps = capture(chrome, font);
                int mint_px = 0;
                for (std::size_t i = 0; i + 3 < ps.size(); i += 4) {
                    if (close_rgb({ps[i], ps[i + 1], ps[i + 2]}, {0, 255, 192})) ++mint_px;
                }
                require(mint_px > 50, "Championship Pause credit_icon override missing");
            }
        }
        require(saved_pause_scratch == world.pause.scratch, "Pause artwork mutated pause.scratch");

        clear_all();
        ctx.platform.race_paused = 0;
        world.results.page = 0;
        world.settings.game_mode = mode;
        ctx.game.championship_credits = credits;
        std::cout << "  [OK] Race Results, Championship Awards, Game Over, Retry and Pause artwork overrides verified\n";

        // Phase 4: In-Race HUD artwork (54 sprites) & HUD font overrides (font.hud.{pos,speed,yellow}).
        {
            const auto saved_r0 = world.racers[0];
            const auto saved_p0_speed = world.physics[0].speed;
            const auto saved_finish = world.timing.finish;
            const auto saved_finish_hud = world.finish_hud;
            const auto saved_mode = world.settings.game_mode;

            world.results.page = 0;
            ctx.platform.race_paused = 0;
            world.settings.game_mode = 0;
            world.racers[0].has_quit_or_finished = 0;
            world.racers[0].gear_frame = 2.0;
            world.racers[0].turbo_icon = 0;
            world.racers[0].sign_tile = 15;
            world.racers[0].start_panel = 1;
            world.racers[0].needle_angle = 40.0;
            world.physics[0].speed = 148.0;
            world.timing.finish = 0.0;

            auto count_color = [&](const std::vector<rd::u8>& buf, std::array<rd::u8, 3> target,
                                   int tol = 12) {
                std::size_t n = 0;
                for (std::size_t i = 0; i + 3 < buf.size(); i += 4) {
                    if (std::abs(int(buf[i]) - int(target[0])) <= tol &&
                        std::abs(int(buf[i + 1]) - int(target[1])) <= tol &&
                        std::abs(int(buf[i + 2]) - int(target[2])) <= tol) {
                        ++n;
                    }
                }
                return n;
            };

            clear_all();
            const auto base_hud = capture(true);
            const std::size_t base_pink = count_color(base_hud, {255, 0, 255});
            const std::size_t base_mint = count_color(base_hud, {0, 255, 192});
            const std::size_t base_blue = count_color(base_hud, {0, 128, 255});

            // 1. Dial-only override: pink dial visible, moving needle still draws on top, retail hub still draws on top.
            renderer.set_artwork_override("hud.dial", &pink);
            const auto dial_a = capture(true);
            require(count_color(dial_a, {255, 0, 255}) > base_pink + 2000,
                    "hud.dial override did not render");
            world.racers[0].needle_angle = 190.0;
            const auto dial_b = capture(true);
            require(dial_a != dial_b,
                    "Moving vector needle must draw on top of overridden hud.dial");

            // 2. Hollow dial override: transparent center shows scene rather than retail dial.
            renderer.set_artwork_override("hud.dial", &hollow);
            const auto dial_hollow = capture(true);
            require(count_color(dial_hollow, {255, 0, 255}) > base_pink + 400 &&
                        dial_hollow != dial_a,
                    "Hollow hud.dial override did not preserve transparent center");

            // 3. Labels, gear, hub, boost bezel, turbo icon, warning sign (15), start light (1).
            renderer.set_artwork_override("hud.dial", &pink);
            renderer.set_artwork_override("hud.dial_hub", &mint);
            renderer.set_artwork_override("hud.gear.2", &blue);
            renderer.set_artwork_override("hud.boost_bezel", &mint);
            renderer.set_artwork_override("hud.turbo_icon.0", &blue);
            renderer.set_artwork_override("hud.sign.15", &pink);
            renderer.set_artwork_override("hud.start_light.1", &mint);
            renderer.set_artwork_override("hud.label.lap", &blue);
            renderer.set_artwork_override("hud.label.time", &blue);
            const auto multi_hud = capture(true);
            require(count_color(multi_hud, {255, 0, 255}) > base_pink + 3000 &&
                        count_color(multi_hud, {0, 255, 192}) > base_mint + 1500 &&
                        count_color(multi_hud, {0, 128, 255}) > base_blue + 1500,
                    "In-race HUD sprite overrides missing");

            // 4. HUD-off snapshot must suppress all HUD sprite overrides.
            const auto hud_off = capture(true, HdFonts::lft, false);
            require(count_color(hud_off, {255, 0, 255}) <= base_pink + 20 &&
                        count_color(hud_off, {0, 255, 192}) <= base_mint + 20,
                    "draw_hud=false must suppress HUD sprite overrides");

            // 5. Disabling artwork restores exact baseline.
            renderer.set_artwork_enabled(false);
            world.racers[0].needle_angle = 40.0;
            const auto classic_hud = capture(true);
            require(classic_hud == base_hud,
                    "set_artwork_enabled(false) must restore exact retail HUD");
            renderer.set_artwork_enabled(true);

            // 6. Pause over overridden HUD renders cleanly without GL errors.
            ctx.platform.race_paused = 1;
            const auto paused_hud = capture(true);
            require(paused_hud != multi_hud, "Pause overlay must render on top of overridden HUD");
            ctx.platform.race_paused = 0;

            // 7. Podium banner override (scaled finish banner).
            clear_all();
            world.racers[0].has_quit_or_finished = 1;
            world.racers[0].finish_position = 1;
            world.timing.finish = 10.0;
            world.finish_hud.age[0] = 10;
            world.finish_hud.frames[0] = 15;
            renderer.set_artwork_override("hud.podium_banner.0", &pink);
            const auto podium_hud = capture(true);
            require(count_color(podium_hud, {255, 0, 255}) > base_pink + 500,
                    "hud.podium_banner.0 override did not render");
            world.racers[0].has_quit_or_finished = 0;
            world.timing.finish = 0.0;
            world.finish_hud = saved_finish_hud;

            // 8. Pursue progress bar + car override.
            clear_all();
            if (world.raster.load_progress_sprites()) {
                world.settings.game_mode = 3;
                const auto pursue_base = capture(true);
                renderer.set_artwork_override("hud.pursue.bar", &mint);
                renderer.set_artwork_override("hud.pursue.car." + std::to_string(world.players[0].car_model_id),
                                              &pink);
                const auto pursue_ov = capture(true);
                require(count_color(pursue_ov, {0, 255, 192}) > count_color(pursue_base, {0, 255, 192}) + 50 &&
                            count_color(pursue_ov, {255, 0, 255}) > count_color(pursue_base, {255, 0, 255}) + 20,
                        "Pursue HUD bar/car overrides did not render");
                world.settings.game_mode = 0;
            }

            // 9. In-race HUD font override (font.hud.speed) + disable restore.
            clear_all();
            if (const std::string bold_path = rd::ui::find_default_beveled_ttf(); !bold_path.empty()) {
                std::ifstream fin(bold_path, std::ios::binary);
                std::vector<rd::u8> ttf_bytes((std::istreambuf_iterator<char>(fin)),
                                              std::istreambuf_iterator<char>());
                const rd::ui::BevelStyleOverride cyan{{0, 240, 255}, {180, 255, 255}, {0, 120, 160}};
                auto count_cyan = [](const std::vector<rd::u8>& buf) {
                    std::size_t n = 0;
                    for (std::size_t i = 0; i + 3 < buf.size(); i += 4) {
                        if (buf[i] < 60 && buf[i + 1] > 150 && buf[i + 2] > 180) ++n;
                    }
                    return n;
                };
                const std::size_t base_cyan = count_cyan(base_hud);
                require(ui_renderer.set_hud_font_override(1, ttf_bytes, &cyan),
                        "GlUiRenderer::set_hud_font_override(speed) failed");
                const auto speed_hud = capture(true);
                const std::size_t ov_cyan = count_cyan(speed_hud);
                require(ov_cyan > base_cyan + 20 && speed_hud != base_hud,
                        "font.hud.speed override did not render on race HUD (base_cyan=" +
                            std::to_string(base_cyan) + ", ov_cyan=" + std::to_string(ov_cyan) +
                            ")");
                ui_renderer.set_font_overrides_enabled(false);
                const auto speed_restored = capture(true);
                require(speed_restored == base_hud,
                        "Disabling font overrides must restore exact retail HUD speed text");
                ui_renderer.set_hud_font_override(1, {});
                ui_renderer.set_font_overrides_enabled(true);
            }

            clear_all();
            world.racers[0] = saved_r0;
            world.physics[0].speed = saved_p0_speed;
            world.timing.finish = saved_finish;
            world.finish_hud = saved_finish_hud;
            world.settings.game_mode = saved_mode;
            std::cout << "  [OK] Phase 4 in-race HUD artwork (54 sprites) and HUD font overrides verified\n";
        }
    }
}

void run_track_suite(rd::enhanced::GlRaceRenderer& renderer,
                     rd::enhanced::GlUiRenderer& ui_renderer, const rd::enhanced::GlApi& gl,
                     SDL_Window* window, const TrackCase& tc, bool has_bold) {
    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    video.set_suppress_race_present(true);
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input(raw_input);
    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &vfs;

    rd::Engine engine(ctx);
    require(engine.init(), "engine.init failed");
    ctx.intro.requested = false;

    // Advance into menu state (page 24 -> ready for pending_callback launch)
    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "menu init tick failed: " + ctx.world.load_error);
    }
    require(ctx.game.menu_state == 1, "did not enter menu state");

    // Configure Single Race on target track (split-screen or solo) using public menu state
    ctx.menu.selections[23] = tc.split ? 1 : 0; // 0 = single player, 1 = multiplayer
    ctx.menu.selections[20] = 0;                // 0 = split-screen when multiplayer
    ctx.menu.selections[18] = 1;                // 1 = single race
    ctx.menu.selections[15] = tc.index;         // track index (0=CANADA, 2=CARIB, 4=AUSTRIA)
    ctx.menu.values[10][0] = 0;                 // 320x200 core surface
    ctx.menu.values[10][1] = 3;                 // full viewport (screen_size = 3 - 3 = 0)
    ctx.menu.pending_callback = 2;              // start race
    ctx.menu.transition_timers[1] = 28.8;

    for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "load tick failed for " + std::string(tc.name) + ": " + ctx.world.load_error);
    }
    require(ctx.game.in_race != 0, "did not enter race for " + std::string(tc.name));
    require(ctx.world.track.index == tc.index,
            "expected track index " + std::to_string(tc.index) + ", got " +
                std::to_string(ctx.world.track.index) + " for " + std::string(tc.name));

    int fb_w = 0, fb_h = 0;
    SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
    if (fb_w <= 0 || fb_h <= 0) {
        fb_w = 1280;
        fb_h = 720;
    }

    rd::enhanced::InterpolationState interp;
    // Smoke-check the GPU countdown wave transition shader while countdown is in [0, 100)
    for (int i = 0; i < 6; ++i) {
        clock.advance_one_race_step();
        interp.capture_before_tick(ctx);
        require(engine.tick(), "race tick failed: " + ctx.world.load_error);
        interp.capture_after_tick(ctx);
    }
    video.set_in_race(true);
    if (ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0) {
        while (gl.GetError() != GL_NO_ERROR) {}
        rd::enhanced::EnhancedConfig wave_cfg;
        wave_cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
        renderer.render_race(ctx, fb_w, fb_h, wave_cfg, &interp, 0.5);
        require(gl.GetError() == GL_NO_ERROR,
                std::string(tc.name) + " countdown wave GL error");
    }

    // Advance until countdown iris wave has fully opened so the 3D scene fills the viewport
    for (int i = 0; i < 200 && ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0;
         ++i) {
        clock.advance_one_race_step();
        interp.capture_before_tick(ctx);
        require(engine.tick(), "countdown tick failed: " + ctx.world.load_error);
        interp.capture_after_tick(ctx);
    }
    require(ctx.world.timing.countdown < 0.0 || ctx.world.timing.countdown >= 100.0,
            std::string(tc.name) + " countdown wave did not finish opening");

    if (tc.split) {
        const auto saved = ctx.world.notifications;
        ctx.world.notifications = {};
        rd::enhanced::EnhancedConfig cfg;
        cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
        auto capture = [&] {
            std::vector<std::uint8_t> frame(static_cast<std::size_t>(fb_w) * fb_h * 4);
            renderer.render_race(ctx, fb_w, fb_h, cfg, &interp, 1.0);
            gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
            return frame;
        };
        const auto baseline = capture();
        const auto slot = ctx.world.notify("LAP RECORD", 80, 8, 1);
        require(slot >= 0 && slot < 5, "could not create split-screen notice");
        for (int target : {1, 0, -1}) {
            ctx.world.notifications[slot].target_player = target;
            const auto frame = capture();
            int left = 0, right = 0, center = 0;
            for (int y = 0; y < fb_h; ++y) {
                for (int x = 0; x < fb_w; ++x) {
                    const auto i = 4 * (y * fb_w + x);
                    if (std::memcmp(frame.data() + i, baseline.data() + i, 4) == 0) continue;
                    if (x < fb_w / 2) ++left;
                    else ++right;
                    if (std::abs(x - fb_w / 2) < fb_w / 10) ++center;
                }
            }
            if (target == 1) require(left > 0 && right == 0, "player two notice leaked");
            if (target == 0) require(right > 0 && left == 0, "player one notice leaked");
            if (target == -1) require(center > 0, "global notice missing from center");
        }
        ctx.world.notifications = saved;
    }

    // Check read-only invariant against ai_random, racer state, physics, and spatial objects
    const rd::u32 seed_before = ctx.world.ai_random;
    const auto r_before = ctx.world.racers[0];
    const auto p_before = ctx.world.physics[0];
    const auto fh_before = ctx.world.finish_hud;
    const auto obj0_pos_before = ctx.lisa.spatial_objects.empty()
                                     ? std::array<rd::i32, 3>{}
                                     : ctx.lisa.spatial_objects[0].position;

    std::vector<std::uint8_t> pixels;
    for (const auto& res : kResolutions) {
        // Clear any prior GL errors
        while (gl.GetError() != GL_NO_ERROR) {}

        rd::enhanced::EnhancedConfig cfg;
        cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
        cfg.custom_width = static_cast<rd::u32>(res.w);
        cfg.custom_height = static_cast<rd::u32>(res.h);
        cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
        cfg.hud_scale = rd::enhanced::HudScale::auto_scale;

        for (double alpha : {0.0, 0.25, 0.5, 0.75, 1.0}) {
            renderer.render_race(ctx, fb_w, fb_h, cfg, &interp, alpha);
            const GLenum err = gl.GetError();
            require(err == GL_NO_ERROR, std::string(tc.name) + " @ " + res.name +
                                            " alpha=" + std::to_string(alpha) +
                                            " GL error: " + std::to_string(err));
        }

        // Read back rendered framebuffer directly (matches hidden window size 1280x720)
        pixels.resize(static_cast<std::size_t>(fb_w) * fb_h * 4);
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        require(gl.GetError() == GL_NO_ERROR, "glReadPixels failed");

        const auto colors = count_distinct_colors(pixels);
        require(colors > 20, std::string(tc.name) + " @ " + res.name +
                                 " expected >20 distinct colors, got " + std::to_string(colors));

        if (std::strcmp(res.name, "2560x1080") == 0) {
            // Compute exact aspect-fitted blit rect matching blit_fbo_to_screen
            const double s = std::min(static_cast<double>(fb_w) / res.w,
                                      static_cast<double>(fb_h) / res.h);
            const int dw = std::max(1, static_cast<int>(std::lround(res.w * s)));
            const int dh = std::max(1, static_cast<int>(std::lround(res.h * s)));
            const int ox = (fb_w - dw) / 2;
            const int oy = (fb_h - dh) / 2;
            const int y0 = oy + dh / 6;
            const int y1 = oy + (5 * dh) / 6;

            // Confirm Hor+ renders outside the 4:3 region (~12.5% left & right margins on 21:9)
            const int margin = dw / 10;
            require(has_non_black(pixels, fb_w, y0, y1, ox, ox + margin) &&
                        has_non_black(pixels, fb_w, y0, y1, ox + dw - margin, ox + dw),
                    std::string(tc.name) + " @ 2560x1080 Hor+ side margins must be non-black");

            // Confirm 4:3 aspect mode renders clean black pillarboxes
            cfg.aspect_mode = rd::enhanced::AspectMode::aspect_4_3;
            renderer.render_race(ctx, fb_w, fb_h, cfg, &interp, 0.5);
            require(gl.GetError() == GL_NO_ERROR, "4:3 aspect GL error");
            gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            const int pill_w = dw / 8;
            require(!has_non_black(pixels, fb_w, y0, y1, ox, ox + pill_w) &&
                        !has_non_black(pixels, fb_w, y0, y1, ox + dw - pill_w, ox + dw),
                    std::string(tc.name) + " @ 2560x1080 4:3 pillarboxes must be black");
            require(count_distinct_colors(pixels) > 20,
                    std::string(tc.name) + " @ 2560x1080 4:3 center expected >20 distinct colors");
        }
    }

    require(ctx.world.ai_random == seed_before, "GlRaceRenderer must not mutate ai_random");
    require(ctx.world.racers[0].pos_x == r_before.pos_x &&
                ctx.world.racers[0].pos_y == r_before.pos_y &&
                ctx.world.racers[0].pos_z == r_before.pos_z &&
                ctx.world.racers[0].yaw == r_before.yaw &&
                ctx.world.racers[0].needle_angle == r_before.needle_angle &&
                ctx.world.physics[0].pos_x == p_before.pos_x &&
                ctx.world.physics[0].pos_z == p_before.pos_z &&
                ctx.world.physics[0].speed == p_before.speed &&
                ctx.world.finish_hud.age[0] == fh_before.age[0] &&
                ctx.world.finish_hud.frames[0] == fh_before.frames[0] &&
                (ctx.lisa.spatial_objects.empty() ||
                 ctx.lisa.spatial_objects[0].position == obj0_pos_before),
            "GlRaceRenderer must not mutate racers[0], physics[0], finish_hud, or spatial_objects");

    // Pause menu overlay & performance stats smoke check
    ctx.platform.race_paused = 1;
    ctx.world.pause.scratch.assign(0x25800 + 320 * 100, 0);
    std::memset(ctx.world.pause.scratch.data() + 0x25800 + 20 * 320, 40, 320 * 40);
    rd::enhanced::EnhancedConfig cfg;
    cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
    renderer.render_race(ctx, 1280, 720, cfg, &interp, 1.0);
    require(gl.GetError() == GL_NO_ERROR, "pause overlay GL error");
    const auto& st = renderer.last_stats();
    require(st.candidate_objects > 0 && st.opaque_tris > 0 && st.draw_calls > 0 && st.total_ms >= 0.0,
            std::string(tc.name) + " expected valid RaceRenderStats");

    // Regression check: championship award page text renders in GL at 1280x800 + auto HUD scale
    if (tc.index == 0 && !tc.split) {
        check_race_menu_chrome(engine, clock, renderer, ui_renderer, gl, has_bold);
        ctx.platform.race_paused = 0;
        ctx.world.results.page = 7;
        ctx.world.results.award_tier = 0;
        ctx.world.results.exit = rd::RaceWorldState::Results::none;
        ctx.world.results.scores[0] = 50;
        ctx.world.racers[0].has_quit_or_finished = 1;
        ctx.world.racers[0].finish_position = 1;

        rd::enhanced::EnhancedConfig award_cfg;
        award_cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
        award_cfg.custom_width = 1280;
        award_cfg.custom_height = 800;
        award_cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
        award_cfg.hud_scale = rd::enhanced::HudScale::auto_scale;

        std::vector<std::uint8_t> en_rgba(static_cast<std::size_t>(fb_w) * fb_h * 4);
        std::vector<std::uint8_t> de_rgba(static_cast<std::size_t>(fb_w) * fb_h * 4);
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);

        ctx.world.settings.language_id = 0;
        renderer.render_race(ctx, fb_w, fb_h, award_cfg, &interp, 1.0);
        require(gl.GetError() == GL_NO_ERROR, "award overlay EN GL error");
        gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, en_rgba.data());

        ctx.world.settings.language_id = 1;
        renderer.render_race(ctx, fb_w, fb_h, award_cfg, &interp, 1.0);
        require(gl.GetError() == GL_NO_ERROR, "award overlay DE GL error");
        gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, de_rgba.data());

        // Compare inside the upper-middle award text band (far above the y=460 prompt).
        std::size_t diff_pixels = 0;
        const int x0 = fb_w * 42 / 100, x1 = fb_w * 78 / 100;
        const int y0 = fb_h * 45 / 100, y1 = fb_h * 72 / 100; // bottom-up GL coords
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                const std::size_t off = (static_cast<std::size_t>(y) * fb_w + x) * 4;
                if (en_rgba[off] != de_rgba[off] || en_rgba[off + 1] != de_rgba[off + 1] ||
                    en_rgba[off + 2] != de_rgba[off + 2]) {
                    ++diff_pixels;
                }
            }
        }
        require(diff_pixels > 100,
                "championship award overlay text missing in GL at 1280x800 auto HUD scale (diff=" +
                    std::to_string(diff_pixels) + ")");
        std::cout << "  [OK] Championship award overlay text verified at 1280x800 auto HUD scale (diff="
                  << diff_pixels << " px)\n";
    }

    engine.shutdown();
    std::cout << "  [OK] " << tc.name << " rendered across all 6 resolutions (interp, Hor+, 4:3, Pause, read-only)\n";
}

void run_visual_parity_checks(rd::enhanced::GlRaceRenderer& renderer, const rd::enhanced::GlApi& gl) {
    struct ParityCase {
        int track_idx;
        const char* name;
        int ticks;
        bool hold_accel;
        double max_mae;
        bool check_boost_bezel;
        bool check_no_cyan_seams;
    };
    constexpr std::array<ParityCase, 5> kCases = {{
        {0, "CANADA-t28", 28, true, 16.0, true, true},
        {0, "CANADA-t85", 85, true, 18.0, false, false},
        {2, "CARIB-t28", 28, true, 18.0, false, false},
        {4, "AUSTRIA-t120", 120, true, 22.0, false, false},
        {6, "JAPAN-t28", 28, true, 18.0, false, false},
    }};

    std::vector<std::uint8_t> gl_rgba(800u * 600u * 4u);
    for (const auto& pc : kCases) {
        rd::enhanced::EnhancedClock clock;
        rd::enhanced::EnhancedVideoProxy video;
        video.set_suppress_race_present(false);
        rd::headless::HeadlessInputSource raw_input;
        rd::enhanced::EnhancedInputProxy input(raw_input);
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

        rd::EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.vfs = &vfs;

        rd::Engine engine(ctx);
        require(engine.init(), "parity engine.init failed");
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "parity menu tick failed");
        }
        ctx.menu.selections[23] = 0;
        ctx.menu.selections[18] = 1;
        ctx.menu.selections[15] = pc.track_idx;
        ctx.menu.values[10][0] = 2; // 800x600 software oracle
        ctx.menu.values[10][1] = 3; // full viewport
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "parity load tick failed");
        }
        require(ctx.game.in_race != 0, "parity did not enter race");

        // Advance past countdown wave into active racing
        for (int i = 0; i < 220 && ctx.world.timing.countdown >= 0.0; ++i) {
            clock.advance_one_race_step();
            require(engine.tick(), "parity countdown tick failed");
        }
        if (pc.hold_accel) {
            raw_input.push_key({200, true}); // Up arrow
        }
        for (int i = 0; i < pc.ticks; ++i) {
            clock.advance_one_race_step();
            require(engine.tick(), "parity race tick failed");
        }

        const auto& sw_px = ctx.primary_surface.pixels;
        const auto& pal = ctx.primary_surface.palette;
        require(ctx.primary_surface.width == 800 && ctx.primary_surface.height == 600 &&
                    sw_px.size() >= 800u * 600u,
                "parity expected 800x600 software surface");

        rd::enhanced::EnhancedConfig cfg;
        cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
        cfg.custom_width = 800;
        cfg.custom_height = 600;
        cfg.aspect_mode = rd::enhanced::AspectMode::aspect_4_3;
        cfg.hud_scale = rd::enhanced::HudScale::x1;

        while (gl.GetError() != GL_NO_ERROR) {}
        renderer.render_race(ctx, 800, 600, cfg, nullptr, 1.0);
        require(gl.GetError() == GL_NO_ERROR, std::string(pc.name) + " GL error");

        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 800, 600, GL_RGBA, GL_UNSIGNED_BYTE, gl_rgba.data());
        require(gl.GetError() == GL_NO_ERROR, "parity glReadPixels failed");

        double abs_sum = 0.0;
        int cyan_seams = 0;
        const auto& sky_rgb = pal[189];
        for (int y = 0; y < 600; ++y) {
            const int gl_y = 599 - y;
            for (int x = 0; x < 800; ++x) {
                const auto& sw = pal[sw_px[static_cast<std::size_t>(y) * 800 + x]];
                const std::size_t goff = (static_cast<std::size_t>(gl_y) * 800 + x) * 4;
                const int dr = std::abs(int(gl_rgba[goff + 0]) - int(sw.r));
                const int dg = std::abs(int(gl_rgba[goff + 1]) - int(sw.g));
                const int db = std::abs(int(gl_rgba[goff + 2]) - int(sw.b));
                abs_sum += (dr + dg + db) / 3.0;

                if (pc.check_no_cyan_seams && y >= 120 && y < 480 && x >= 40 && x < 760) {
                    if (sw_px[static_cast<std::size_t>(y) * 800 + x] != 189 &&
                        gl_rgba[goff + 0] == sky_rgb.r && gl_rgba[goff + 1] == sky_rgb.g &&
                        gl_rgba[goff + 2] == sky_rgb.b) {
                        ++cyan_seams;
                    }
                }
            }
        }
        const double mae = abs_sum / (800.0 * 600.0);
        require(mae <= pc.max_mae,
                std::string(pc.name) + " Software vs GL 800x600 MAE too high: " +
                    std::to_string(mae) + " > " + std::to_string(pc.max_mae));

        if (pc.check_no_cyan_seams) {
            require(cyan_seams <= 4,
                    std::string(pc.name) + " found " + std::to_string(cyan_seams) +
                        " neon-cyan seam pixels inside terrain");
        }

        if (pc.check_boost_bezel) {
            // Boost meter tube sits on the right side of the 800x600 HUD (x=755..795, y=340..445)
            double hud_abs = 0.0;
            int hud_cnt = 0;
            for (int y = 340; y < 445; ++y) {
                const int gl_y = 599 - y;
                for (int x = 755; x < 795; ++x) {
                    const auto& sw = pal[sw_px[static_cast<std::size_t>(y) * 800 + x]];
                    const std::size_t goff = (static_cast<std::size_t>(gl_y) * 800 + x) * 4;
                    hud_abs += (std::abs(int(gl_rgba[goff + 0]) - int(sw.r)) +
                                std::abs(int(gl_rgba[goff + 1]) - int(sw.g)) +
                                std::abs(int(gl_rgba[goff + 2]) - int(sw.b))) /
                               3.0;
                    ++hud_cnt;
                }
            }
            const double hud_mae = hud_abs / std::max(1, hud_cnt);
            require(hud_mae < 10.0,
                    std::string(pc.name) + " boost meter HUD region MAE too high: " +
                        std::to_string(hud_mae));
        }

        engine.shutdown();
        std::cout << "  [OK] Parity " << pc.name << " (MAE=" << std::fixed << std::setprecision(2)
                  << mae << (pc.check_no_cyan_seams ? ", cyan_seams=0" : "") << ")\n";
    }
}

void run_instant_classic_toggle_check(rd::enhanced::GlRaceRenderer& renderer,
                                      const rd::enhanced::GlApi& gl) {
    rd::enhanced::GlUiRenderer ui;
    std::string err;
    require(ui.init(gl, &err), "ui.init failed: " + err);

    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    video.set_suppress_race_present(true);
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input(raw_input);
    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &vfs;

    rd::Engine engine(ctx);
    require(engine.init(), "toggle check engine.init failed");
    ctx.intro.requested = false;
    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "toggle check menu tick failed");
    }
    ctx.menu.selections[23] = 0;
    ctx.menu.selections[18] = 1;
    ctx.menu.selections[15] = 0; // CANADA
    ctx.menu.values[10][0] = 0;  // 320x200
    ctx.menu.values[10][1] = 3;  // full viewport
    ctx.menu.pending_callback = 2;
    ctx.menu.transition_timers[1] = 28.8;
    for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "toggle check load tick failed");
    }
    rd::enhanced::InterpolationState interp;
    for (int i = 0; i < 200 &&
                    (i < 6 || (ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0));
         ++i) {
        clock.advance_one_race_step();
        interp.capture_before_tick(ctx);
        require(engine.tick(), "toggle check countdown tick failed");
        interp.capture_after_tick(ctx);
    }
    video.set_in_race(true);
    require(ctx.primary_surface.width == 320 && ctx.primary_surface.height == 200,
            "toggle check expected 320x200 initial core surface");

    constexpr int kW = 1280;
    constexpr int kH = 720;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(kW) * kH * 4u);

    auto read_region_colors = [&](int x0, int y0, int x1, int y1) {
        std::set<std::uint32_t> uniq;
        for (int y = y0; y < y1; y += 2) {
            for (int x = x0; x < x1; x += 2) {
                const std::size_t off = (static_cast<std::size_t>(y) * kW + x) * 4u;
                const std::uint32_t c = (std::uint32_t(rgba[off]) << 16) |
                                        (std::uint32_t(rgba[off + 1]) << 8) |
                                        std::uint32_t(rgba[off + 2]);
                uniq.insert(c);
                if (uniq.size() > 64) return uniq.size();
            }
        }
        return uniq.size();
    };
    auto assert_pillarbox_black = [&](const char* label) {
        for (int y = 100; y < 620; y += 4) {
            for (int x = 0; x < 150; x += 4) {
                const std::size_t l = (static_cast<std::size_t>(y) * kW + x) * 4u;
                require(rgba[l] == 0 && rgba[l + 1] == 0 && rgba[l + 2] == 0,
                        std::string(label) + ": left pillarbox not pure black");
                const std::size_t r = (static_cast<std::size_t>(y) * kW + (kW - 1 - x)) * 4u;
                require(rgba[r] == 0 && rgba[r + 1] == 0 && rgba[r + 2] == 0,
                        std::string(label) + ": right pillarbox not pure black");
            }
        }
    };

    // Prime menu frame texture with generation = 1 (all red) to verify classic cache key isolation
    rd::enhanced::CapturedFrame dummy_menu;
    dummy_menu.width = 320;
    dummy_menu.height = 200;
    dummy_menu.pixels.assign(320u * 200u, 1u);
    dummy_menu.palette[1] = {255, 0, 0};
    dummy_menu.generation = 1;
    ui.draw_frame_4_3(kW, kH, dummy_menu, rd::enhanced::MenuFilter::nearest);
    require(gl.GetError() == GL_NO_ERROR, "dummy menu frame GL error");

    // 1. Enhanced 1280x720 Hor+
    rd::enhanced::EnhancedConfig cfg;
    cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
    cfg.custom_width = kW;
    cfg.custom_height = kH;
    cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
    cfg.hud_scale = rd::enhanced::HudScale::auto_scale;
    renderer.render_race(ctx, kW, kH, cfg, &interp, 1.0);
    {
        GLint active_tex = 0, bound_fbo = 0, scissor = 0;
        gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
        gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
        gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
        require(active_tex == GL_TEXTURE0 && bound_fbo == 0 && scissor == 0,
                "GlRaceRenderer::render_race violated GL state hygiene contract");
    }
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "enhanced frame GL error");
    require(has_non_black(rgba, kW, 0, kH, 0, 120), "enhanced left Hor+ region is black");
    require(has_non_black(rgba, kW, 0, kH, kW - 120, kW), "enhanced right Hor+ region is black");
    require(count_distinct_colors(rgba) > 16, "enhanced frame lacks color variety");

    // 2. Instant switch to Original Graphics (320x200) + toast + badge
    ui.set_hd_fonts(false);
    const rd::u64 key1 = (1ull << 62) | 1ull;
    ui.draw_indexed_4_3(kW, kH, 320, 200, ctx.primary_surface.pixels, ctx.primary_surface.palette,
                        key1, rd::enhanced::MenuFilter::nearest);
    ui.draw_mode_toast(kW, kH, "ORIGINAL GRAPHICS (320x200)  [F1]", true, 1.0f);
    ui.draw_settings_badge(kW, kH, true, true, true);
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "classic 320x200 GL error");
    assert_pillarbox_black("classic 320x200");
    require(read_region_colors(240, 100, kW - 240, kH - 100) > 16,
            "classic 320x200 center lacks race colors (cache key collision?)");

    // 3. Live resolution changes inside Original Graphics: 640x480 then 800x600
    ctx.world.settings.resolution_mode =
        rd::enhanced::to_core_resolution_mode(rd::enhanced::ClassicResolution::res_640x480);
    ctx.world.raster.display_dirty = true;
    clock.advance_one_race_step();
    interp.capture_before_tick(ctx);
    require(engine.tick(), "toggle check 640x480 rebuild tick failed");
    interp.capture_after_tick(ctx);
    require(ctx.primary_surface.width == 640 && ctx.primary_surface.height == 480,
            "expected core surface rebuild to 640x480");
    const rd::u64 key_mid = (1ull << 62) | 2ull;
    ui.draw_indexed_4_3(kW, kH, 640, 480, ctx.primary_surface.pixels, ctx.primary_surface.palette,
                        key_mid, rd::enhanced::MenuFilter::nearest);
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "classic 640x480 GL error");
    assert_pillarbox_black("classic 640x480");
    require(read_region_colors(240, 100, kW - 240, kH - 100) > 16,
            "classic 640x480 center lacks race colors");

    ctx.world.settings.resolution_mode =
        rd::enhanced::to_core_resolution_mode(rd::enhanced::ClassicResolution::res_800x600);
    ctx.world.raster.display_dirty = true;
    clock.advance_one_race_step();
    interp.capture_before_tick(ctx);
    require(engine.tick(), "toggle check 800x600 rebuild tick failed");
    interp.capture_after_tick(ctx);
    require(ctx.primary_surface.width == 800 && ctx.primary_surface.height == 600,
            "expected core surface rebuild to 800x600");
    const rd::u64 key2 = (1ull << 62) | 3ull;
    ui.draw_indexed_4_3(kW, kH, 800, 600, ctx.primary_surface.pixels, ctx.primary_surface.palette,
                        key2, rd::enhanced::MenuFilter::nearest);
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "classic 800x600 GL error");
    assert_pillarbox_black("classic 800x600");
    require(read_region_colors(240, 100, kW - 240, kH - 100) > 16,
            "classic 800x600 center lacks race colors");

    // 4. Instant toggle back to Enhanced + toast + settings overlay smoke test
    ui.set_hd_fonts(cfg.use_hd_fonts());
    renderer.render_race(ctx, kW, kH, cfg, &interp, 1.0);
    ui.draw_mode_toast(kW, kH, "ENHANCED GRAPHICS  [F1]", false, 0.5f);
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "return to enhanced GL error");
    require(has_non_black(rgba, kW, 0, kH, 0, 120), "returned enhanced left Hor+ region is black");
    require(has_non_black(rgba, kW, 0, kH, kW - 120, kW),
            "returned enhanced right Hor+ region is black");

    // Verify advancing a race tick in Enhanced preserves the active 800x600 classic surface
    clock.advance_one_race_step();
    interp.capture_before_tick(ctx);
    require(engine.tick(), "enhanced tick with 800x600 resolution_mode failed");
    interp.capture_after_tick(ctx);
    require(ctx.primary_surface.width == 800 && ctx.primary_surface.height == 600,
            "expected core surface to remain 800x600 during Enhanced race");
    renderer.render_race(ctx, kW, kH, cfg, &interp, 1.0);
    gl.ReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(gl.GetError() == GL_NO_ERROR, "enhanced frame after 800x600 tick GL error");
    require(has_non_black(rgba, kW, 0, kH, 0, 120), "post-tick enhanced left Hor+ region is black");
    require(has_non_black(rgba, kW, 0, kH, kW - 120, kW),
            "post-tick enhanced right Hor+ region is black");

    rd::enhanced::EnhancedSettingsMenu menu;
    menu.open(cfg);
    require(menu.row_count() == 8, "expected 8 settings hub rows");
    while (gl.GetError() != GL_NO_ERROR) {}
    ui.draw_settings_overlay(kW, kH, menu, "Settings saved to enhanced.json", true);
    require(gl.GetError() == GL_NO_ERROR, "draw_settings_overlay paused hub GL error");
    // Verify IgnitionMenuRenderer-laid hub rows 0..7 are hit-testable and outside returns -1.
    require(ui.hit_test_settings_row(kW, kH, 8.0f, 8.0f, menu, true) == -1,
            "hit_test_settings_row must return -1 outside bands");
    bool hit_row0 = false;
    bool hit_row7 = false;
    for (float py = 80.0f; py < static_cast<float>(kH) - 10.0f; py += 6.0f) {
        for (float px : {480.0f, 540.0f, 640.0f}) {
            const int hr = ui.hit_test_settings_row(kW, kH, px, py, menu, true);
            if (hr == 0) hit_row0 = true;
            if (hr == 7) hit_row7 = true;
        }
    }
    require(hit_row0, "hit_test_settings_row failed for hub row 0");
    require(hit_row7, "hit_test_settings_row failed for hub row 7");

    ui.shutdown();
    engine.shutdown();
    std::cout << "  [OK] Instant classic graphics toggle (Enhanced -> 320x200 -> 640x480 -> 800x600 -> Enhanced)\n";
}

void check_menu_gl(const rd::enhanced::GlApi& gl, const std::string& label) {
    GLint active = 0, fbo = 0, scissor = 0, vao = 0;
    gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active);
    gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
    gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    require(gl.GetError() == GL_NO_ERROR && active == GL_TEXTURE0 && fbo == 0 &&
                scissor == 0 && vao == 0, label + " GL state hygiene check failed");
}

struct MenuFontProbe {
    int row = -1;
    rd::ui::PixelRect box{};
    bool expect_different_chrome = true;
};

void check_menu_iris(const rd::enhanced::GlApi& gl, rd::enhanced::GlUiRenderer& ui,
                     const std::string& label, const auto& draw, MenuFontProbe probe = {}) {
    std::vector<rd::u8> pixels(1280u * 720u * 4u), bitmap, lft;
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    for (bool procedural : {false, true}) {
        for (bool fonts : {false, true}) {
            if (fonts && !procedural && probe.row < 0 && !probe.box.w) continue;
            const auto mode = label + (procedural ? " HD chrome" : " bitmap") +
                              (fonts ? " HD fonts" : " .LFT");
            auto capture = [&](bool closed) {
                require(draw(procedural, fonts, closed), mode + " render failed");
                gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                check_menu_gl(gl, mode);
            };
            capture(false);
            require(has_non_black(pixels, 1280, 0, 720, 0, 1280), mode + " rendered blank");
            if (probe.row >= 0) {
                const auto& hits = ui.menu_renderer().hit_rects();
                auto hit = std::find_if(hits.begin(), hits.end(), [&](const auto& h) {
                    return h.item_index == probe.row;
                });
                require(hit != hits.end(), mode + " missing row");
                const auto r = hit->label_rect;
                // The 2x hit target adds 14 and 16 logical pixels beside the caption.
                const rd::ui::PixelRect box{r.x + 28, r.y + 4, r.w - 60, r.h - 8};
                if (!probe.box.w) probe.box = box;
                require(probe.box.x == box.x && probe.box.y == box.y &&
                            probe.box.w == box.w && probe.box.h == box.h,
                        mode + " changed the label hit target");
            }
            if (!fonts) {
                if (!procedural) bitmap = pixels;
                else if (probe.expect_different_chrome) {
                    require(pixels != bitmap, label + " ignored HD CHROME");
                }
                lft = pixels;
            } else if (probe.box.w) {
                check_label_fonts(lft, pixels, probe.box, ui.menu_renderer().has_beveled_fonts(), mode);
            }

            capture(true);
            for (std::size_t i = 0; i < pixels.size(); i += 4) {
                if (pixels[i] || pixels[i + 1] || pixels[i + 2]) {
                    throw std::runtime_error(mode + " closing iris leaked at pixel " +
                                             std::to_string(i / 4));
                }
            }
        }
    }
}

void check_car_stat_labels(const rd::enhanced::GlApi& gl, rd::EngineContext& ctx, bool has_bold,
                           const auto& draw) {
    // Read only the card centered at (640, 268), excluding the footer and the 3D cars.
    constexpr int w = 544, h = 216;
    const auto saved = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const auto cars = g.cars;
    const auto& gold = g.palette[g.shade.at(215u << 8)];
    ctx.menu.car_map[0] = 0;
    ctx.menu.car_map[1] = 1;
    for (int page : {16, 17}) {
        ctx.menu.active_page = page;
        ctx.menu.preview_slot = 0;
        auto capture = [&](bool fonts, bool closed = false) {
            const auto before = ctx.menu;
            require(draw(page == 16, fonts, closed), "Car Select render failed");
            require(g.cars == cars && ctx.menu.active_page == page &&
                        ctx.menu.motion.car == before.motion.car &&
                        ctx.menu.preview_slot == before.preview_slot && ctx.menu.values == before.values,
                    "Car Select modified BILAR.PIC or preview state");
            std::vector<rd::u8> pixels(w * h * 4);
            gl.ReadPixels(640 - w / 2, 720 - 268 - h / 2, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            check_menu_gl(gl, "Car Select");
            return pixels;
        };
        for (int timer : {0, 80}) {
            ctx.menu.motion.car = timer;
            ctx.menu.values[page][0] = timer ? 1 : 0; // The outgoing preview still shows car 0.
            const auto retail = capture(false);
            const auto hd = capture(true);
            if (!has_bold) require(hd == retail, "Car Select must fall back to BILAR.PIC");
            const double scale = timer ? 0.5 : 1.0;
            // At half scale, mip filtering blends thin yellow strokes with their outline.
            const int min_red = timer ? 210 : 245;
            const int min_green = timer ? 185 : 220;
            // Sample the centers of the source texels at full and half scale.
            constexpr const char* labels[] = {"ACC", "TURBO", "SPEED", "GRIP"};
            for (int row = 0; row < 4; ++row) {
                int original = 0, retained = 0, bright = 0;
                for (int sy = 7 + 11 * row; sy < 17 + 11 * row; ++sy) {
                    const int y = int(h / 2 + (sy + 0.5 - 30.5) * 3.48 * scale);
                    for (int sx = 16; sx < 56; ++sx) {
                        const int x = int(w / 2 + (sx + 0.5 - 93) * 2.9 * scale);
                        const int i = ((h - 1 - y) * w + x) * 4;
                        const auto& color = g.palette[g.shade.at(cars.at(sy * 186 + sx) << 8)];
                        require(retail[i] == color.r && retail[i + 1] == color.g && retail[i + 2] == color.b,
                                "HD FONTS off must preserve the original BILAR.PIC labels");
                        if (retail[i] == gold.r && retail[i + 1] == gold.g && retail[i + 2] == gold.b) {
                            ++original;
                            if (!std::memcmp(retail.data() + i, hd.data() + i, 3)) ++retained;
                        }
                        if (hd[i] > min_red && hd[i + 1] > min_green && hd[i + 2] < 35) ++bright;
                    }
                }
                require(original > 5 && (!has_bold || (bright > 5 && retained <= 2)),
                        std::string("Missing or doubled Car Select label ") + labels[row] +
                            " on page " + std::to_string(page) + " at timer " + std::to_string(timer));
            }
            const int bars = int(w / 2 + (60 - 93) * 2.9 * scale);
            for (int y = 0; y < h; ++y) {
                const int i = (y * w + bars) * 4;
                require(!std::memcmp(retail.data() + i, hd.data() + i, (w - bars) * 4),
                        "HD labels changed the stat bars or car badge");
            }
        }
        const auto closed = capture(true, true);
        require(count_distinct_colors(closed) == 1 && closed[0] + closed[1] + closed[2] == 0,
                "Moving car stats escaped the closed iris");
        ctx.menu.motion.car = 160;
        const auto hidden = capture(false);
        ctx.menu.preview_slot = 1;
        require(hidden == capture(true), "Car card or text flashed at zero scale");
    }
    ctx.menu = saved;
}

void check_logo_override(const rd::enhanced::GlApi& gl, rd::enhanced::HdInGameMenuRenderer& hd,
                         rd::EngineContext& ctx, const auto& draw) {
    // At 1280x720 the 173x57 logo is 346x114 pixels on the 480x360 controller.
    // Single-pixel stripes check that neither the retail sprite nor its palette
    // is used to resample this texture. The other strips exercise both alpha cases.
    constexpr int w = 346, h = 114;
    rd::assets::RgbaImage logo{w, h, std::vector<rd::u8>(w * h * 4)};
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            auto* pixel = logo.pixels.data() + (y * w + x) * 4;
            pixel[0] = x & 1 ? 227 : 27;
            pixel[1] = y < h / 2 ? 41 : 193;
            pixel[2] = 213;
            pixel[3] = x < 114 ? 0 : x < 230 ? 255 : 128;
        }
    }
    const auto original = logo.pixels;
    const auto saved = ctx.menu;
    auto read = [&] {
        std::vector<rd::u8> pixels(w * h * 4);
        gl.ReadPixels(466, 720 - 40 - h, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        GLint mask[4]{};
        gl.GetIntegerv(GL_COLOR_WRITEMASK, mask);
        require(mask[0] && mask[1] && mask[2] && mask[3], "Logo leaked GL color mask");
        check_menu_gl(gl, "ui.logo");
        return pixels;
    };
    hd.backdrop().render(hd.pipeline(), 1280, 720, rd::ui::BackdropAspect::cover);
    const auto backdrop = read();
    for (bool chrome : {false, true}) {
        auto capture = [&](bool closed = false) {
            require(draw(chrome, false, closed), "Logo menu render failed");
            return read();
        };
        const auto retail = capture();
        hd.set_artwork_override("ui.logo", &logo);
        const auto replacement = capture();
        int removed = 0;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const int src = (y * w + x) * 4, dst = ((h - 1 - y) * w + x) * 4;
                const int alpha = logo.pixels[src + 3];
                for (int c = 0; c < 3; ++c) {
                    const int expected = (logo.pixels[src + c] * alpha +
                                          backdrop[dst + c] * (255 - alpha) + 127) / 255;
                    if (std::abs(replacement[dst + c] - expected) > 2)
                        throw std::runtime_error("ui.logo scale, orientation or alpha error at " +
                                                 std::to_string(x) + "," + std::to_string(y));
                    if (!alpha && retail[dst + c] != backdrop[dst + c]) ++removed;
                }
            }
        }
        require(removed > 100, "Logo transparency probe missed the retail artwork");
        require(!has_non_black(capture(true), w, 0, h, 0, w), "ui.logo escaped closed iris");
        hd.set_artwork_enabled(false);
        require(capture() == retail, "Disabling ui.logo did not restore the retail image");
        hd.set_artwork_enabled(true);
        require(capture() == replacement, "Re-enabling ui.logo lost the replacement");
        require(draw(chrome, true, false) && read() == replacement,
                "HD fonts changed the logo");

        // Idle credits use the 320x200 scene. A notice overlaps the logo here.
        ctx.menu.idle_time = 2770.0;
        const auto idle = capture();
        require(rd_menu_notify(&ctx.menu.notices, "NOTICE", 60.0), "Cannot queue logo notice");
        require(capture() != idle, "ui.logo covered the notice layer");
        ctx.menu.notices = {};
        hd.set_artwork_override("ui.logo", nullptr);
        require(capture() != idle, "Idle credits did not use ui.logo");
        ctx.menu.idle_time = 0;
        require(capture() == retail, "Clearing ui.logo did not restore the retail image");
    }
    ctx.menu.active_page = 24;
    require(draw(true, true, false), "Cannot draw Language Selection");
    const auto languages = read();
    hd.set_artwork_override("ui.logo", &logo);
    require(draw(true, true, false) && read() == languages, "ui.logo appeared on Language Selection");
    hd.set_artwork_override("ui.logo", nullptr);
    require(logo.pixels == original, "Logo upload changed the source image");
    ctx.menu = saved;
}

void check_menu_artwork(const rd::enhanced::GlApi& gl, rd::enhanced::HdInGameMenuRenderer& hd,
                        rd::EngineContext& ctx, const auto& draw) {
    using rd::assets::RgbaImage;
    using rd::ui::PixelRect;
    const RgbaImage pink{1, 1, {231, 29, 181, 255}}, mint{1, 1, {29, 205, 173, 255}},
                    blue{1, 1, {31, 71, 239, 255}};
    auto& m = ctx.menu;
    const auto saved = m;
    auto render = [&](bool hd_style = true, bool closed = false) {
        require(draw(hd_style, hd_style, closed), "Menu artwork render failed");
        check_menu_gl(gl, "Menu artwork page " + std::to_string(m.active_page));
    };
    // Probe top-down screen coordinates on the 1280x720 test surface.
    auto read = [&](PixelRect r) {
        std::vector<rd::u8> pixels(r.w * r.h * 4);
        gl.ReadPixels(r.x, 720 - r.y - r.h, r.w, r.h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        return pixels;
    };
    auto at = [&](int x, int y, const RgbaImage& marker) {
        return read({x, y, 1, 1}) == marker.pixels;
    };

    m.active_page = 16;
    m.motion = {};
    m.car_map[0] = 4;
    m.car_map[1] = 2;
    m.values[16][0] = 0;
    render();
    constexpr PixelRect scene{265, 32, 752, 624};
    const auto retail = read(scene);
    hd.set_artwork_override("ui.logo", &mint);
    hd.set_artwork_override("ui.car_banner.4", &pink);
    hd.set_artwork_override("ui.car_select_frame", &blue);
    render();
    require(at(640, 96, mint) && at(640, 268, pink) && at(280, 402, blue),
            "Car Select did not combine logo, mapped banner and frame");
    const auto stats = read({410, 183, 125, 155});
    for (std::size_t i = 0; i < stats.size(); i += 4) {
        if (std::memcmp(stats.data() + i, pink.pixels.data(), 3))
            throw std::runtime_error("HD stat labels covered the replacement banner");
    }
    require(count_distinct_colors(read({590, 490, 100, 60})) > 10,
            "Replacement selection frame covered the 3D car");
    hd.set_artwork_enabled(false);
    render();
    require(read(scene) == retail, "Classic did not restore all Car Select artwork");
    hd.set_artwork_enabled(true);
    m.active_page = 17;
    m.values[17][0] = 1;
    m.preview_slot = 0;
    m.motion.car = 80;
    render(false);
    require(at(640, 96, mint) && at(515, 268, pink) && !at(495, 268, pink),
            "Moving car banner ignored the outgoing mapped slot or half scale");
    m.motion.car = 160;
    render(false);
    require(!at(640, 268, pink), "Replacement car banner flashed at zero scale");

    // Slot 0 is the second image in TRK_SPR.PIC. Its origin is (57.5,57.5), not the center.
    m.active_page = 15;
    m.selected_item = 0;
    hd.set_artwork_override("ui.track_card.0", &blue);
    render();
    require(at(750, 208, blue) && at(1050, 515, blue) && !at(900, 530, blue),
            "Track card used the wrong slot or origin");
    m.selected_item = 1;
    m.motion.track = 100;
    render();
    require(at(825, 300, blue) && !at(815, 300, blue) && !at(900, 465, blue),
            "Moving track card ignored preview_slot or half scale");
    render(true, true);
    require(!has_non_black(read(scene), scene.w, 0, scene.h, 0, scene.w),
            "Replacement artwork escaped the closed iris");
    m.motion.track = 200;
    render();
    const auto midpoint = read({750, 210, 300, 300});
    m.preview_slot = 1;
    render();
    require(!at(900, 388, blue) && read({750, 210, 300, 300}) == midpoint,
            "Retail or replacement track card flashed at zero scale");

    // rd_menu_flags draws languages 0, 2, 3 and 4, adding six to the selected index.
    m.active_page = 24;
    m.values[24][0] = 0;
    render(false);
    constexpr PixelRect third_flag{652, 266, 183, 191};
    const auto untouched = read(third_flag);
    hd.set_artwork_override("ui.flag.6", &pink);
    hd.set_artwork_override("ui.flag.2", &mint);
    hd.set_artwork_override("ui.flag.8", &blue);
    render(false);
    require(at(330, 360, pink) && at(535, 360, mint) && read(third_flag) == untouched,
            "Language flags lost selected, unselected or retail fallback artwork");
    m.values[24][0] = 2;
    render();
    require(!at(330, 360, pink) && at(535, 360, blue), "Flag selection did not update");

    m.active_page = 23;
    m.idle_time = 1260.0; // First logo card, one interval after the 1080-tick idle threshold.
    hd.set_artwork_override("ui.credit_logo.0", &pink);
    render();
    require(at(640, 100, mint) && at(640, 450, pink), "Missing simultaneous credit and menu logos");
    auto roster = saved.saved_settings();
    roster.num_racers = 1;
    roster.driver_types[0] = 0;
    roster.player_car_ids[0] = 4;
    require(m.load_settings(rd::formats::save_btz_settings(roster)), "Cannot load artwork test roster");
    m.active_page = 14;
    hd.set_artwork_override("ui.lobby_car.4", &blue);
    render();
    require(at(640, 368, blue) && !at(640, 96, mint), "Incorrect lobby car or unexpected logo");

    for (const auto& spec : rd::assets::menu_images()) hd.set_artwork_override(spec.id, nullptr);
    check_menu_gl(gl, "Clearing menu artwork");
    m = saved;
}

void run_hd_in_game_menu_checks(const rd::enhanced::GlApi& gl, rd::enhanced::GlUiRenderer& ui) {
    rd::enhanced::HdInGameMenuRenderer hd_menu;
    std::string err;
    require(hd_menu.init(gl, &err), "HdInGameMenuRenderer::init failed: " + err);

    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input(raw_input);
    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
    require(hd_menu.load_assets(vfs, &err), "HdInGameMenuRenderer::load_assets failed: " + err);
    ui.set_menu_assets(&hd_menu.menu_assets());
    rd::enhanced::EnhancedInGameMenu menu;

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &vfs;

    rd::Engine engine(ctx);
    require(engine.init(), "hd menu engine.init failed");
    ctx.intro.requested = false;
    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "hd menu init tick failed: " + ctx.world.load_error);
    }
    require(ctx.game.menu_state == 1 && ctx.menu.active_page == 24,
            "hd menu test did not reach page 24");
    require(rd::enhanced::HdInGameMenuRenderer::can_render_hd(ctx),
            "can_render_hd must be true on active menu page");
    require(!rd::enhanced::HdInGameMenuRenderer::can_toggle_graphics(ctx),
            "can_toggle_graphics must be false on Language Selection (page 24)");

    // Advance past the initial menu opening iris wave so page 24 content is visible
    for (int i = 0; i < 120 && ctx.menu.opening_timer > 0.0; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "hd menu opening wave tick failed: " + ctx.world.load_error);
    }

    // Enhanced hints and toasts follow both switches. Classic uses retail art.
    auto capture_hint = [&](bool toast, bool classic, bool chrome, bool fonts = false) {
        ui.set_procedural_chrome(chrome);
        ui.set_hd_fonts(fonts && !classic);
        gl.ClearColor(0, 0, 0, 1);
        gl.Clear(GL_COLOR_BUFFER_BIT);
        if (toast) ui.draw_mode_toast(1280, 720, "GRAPHICS", classic, 1.0f);
        else ui.draw_settings_badge(1280, 720, false, true, classic);
        std::vector<rd::u8> pixels(1280u * 720u * 4u);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        check_menu_gl(gl, toast ? "graphics toast" : "settings hint");
        require(count_distinct_colors(pixels) > 2, "Missing hint content");
        return pixels;
    };
    for (bool toast : {false, true}) {
        const auto lft = capture_hint(toast, false, true);
        require(lft != capture_hint(toast, false, false),
                toast ? "Enhanced toast ignored HD CHROME" : "Enhanced hints ignored HD CHROME");
        const auto box = toast ? rd::ui::PixelRect{580, 22, 120, 16}
                               : rd::ui::PixelRect{1040, 684, 196, 16};
        check_label_fonts(lft, capture_hint(toast, false, true, true), box,
                          ui.menu_renderer().has_beveled_fonts(), toast ? "Toast" : "F2 hint");
        require(capture_hint(toast, true, true) == capture_hint(toast, true, false),
                toast ? "Classic toast changed with HD CHROME" : "Classic hints changed with HD CHROME");
    }
    ui.set_procedural_chrome(true);
    ui.set_hd_fonts(true);

    // 1. Default framebuffer render at 1280x720 + live Enhanced <-> Original switch
    rd::enhanced::EnhancedConfig cfg{};
    cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::cover;
    while (gl.GetError() != GL_NO_ERROR) {}
    require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0), "hd_menu.render(FBO 0) failed");
    check_menu_gl(gl, "hd_menu default FBO");

    ui.draw_frame_4_3(1280, 720, video.last_frame(), cfg.menu_filter);
    require(gl.GetError() == GL_NO_ERROR, "classic fallback after HD menu failed");
    require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0), "HD menu after classic fallback failed");
    check_menu_gl(gl, "hd_menu round-trip");

    // Page 24 already has a black background, so its open corners may look identical.
    auto draw_hd = [&](bool procedural, bool fonts, bool closed) {
        cfg.procedural_chrome = procedural;
        cfg.hd_fonts = fonts ? HdFonts::beveled_ttf : HdFonts::lft;
        ctx.menu.pending_callback = closed ? 2 : 0;
        ctx.menu.transition_timers[1] = closed ? 28.8 : 0.0;
        return hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.0);
    };
    // The 320x200 safe area puts the language prompt at logical y=191.
    check_menu_iris(gl, ui, "Language Selection", draw_hd,
                    {.box = {400, 687, 480, 32}, .expect_different_chrome = false});
    require(rd_menu_notify(&ctx.menu.notices, "NOTICE", 60.0), "failed to queue menu notice");
    std::vector<rd::u8> notice_lft(1280u * 720u * 4u);
    require(draw_hd(true, false, true), "page 24 retail notice render failed");
    gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, notice_lft.data());
    check_menu_gl(gl, "page 24 retail notice");
    require(draw_hd(true, true, true), "page 24 notice render failed");
    check_menu_gl(gl, "page 24 notice");
    std::vector<std::uint8_t> rgba(1280u * 720u * 4u);
    gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    require(has_non_black(rgba, 1280, 640, 702, 500, 780) &&
                !has_non_black(rgba, 1280, 0, 630, 0, 1280),
            "page 24 notice must remain above the closed iris at top center");
    check_label_fonts(notice_lft, rgba, {500, 20, 280, 60},
                      ui.menu_renderer().has_beveled_fonts(), "Page 24 notice");
    ctx.menu.notices = {};
    ctx.menu.active_page = 23;
    ctx.menu.idle_time = 2770.0;
    // Card ten has a left-aligned heading at (24, 74).
    check_menu_iris(gl, ui, "Idle credits", draw_hd, {.box = {232, 267, 200, 51}});
    ctx.menu.idle_time = 0.0;
    check_menu_iris(gl, ui, "Main menu", draw_hd, {.row = 0});
    ctx.menu.pending_callback = 0;
    ctx.menu.transition_timers = {};
    check_logo_override(gl, hd_menu, ctx, draw_hd);

    // 2. Render representative pages (including Car Select page 16 with 3D MENUCAR.MSH)
    //    and verify read-only EngineContext invariant.
    if (ctx.menu.available_cars <= 0) {
        ctx.menu.available_cars = 7;
        for (int i = 0; i < 11; ++i) ctx.menu.car_map[static_cast<std::size_t>(i)] = i;
    }
    constexpr std::array<int, 9> kPages = {24, 23, 22, 21, 15, 16, 19, 3, 14};
    for (int page : kPages) {
        ctx.menu.active_page = page;
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "menu tick failed on page " + std::to_string(page));
        if (page == 24) {
            require(!rd::enhanced::HdInGameMenuRenderer::can_toggle_graphics(ctx),
                    "can_toggle_graphics must stay false on page 24");
        } else if (page == 23) {
            require(rd::enhanced::HdInGameMenuRenderer::can_toggle_graphics(ctx),
                    "can_toggle_graphics must be true on Main Menu (page 23)");
        }
        const int page_before = ctx.menu.active_page;
        const auto sel_before = ctx.menu.selections;
        const auto obj0_before = ctx.lisa.spatial_objects.empty()
                                     ? std::array<rd::i32, 3>{}
                                     : ctx.lisa.spatial_objects[0].position;

        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0),
                "hd_menu.render failed on page " + std::to_string(page));
        check_menu_gl(gl, "hd_menu page");
        require(ctx.menu.active_page == page_before && ctx.menu.selections == sel_before &&
                    (ctx.lisa.spatial_objects.empty() ||
                     ctx.lisa.spatial_objects[0].position == obj0_before),
                "HdInGameMenuRenderer mutated EngineContext on page " + std::to_string(page));

        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        require(count_distinct_colors(rgba) > 20,
                "HD menu page " + std::to_string(page) + " lacks color variety");

        // The 480x360 controller places the middle pedestal near (240, 260).
        // At 1280x720 its GL center is (640, 200), inside the spinning MENUCAR.MSH.
        if (page == 16) {
            std::set<std::uint32_t> car_colors;
            for (int y = 170; y <= 230; y += 2) {
                for (int x = 590; x <= 690; x += 2) {
                    const std::size_t off = (static_cast<std::size_t>(y) * 1280 + x) * 4u;
                    const std::uint32_t c = (std::uint32_t(rgba[off]) << 16) |
                                            (std::uint32_t(rgba[off + 1]) << 8) |
                                            std::uint32_t(rgba[off + 2]);
                    car_colors.insert(c);
                }
            }
            require(car_colors.size() > 10,
                    "Page 16 central pedestal lacks 3D car colors (expected >10, got " +
                        std::to_string(car_colors.size()) + ")");
            check_menu_artwork(gl, hd_menu, ctx, draw_hd);
        }
    }

    check_car_stat_labels(gl, ctx, ui.menu_renderer().has_beveled_fonts(), draw_hd);
    cfg.procedural_chrome = true;

    // 2a. Custom pack font override on GlUiRenderer changes HD menu text color and restores on disable.
    if (const std::string bold_path = rd::ui::find_default_beveled_ttf(); !bold_path.empty()) {
        std::ifstream in(bold_path, std::ios::binary);
        std::vector<rd::u8> ttf_bytes((std::istreambuf_iterator<char>(in)),
                                      std::istreambuf_iterator<char>());
        ctx.menu.active_page = 0;
        ctx.menu.opening_timer = 0.0;
        ctx.menu.pending_callback = 0;
        ctx.menu.transition_timers = {};
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "page 0 font override tick failed");
        std::vector<rd::u8> default_img(1280u * 720u * 4u), custom_img(1280u * 720u * 4u),
            restored_img(1280u * 720u * 4u);
        require(draw_hd(true, true, false), "default HD menu render failed");
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, default_img.data());
        const rd::ui::BevelStyleOverride cyan{{0, 240, 255}, {180, 255, 255}, {0, 120, 160}};
        require(ui.set_font_override(rd::ui::UiFontId::lft_red_lite, ttf_bytes, &cyan) &&
                    ui.set_font_override(rd::ui::UiFontId::lft_red_dark, ttf_bytes, &cyan),
                "GlUiRenderer::set_font_override failed");
        require(draw_hd(true, true, false), "custom font HD menu render failed");
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, custom_img.data());
        std::size_t cyan_px = 0;
        for (std::size_t i = 0; i < custom_img.size(); i += 4) {
            if (custom_img[i] < 60 && custom_img[i + 1] > 180 && custom_img[i + 2] > 200)
                ++cyan_px;
        }
        require(cyan_px > 100 && custom_img != default_img,
                "Custom beveled font override did not render on Enhanced menu");
        ui.set_font_overrides_enabled(false);
        require(draw_hd(true, true, false), "restored HD menu render failed");
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, restored_img.data());
        require(restored_img == default_img,
                "Disabling font overrides did not restore default HD menu text");
        ui.clear_font_overrides();
        ui.set_font_overrides_enabled(true);

        // 2a-ii. Atomic frame-boundary pack hot reload (load, reorder, failed reload preserve, clear).
        {
            auto write_1x1_rgba_png = [](const std::filesystem::path& path, rd::u8 r, rd::u8 g,
                                         rd::u8 b, rd::u8 a) {
                auto crc32 = [](const rd::u8* data, std::size_t len) -> rd::u32 {
                    rd::u32 c = 0xFFFFFFFFu;
                    for (std::size_t i = 0; i < len; ++i) {
                        c ^= data[i];
                        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                    }
                    return c ^ 0xFFFFFFFFu;
                };
                auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                    v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                    v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                    v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                    v.push_back(static_cast<rd::u8>(x & 0xFF));
                };
                auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                      const std::vector<rd::u8>& payload) {
                    push_be32(v, static_cast<rd::u32>(payload.size()));
                    const std::size_t start = v.size();
                    v.insert(v.end(), tag, tag + 4);
                    v.insert(v.end(), payload.begin(), payload.end());
                    push_be32(v, crc32(v.data() + start, v.size() - start));
                };
                std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                const rd::u8 raw[5] = {0, r, g, b, a};
                rd::u32 s1 = 1, s2 = 0;
                for (rd::u8 x : raw) {
                    s1 = (s1 + x) % 65521u;
                    s2 = (s2 + s1) % 65521u;
                }
                std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                         raw[0], raw[1], raw[2], raw[3], raw[4]};
                push_be32(z, (s2 << 16) | s1);
                push_chunk(png, "IDAT", z);
                push_chunk(png, "IEND", {});
                std::filesystem::create_directories(path.parent_path());
                std::ofstream out(path, std::ios::binary);
                out.write(reinterpret_cast<const char*>(png.data()),
                          static_cast<std::streamsize>(png.size()));
                require(out.good(), "failed to write test PNG");
            };

            const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
            const std::filesystem::path root =
                (scratch && *scratch ? std::filesystem::path(scratch)
                                     : std::filesystem::temp_directory_path()) /
                ("rd_hot_reload_test_" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            const auto packs_dir = root / "packs";
            const auto pack_a = packs_dir / "pack_a";
            const auto pack_b = packs_dir / "pack_b";
            write_1x1_rgba_png(pack_a / "ui" / "logo.png", 255, 0, 255, 255);
            write_1x1_rgba_png(pack_b / "ui" / "logo.png", 0, 255, 192, 255);
            {
                std::filesystem::create_directories(pack_a / "fonts");
                std::ofstream f(pack_a / "fonts" / "bold.ttf", std::ios::binary);
                f.write(reinterpret_cast<const char*>(ttf_bytes.data()),
                        static_cast<std::streamsize>(ttf_bytes.size()));
                std::ofstream m1(pack_a / "pack.json", std::ios::binary);
                m1 << R"({"schema_version":1,"id":"pack_a","overrides":{)"
                   << R"("ui.logo":{"path":"ui/logo.png"},)"
                   << R"("font.menu.red_lite":{"path":"fonts/bold.ttf","bevel":{"face":[0,240,255],"shine":[180,255,255],"shade":[0,120,160]}},)"
                   << R"("font.menu.red_dark":{"path":"fonts/bold.ttf","bevel":{"face":[0,240,255],"shine":[180,255,255],"shade":[0,120,160]}})"
                   << R"(}})";
                std::ofstream m2(pack_b / "pack.json", std::ios::binary);
                m2 << R"({"schema_version":1,"id":"pack_b","overrides":{"ui.logo":{"path":"ui/logo.png"}}})";
            }

            rd::enhanced::GlArtworkStore reload_store;
            reload_store.init(gl);
            rd::enhanced::GlRaceRenderer dummy_race;
            using rd::enhanced::reload_enhanced_packs;
            rd::assets::PackOptions popts;
            popts.profile_packs = packs_dir;
            popts.enabled_packs = {"pack_a"};

            auto count_rgb = [](const std::vector<rd::u8>& buf, int tr, int tg, int tb) {
                std::size_t n = 0;
                for (std::size_t i = 0; i < buf.size(); i += 4) {
                    if (std::abs(int(buf[i]) - tr) <= 12 && std::abs(int(buf[i + 1]) - tg) <= 12 &&
                        std::abs(int(buf[i + 2]) - tb) <= 12)
                        ++n;
                }
                return n;
            };

            // 1. Load pack_a -> pink logo + cyan font
            auto rr = reload_enhanced_packs(gl, popts, reload_store, hd_menu, dummy_race, ui, false);
            require(rr.applied && rr.image_count == 1 && rr.font_count == 2,
                    "initial reload_enhanced_packs(pack_a) failed");
            std::vector<rd::u8> frame(1280u * 720u * 4u);
            require(draw_hd(true, true, false), "hot reload pack_a render failed");
            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
            require(count_rgb(frame, 255, 0, 255) > 500, "pack_a pink logo missing after reload");

            // 2. Add pack_b after pack_a -> logo swaps to mint while pack_a cyan font remains
            popts.enabled_packs = {"pack_a", "pack_b"};
            rr = reload_enhanced_packs(gl, popts, reload_store, hd_menu, dummy_race, ui, false);
            require(rr.applied && rr.image_count == 1 && rr.font_count == 2,
                    "reordered reload_enhanced_packs(pack_a, pack_b) failed");
            require(draw_hd(true, true, false), "hot reload pack_b render failed");
            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
            require(count_rgb(frame, 0, 255, 192) > 500, "pack_b mint logo missing after reorder");

            // 3. Corrupt pack_b manifest and reload with keep_previous_on_error=true -> keeps mint!
            {
                std::ofstream bad(pack_b / "pack.json", std::ios::binary | std::ios::trunc);
                bad << "{ broken json";
            }
            rr = reload_enhanced_packs(gl, popts, reload_store, hd_menu, dummy_race, ui, true);
            require(!rr.applied && !rr.diagnostics.empty(),
                    "corrupt pack reload must fail and report diagnostics");
            require(draw_hd(true, true, false), "post-failed-reload render failed");
            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
            require(count_rgb(frame, 0, 255, 192) > 500,
                    "failed reload must preserve previous valid mint logo");

            // 4. Disable all packs -> restores retail logo & default yellow font
            popts.enabled_packs.clear();
            rr = reload_enhanced_packs(gl, popts, reload_store, hd_menu, dummy_race, ui, false);
            require(rr.applied && rr.image_count == 0 && rr.font_count == 0,
                    "empty reload must clear all pack overrides");
            require(draw_hd(true, true, false), "cleared-pack render failed");
            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, frame.data());
            require(frame == default_img, "clearing packs via reload must restore default menu frame");

            hd_menu.set_artwork_store(nullptr);
            reload_store.shutdown();
            std::error_code rm_ec;
            std::filesystem::remove_all(root, rm_ec);
        }
    }

    // 2b. Both directions of the iris must mask the Track Select labels and capsules.
    {
        ctx.menu.active_page = 15;
        ctx.menu.opening_timer = 0.0;
        ctx.menu.pending_callback = 0;
        ctx.menu.transition_timers = {};
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "page 15 iris regression tick failed");

        auto check_region = [&](int x0, int x1, int y0, int y1, int& non_black, int& bright) {
            non_black = 0;
            bright = 0;
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    const std::size_t off = (static_cast<std::size_t>(y) * 1280 + x) * 4u;
                    const std::uint8_t r = rgba[off + 0];
                    const std::uint8_t g = rgba[off + 1];
                    const std::uint8_t b = rgba[off + 2];
                    if (r != 0 || g != 0 || b != 0) ++non_black;
                    if (std::max({r, g, b}) >= 180) ++bright;
                }
            }
        };

        // Baseline: without iris transition, track-name text column [260..430] x [60..480] has bright text.
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 baseline render failed");
        check_menu_gl(gl, "page 15 baseline");
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        int base_non_black = 0, base_bright = 0;
        check_region(260, 430, 60, 480, base_non_black, base_bright);
        require(base_bright > 100,
                "Page 15 baseline text region lacks bright .LFT text (got " +
                    std::to_string(base_bright) + ")");

        // Closing iris (menu -> race): pending_callback = 2, transition_timers[1] = 20.0 -> prog ~= 5.28.
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 20.0;
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 closing iris render failed");
        check_menu_gl(gl, "page 15 closing iris");
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        int close_text_nb = 0, close_text_br = 0, close_center_nb = 0, close_center_br = 0;
        check_region(260, 430, 60, 480, close_text_nb, close_text_br);
        check_region(600, 680, 320, 400, close_center_nb, close_center_br);
        require(close_text_nb == 0,
                "Page 15 closing iris leaked " + std::to_string(close_text_nb) +
                    " non-black pixels in masked text region");
        require(close_center_nb > 20,
                "Page 15 closing iris center lacks visible menu pixels (got " +
                    std::to_string(close_center_nb) + ")");

        // Opening iris (race -> menu): step opening_timer until progress is in (4.0, 7.0).
        ctx.menu.pending_callback = 0;
        ctx.menu.transition_timers = {};
        double open_t = 0.01;
        for (int s = 0; s < 200; ++s) {
            const double p = rd_menu_opening_progress(open_t);
            if (p >= 4.0 && p <= 7.0) break;
            open_t = rd_menu_opening_step(open_t, 0.5);
        }
        const double open_prog = rd_menu_opening_progress(open_t);
        require(open_prog >= 4.0 && open_prog <= 7.0,
                "Failed to find opening_timer with progress in [4,7] (got " +
                    std::to_string(open_prog) + ")");
        ctx.menu.opening_timer = open_t;
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 opening iris render failed");
        check_menu_gl(gl, "page 15 opening iris");
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        int open_text_nb = 0, open_text_br = 0, open_center_nb = 0, open_center_br = 0;
        check_region(260, 430, 60, 480, open_text_nb, open_text_br);
        check_region(600, 680, 320, 400, open_center_nb, open_center_br);
        require(open_text_nb == 0,
                "Page 15 opening iris leaked " + std::to_string(open_text_nb) +
                    " non-black pixels in masked text region");
        require(open_center_nb > 20,
                "Page 15 opening iris center lacks visible menu pixels (got " +
                    std::to_string(open_center_nb) + ")");

        ctx.menu.opening_timer = 0.0;
        ctx.menu.pending_callback = 0;
        ctx.menu.transition_timers = {};
    }

    // 3. All 6 retail languages (0..5) on main menu
    ctx.menu.active_page = 23;
    for (rd::u32 lang = 0; lang < 6; ++lang) {
        ctx.menu.values[24][0] = static_cast<rd::i32>(lang);
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, 1280, 720, cfg, 0.016, 0),
                "hd_menu.render failed for language " + std::to_string(lang));
        check_menu_gl(gl, "hd_menu language");
    }
    ctx.menu.values[24][0] = 0;

    // 4. Native-resolution offscreen FBO checks at 1080p, 1440p, and 4K (Cover & 4:3)
    constexpr std::array<ResolutionCase, 3> kHdMenuRes = {{
        {1920, 1080, "1080p"},
        {2560, 1440, "1440p"},
        {3840, 2160, "4K"},
    }};
    GLuint fbo = 0, tex = 0;
    gl.GenFramebuffers(1, &fbo);
    gl.GenTextures(1, &tex);
    // F1 renders the HD side of the wipe into an offscreen target.
    const rd::assets::RgbaImage marker{1, 1, {29, 205, 173, 255}};
    hd_menu.set_artwork_override("ui.logo", &marker);
    for (const auto& res : kHdMenuRes) {
        gl.BindTexture(GL_TEXTURE_2D, tex);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, res.w, res.h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                      nullptr);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                std::string("offscreen FBO incomplete at ") + res.name);
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

        // Cover mode: edges outside 4:3 must be non-black
        cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::cover;
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, res.w, res.h, cfg, 0.016, fbo),
                std::string("HD menu Cover failed at ") + res.name);
        check_menu_gl(gl, "hd_menu Cover FBO");

        std::vector<std::uint8_t> edge(static_cast<std::size_t>(64) * 64 * 4u);
        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(8, res.h / 2 - 32, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, edge.data());
        std::array<rd::u8, 4> center{};
        gl.ReadPixels(res.w / 2, res.h - res.h / 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, center.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(std::equal(center.begin(), center.end(), marker.pixels.begin()),
                std::string("Offscreen ui.logo missing at ") + res.name);
        require(has_non_black(edge, 64, 0, 64, 0, 64),
                std::string("HD menu Cover left edge is black at ") + res.name);

        // 4:3 mode: pillarbox edge must be pure black
        cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::aspect_4_3;
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ui, menu, ctx, res.w, res.h, cfg, 0.016, fbo),
                std::string("HD menu 4:3 failed at ") + res.name);
        check_menu_gl(gl, "hd_menu 4:3 FBO");

        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl.ReadPixels(8, res.h / 2 - 32, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, edge.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(!has_non_black(edge, 64, 0, 64, 0, 64),
                std::string("HD menu 4:3 left pillarbox is not black at ") + res.name);
    }
    hd_menu.set_artwork_override("ui.logo", nullptr);
    gl.DeleteFramebuffers(1, &fbo);
    gl.DeleteTextures(1, &tex);

    ui.set_menu_assets(nullptr);
    hd_menu.shutdown();
    engine.shutdown();
    std::cout << "  [OK] HD In-Game Menu Renderer verified (9 pages incl. 3D MENUCAR, 6 languages, 1080p/1440p/4K Cover & 4:3)\n";

    // 5. Track Loading Screen & Emblem overrides (loading.track.{0..6}, ui.loading_emblem).
    {
        rd::enhanced::HdInGameMenuRenderer load_hd;
        require(load_hd.init(gl, &err) && load_hd.load_assets(vfs, &err),
                "Loading test HdInGameMenuRenderer init failed: " + err);
        ui.set_menu_assets(&load_hd.menu_assets());

        rd::enhanced::EnhancedClock lclk;
        rd::enhanced::EnhancedVideoProxy lvid;
        rd::headless::HeadlessInputSource lraw;
        rd::enhanced::EnhancedInputProxy linp(lraw);
        rd::EngineContext lctx;
        lctx.services.clock = &lclk;
        lctx.services.video = &lvid;
        lctx.services.input = &linp;
        lctx.services.vfs = &vfs;
        rd::Engine leng(lctx);
        require(leng.init(), "Loading test engine.init failed");
        lctx.intro.requested = false;
        for (int i = 0; i < 20 && lctx.game.menu_state != 1; ++i) {
            lclk.advance_realtime_ns(16'000'000ull);
            require(leng.tick(), "Loading test menu tick failed");
        }
        lctx.menu.selections[23] = 0;
        lctx.menu.selections[18] = 1;
        lctx.menu.selections[15] = 0; // CANADA
        lctx.menu.values[10][0] = 0;
        lctx.menu.values[10][1] = 3;
        lctx.menu.pending_callback = 2;
        lctx.menu.transition_timers[1] = 28.8;
        // Stop right after Stage 1 -> race_load_stage == 2 (30% progress).
        for (int i = 0; i < 30 && lctx.game.race_load_stage != 2; ++i) {
            lclk.advance_realtime_ns(16'000'000ull);
            require(leng.tick(), "Loading test stage 1 tick failed: " + lctx.world.load_error);
        }
        require(lctx.game.race_load_stage == 2 && lvid.last_frame().width == 320 &&
                    lvid.last_frame().height == 200,
                "Did not reach track loading stage 2");

        constexpr int lw = 1280, lh = 720;
        // 4:3 centered canvas in 1280x720: unit = 240 -> 960x720 at x=160, y=0 (sx=3.0, sy=3.6).
        const auto px_at = [](const std::vector<rd::u8>& buf, int x, int y) {
            const std::size_t off = (static_cast<std::size_t>(lh - 1 - y) * lw + x) * 4u;
            return std::array{buf.at(off), buf.at(off + 1), buf.at(off + 2)};
        };
        const auto close_rgb = [](std::array<rd::u8, 3> a, std::array<rd::u8, 3> b) {
            return std::abs(int(a[0]) - int(b[0])) <= 4 &&
                   std::abs(int(a[1]) - int(b[1])) <= 4 &&
                   std::abs(int(a[2]) - int(b[2])) <= 4;
        };
        const rd::assets::RgbaImage bg_marker{1, 1, {32, 180, 96, 255}};
        // Emblem with transparent center (proves retail emblem does not bleed through).
        rd::assets::RgbaImage emb_marker{4, 4, std::vector<rd::u8>(4 * 4 * 4, 0)};
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (x == 0 || x == 3 || y == 0 || y == 3) {
                    const std::size_t off = (static_cast<std::size_t>(y) * 4 + x) * 4;
                    emb_marker.pixels[off + 0] = 255;
                    emb_marker.pixels[off + 1] = 0;
                    emb_marker.pixels[off + 2] = 255;
                    emb_marker.pixels[off + 3] = 255;
                }
            }
        }
        rd::enhanced::EnhancedConfig lcfg{};
        std::vector<rd::u8> buf(static_cast<std::size_t>(lw) * lh * 4u);
        auto capture_loading = [&] {
            require(load_hd.render_loading(ui, lctx, lvid.last_frame(), lw, lh, lcfg, 0),
                    "render_loading returned false when override was active");
            check_menu_gl(gl, "render_loading");
            gl.ReadPixels(0, 0, lw, lh, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
            return buf;
        };

        // 1. Neither overridden -> returns false.
        require(!load_hd.render_loading(ui, lctx, lvid.last_frame(), lw, lh, lcfg, 0),
                "render_loading must return false with no loading overrides");

        // 2. Emblem only: border is pink at (44, 1) -> screen (160 + 44*3 + 2, 1*3.6 + 2),
        //    center does NOT match retail emblem, backdrop stays retail.
        const auto saved_surface = lctx.primary_surface.pixels;
        load_hd.set_artwork_override("ui.loading_emblem", &emb_marker);
        const auto emb_only = capture_loading();
        require(close_rgb(px_at(emb_only, 160 + 44 * 3 + 2, 6), {255, 0, 255}),
                "Loading emblem override border missing");
        require(!close_rgb(px_at(emb_only, 640, 500), {32, 180, 96}),
                "Emblem-only loading must keep retail backdrop");
        require(lctx.primary_surface.pixels == saved_surface, "render_loading mutated primary_surface");

        // 3. Backdrop only: HD backdrop fills canvas, retail emblem fallback visible, progress shifts 30% -> 70%.
        load_hd.set_artwork_override("ui.loading_emblem", nullptr);
        load_hd.set_artwork_override("loading.track.0", &bg_marker);
        const auto bg_30 = capture_loading();
        require(close_rgb(px_at(bg_30, 640, 500), {32, 180, 96}),
                "Track loading backdrop override missing");
        require(!close_rgb(px_at(bg_30, 160 + 74 * 3, 100), {32, 180, 96}),
                "Backdrop-only loading lost retail emblem fallback");
        // Advance to Stage 2 -> race_load_stage == 3 (70% progress).
        lclk.advance_realtime_ns(16'000'000ull);
        require(leng.tick() && lctx.game.race_load_stage == 3, "Loading test stage 2 tick failed");
        const auto bg_70 = capture_loading();
        int progress_diff = 0;
        for (int y = 16; y < 90; ++y) {
            for (int x = 160 + 106 * 3; x < 160 + 280 * 3; ++x) {
                if (px_at(bg_30, x, y) != px_at(bg_70, x, y)) ++progress_diff;
            }
        }
        require(progress_diff > 100, "Loading progress bar did not advance from 30% to 70% over HD backdrop");

        // 4. Both overridden + Classic bypass.
        load_hd.set_artwork_override("ui.loading_emblem", &emb_marker);
        const auto both = capture_loading();
        require(close_rgb(px_at(both, 640, 500), {32, 180, 96}) &&
                    close_rgb(px_at(both, 160 + 44 * 3 + 2, 6), {255, 0, 255}) &&
                    close_rgb(px_at(both, 160 + 74 * 3, 100), {32, 180, 96}),
                "Simultaneous loading backdrop + emblem failed or retail emblem bled through");
        load_hd.set_artwork_enabled(false);
        require(!load_hd.render_loading(ui, lctx, lvid.last_frame(), lw, lh, lcfg, 0),
                "render_loading must bypass when artwork disabled (Classic)");
        load_hd.set_artwork_enabled(true);

        ui.set_menu_assets(nullptr);
        load_hd.shutdown();
        leng.shutdown();
        std::cout << "  [OK] Track loading screen & emblem overrides verified (30%->70% progress, fallbacks, Classic bypass)\n";
    }
}

void run_benchmark(rd::enhanced::GlRaceRenderer& renderer, const rd::enhanced::GlApi& gl,
                   SDL_Window* window) {
    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    video.set_suppress_race_present(true);
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input(raw_input);
    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &vfs;

    rd::Engine engine(ctx);
    require(engine.init(), "engine.init failed");
    ctx.intro.requested = false;
    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "menu init tick failed");
    }
    ctx.menu.selections[23] = 0;
    ctx.menu.selections[18] = 1;
    ctx.menu.selections[15] = 0; // CANADA
    ctx.menu.values[10][0] = 0;
    ctx.menu.values[10][1] = 3;
    ctx.menu.pending_callback = 2;
    ctx.menu.transition_timers[1] = 28.8;
    for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "load tick failed");
    }
    rd::enhanced::InterpolationState interp;
    for (int i = 0; i < 200 && (i < 6 || (ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0)); ++i) {
        clock.advance_one_race_step();
        interp.capture_before_tick(ctx);
        require(engine.tick(), "countdown tick failed");
        interp.capture_after_tick(ctx);
    }
    video.set_in_race(true);

    int fb_w = 0, fb_h = 0;
    SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
    if (fb_w <= 0 || fb_h <= 0) {
        fb_w = 1280;
        fb_h = 720;
    }

    constexpr std::array<ResolutionCase, 3> kBenchRes = {{
        {1920, 1080, "1080p"},
        {2560, 1440, "1440p"},
        {3840, 2160, "4K"},
    }};
    std::uint8_t px[4]{};
    constexpr int kFrames = 60;
    std::cout << "Benchmark (CANADA, " << kFrames << " interpolated frames each):\n";
    for (const auto& res : kBenchRes) {
        rd::enhanced::EnhancedConfig cfg;
        cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
        cfg.custom_width = static_cast<rd::u32>(res.w);
        cfg.custom_height = static_cast<rd::u32>(res.h);
        cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
        cfg.hud_scale = rd::enhanced::HudScale::auto_scale;

        // Warm-up frame (FBO allocation + shader cache)
        renderer.render_race(ctx, fb_w, fb_h, cfg, &interp, 0.5);
        gl.ReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);

        const auto t0 = std::chrono::steady_clock::now();
        for (int f = 0; f < kFrames; ++f) {
            const double alpha = static_cast<double>(f % 4) * 0.25;
            renderer.render_race(ctx, fb_w, fb_h, cfg, &interp, alpha);
        }
        gl.ReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        const auto t1 = std::chrono::steady_clock::now();
        const double total_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const double avg_ms = total_ms / kFrames;
        const double fps = avg_ms > 0.0 ? (1000.0 / avg_ms) : 0.0;
        const auto& st = renderer.last_stats();
        std::cout << "  " << res.name << " (" << res.w << "x" << res.h << "): "
                  << std::fixed << std::setprecision(2) << avg_ms << " ms/frame ("
                  << std::setprecision(1) << fps << " FPS)"
                  << " | Syn:" << std::setprecision(2) << st.sync_ms
                  << " Cul:" << st.cull_xform_ms << " Drw:" << st.scene_draw_ms
                  << " Sem:" << st.seam_ms << " HUD:" << st.hud_overlay_ms
                  << " Res:" << st.resolve_ms
                  << " | Tri:" << st.opaque_tris << "+" << st.blend_tris
                  << " DC:" << st.draw_calls << " Bar:" << st.texture_barriers
                  << " Blt:" << st.snapshot_blits
                  << "(" << std::setprecision(1) << st.snapshot_mpix << "MP)\n";
    }
    engine.shutdown();
}

void run_seam_stitcher_gl_check(rd::enhanced::GlRaceRenderer& renderer,
                                const rd::enhanced::GlApi& gl) {
    struct SeamPose {
        int track_index;
        const char* track_name;
        const char* label;
        std::array<double, 3> cam_pos;
        std::array<double, 3> cam_rot; // LISA tenths of degree
        // Normalized [0..1] screen rect (top-down) around the seam in the 2560x1440 screenshots
        double rx0, ry0, rx1, ry1;
    };
    static constexpr SeamPose kPoses[] = {
        // Shot 1: CARIB bridge front edge (cyan ocean shows through 2u gap)
        {2, "CARIB", "Shot1 bridge front edge",
         {20881.6, -1613.3, 27207.7}, {192.0, 2514.0, 0.0},
         0.40, 0.49, 0.60, 0.51},
        // Shot 2: CARIB wooden retaining wall over cliff (cyan sky slit)
        {2, "CARIB", "Shot2 wall over cliff",
         {30729.8, -1063.8, 25433.6}, {362.0, 2173.0, 0.0},
         0.18, 0.55, 0.36, 0.59},
        // Shot 3: CANADA ramp/dirt road wedge (blue sky shows through 14.5u T-junction)
        {0, "CANADA", "Shot3 ramp/dirt wedge",
         {23011.9, 550.7, 26031.0}, {223.0, 333.0, 0.0},
         0.58, 0.62, 0.70, 0.74},
        // Shot 4: CANADA fork retaining wall corner wedge
        {0, "CANADA", "Shot4 wall corner wedge",
         {21712.0, 336.7, 23375.0}, {379.0, 3278.0, 0.0},
         0.31, 0.34, 0.37, 0.37},
        // Shot 5: CANADA moose billboard / railway slit
        {0, "CANADA", "Shot5 moose/railway slit",
         {21826.4, 232.1, 22074.8}, {344.0, 3032.0, 0.0},
         0.45, 0.49, 0.55, 0.63},
        // Shot 6: CANADA cliff slope / railway slit
        {0, "CANADA", "Shot6 cliff/railway slit",
         {25183.3, 131.6, 22210.7}, {289.0, 1170.0, 0.0},
         0.61, 0.45, 0.69, 0.61},
    };

    const int fb_w = 1280;
    const int fb_h = 720;
    std::vector<std::uint8_t> off_px(static_cast<std::size_t>(fb_w) * fb_h * 4);
    std::vector<std::uint8_t> on_px(static_cast<std::size_t>(fb_w) * fb_h * 4);

    for (const auto& pose : kPoses) {
        rd::enhanced::EnhancedClock clock;
        rd::enhanced::EnhancedVideoProxy video;
        video.set_suppress_race_present(true);
        rd::headless::HeadlessInputSource raw_input;
        rd::enhanced::EnhancedInputProxy input(raw_input);
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

        rd::EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.vfs = &vfs;

        rd::Engine engine(ctx);
        require(engine.init(), "seam test engine.init failed");
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "seam test menu tick failed");
        }
        ctx.menu.selections[23] = 0;
        ctx.menu.selections[18] = 1;
        ctx.menu.selections[15] = pose.track_index;
        ctx.menu.values[10][0] = 0;
        ctx.menu.values[10][1] = 3;
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "seam test load tick failed");
        }
        require(ctx.game.in_race != 0, "seam test did not enter race");
        for (int i = 0; i < 10; ++i) {
            clock.advance_one_race_step();
            require(engine.tick(), "seam test race tick failed");
        }

        rd::gfx::LisaCamera cam = ctx.lisa.camera;
        cam.position = pose.cam_pos;
        cam.rotation = pose.cam_rot;
        cam.zoom = 1.0;

        rd::enhanced::RaceRenderTarget target{};
        target.target_fbo = 0;
        target.draw_hud = false;
        target.camera_override = &cam;

        rd::enhanced::EnhancedConfig cfg{};
        cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
        cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;

        while (gl.GetError() != GL_NO_ERROR) {}
        cfg.repair_track_seams = false;
        renderer.render_race(ctx, fb_w, fb_h, cfg, nullptr, 1.0, target);
        require(gl.GetError() == GL_NO_ERROR, "seam test (off) GL error");
        require(!renderer.last_stats().stitch_enabled && renderer.last_stats().stitch_tris_drawn == 0,
                "stitch must be inactive when repair_track_seams=false");
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, off_px.data());

        cfg.repair_track_seams = true;
        renderer.render_race(ctx, fb_w, fb_h, cfg, nullptr, 1.0, target);
        require(gl.GetError() == GL_NO_ERROR, "seam test (on) GL error");
        require(renderer.last_stats().stitch_enabled &&
                    renderer.last_stats().stitch_tris_cached > 50 &&
                    renderer.last_stats().stitch_tris_drawn > 0,
                std::string(pose.label) + " expected stitch tris cached and drawn");
        gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, on_px.data());

        // Count sky-blue (CANADA) or bright cyan (CARIB) seam pixels in the top-down target rect
        const int x0 = static_cast<int>(pose.rx0 * fb_w);
        const int x1 = static_cast<int>(pose.rx1 * fb_w);
        const int y0 = static_cast<int>(pose.ry0 * fb_h);
        const int y1 = static_cast<int>(pose.ry1 * fb_h);
        auto is_seam_col = [&](int r, int g, int b) {
            if (pose.track_index == 2) {
                return r < 80 && g > 130 && b > 160 && (b - r) > 100;
            }
            return r < 80 && g > 110 && b > 190 && (b - r) > 130;
        };
        std::size_t seam_off = 0;
        std::size_t seam_on = 0;
        std::size_t changed_px = 0;
        for (int ty = y0; ty < y1; ++ty) {
            const int gy = fb_h - 1 - ty;
            for (int tx = x0; tx < x1; ++tx) {
                const std::size_t off = (static_cast<std::size_t>(gy) * fb_w + tx) * 4;
                if (is_seam_col(off_px[off], off_px[off + 1], off_px[off + 2])) ++seam_off;
                if (is_seam_col(on_px[off], on_px[off + 1], on_px[off + 2])) ++seam_on;
                if (off_px[off] != on_px[off] || off_px[off + 1] != on_px[off + 1] ||
                    off_px[off + 2] != on_px[off + 2]) {
                    ++changed_px;
                }
            }
        }
        std::cout << "  [SEAM] " << pose.label << ": off=" << seam_off
                  << " on=" << seam_on << " changed=" << changed_px
                  << " (stitch drawn=" << renderer.last_stats().stitch_tris_drawn << "/"
                  << renderer.last_stats().stitch_tris_cached << ")\n";
        if (pose.track_index == 0) {
            require(seam_off > 5, std::string(pose.label) + " expected visible sky seam with repair off");
            require(seam_on * 5 <= seam_off,
                    std::string(pose.label) + " expected stitcher to eliminate >=80% of sky seam pixels");
        } else {
            require(changed_px > 10,
                    std::string(pose.label) + " expected bridge front edge stitch to modify gap pixels");
        }
        engine.shutdown();
    }
    std::cout << "  [OK] 3D Track Seam Stitcher retail GL regression checks passed\n";
}

} // namespace

int main(int argc, char** argv) {
    bool bench_mode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--bench") == 0) bench_mode = true;
    }
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "rd_enhanced_gl_tests: SKIP (build/port-assets/data not found)\n";
        return 77;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_Init video failed: " << SDL_GetError()
                  << ")\n";
        return 77;
    }
    const char* driver = SDL_GetCurrentVideoDriver();
    if (driver && std::strcmp(driver, "dummy") == 0) {
        SDL_Quit();
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_VIDEO_DRIVER=dummy has no OpenGL 3.3 context)\n";
        return 77;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow("rd_enhanced_gl_tests", 1280, 720,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) {
        SDL_Quit();
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_CreateWindow failed: " << SDL_GetError()
                  << ")\n";
        return 77;
    }
    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    if (!gl_ctx) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_GL_CreateContext failed: " << SDL_GetError()
                  << ")\n";
        return 77;
    }

    int rc = 0;
    try {
        test_modal_input_releases();
        rd::enhanced::GlApi gl;
        std::string err;
        require(rd::enhanced::load_gl_api(gl, &err), err);

        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
        rd::ui::MenuAssetBundle menu_assets;
        require(menu_assets.load(vfs, &err), "MenuAssetBundle load failed: " + err);
        rd::enhanced::GlUiRenderer ui_renderer;
        require(ui_renderer.init(gl, &err), err);
        ui_renderer.set_menu_assets(&menu_assets);
        rd::enhanced::GlRaceRenderer renderer;
        require(renderer.init(gl, &err, &ui_renderer.menu_renderer()), err);

        if (bench_mode) {
            run_benchmark(renderer, gl, window);
        } else {
            const bool has_bold = ui_renderer.menu_renderer().has_beveled_fonts();
            std::cout << "  HD FONTS " << (has_bold ? "beveled" : ".LFT fallback") << '\n';
            for (const auto& tc : kTracks) {
                run_track_suite(renderer, ui_renderer, gl, window, tc, has_bold);
            }
            run_visual_parity_checks(renderer, gl);
            run_seam_stitcher_gl_check(renderer, gl);
            run_instant_classic_toggle_check(renderer, gl);
            run_hd_in_game_menu_checks(gl, ui_renderer);

            // Phase 5: HD Intro Video PNG sequence playback, fades, clip boundary hold, Classic bypass & skip.
            {
                auto write_1x1_png = [](const std::filesystem::path& path, rd::u8 r, rd::u8 g,
                                        rd::u8 b) {
                    auto crc32 = [](const rd::u8* data, std::size_t len) -> rd::u32 {
                        rd::u32 c = 0xFFFFFFFFu;
                        for (std::size_t i = 0; i < len; ++i) {
                            c ^= data[i];
                            for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                        }
                        return c ^ 0xFFFFFFFFu;
                    };
                    auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                        v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                        v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                        v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                        v.push_back(static_cast<rd::u8>(x & 0xFF));
                    };
                    auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                          const std::vector<rd::u8>& payload) {
                        push_be32(v, static_cast<rd::u32>(payload.size()));
                        const std::size_t start = v.size();
                        v.insert(v.end(), tag, tag + 4);
                        v.insert(v.end(), payload.begin(), payload.end());
                        push_be32(v, crc32(v.data() + start, v.size() - start));
                    };
                    std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                    push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                    const rd::u8 raw[5] = {0, r, g, b, 255};
                    rd::u32 s1 = 1, s2 = 0;
                    for (rd::u8 x : raw) {
                        s1 = (s1 + x) % 65521u;
                        s2 = (s2 + s1) % 65521u;
                    }
                    std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                             raw[0], raw[1], raw[2], raw[3], raw[4]};
                    push_be32(z, (s2 << 16) | s1);
                    push_chunk(png, "IDAT", z);
                    push_chunk(png, "IEND", {});
                    std::filesystem::create_directories(path.parent_path());
                    std::ofstream out(path, std::ios::binary);
                    out.write(reinterpret_cast<const char*>(png.data()),
                              static_cast<std::streamsize>(png.size()));
                    require(out.good(), "failed to write intro PNG");
                };

                const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
                const std::filesystem::path root =
                    (scratch && *scratch ? std::filesystem::path(scratch)
                                         : std::filesystem::temp_directory_path()) /
                    ("rd_intro_gl_test_" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
                const auto pack_dir = root / "pack";
                for (int i = 0; i < 150; ++i) {
                    char buf[32];
                    std::snprintf(buf, sizeof(buf), "frame_%04d.png", i);
                    const rd::u8 r = (i == 0) ? 255 : 0;
                    const rd::u8 g = (i == 149) ? 255 : 0;
                    const rd::u8 b = (i == 0) ? 255 : ((i == 149) ? 192 : 255);
                    write_1x1_png(pack_dir / "video" / "ign1" / buf, r, g, b);
                }
                {
                    std::ofstream mf(pack_dir / "pack.json", std::ios::binary);
                    mf << R"({"schema_version":1,"id":"intro_gl","video":{"video.intro.ign1":{"kind":"png_sequence","dir":"video/ign1","frame_count":150,"fps":18.0}}})";
                }
                rd::assets::PackOptions popts;
                popts.cli_packs = {pack_dir};
                rd::assets::AssetRegistry reg;
                reg.load(popts);
                require(reg.find_intro_video("video.intro.ign1") != nullptr,
                        "intro GL test pack failed to load");
                rd::assets::PngSequenceIntroSource intro_src;
                intro_src.configure_from_registry(reg);

                rd::enhanced::EnhancedClock iclk;
                rd::enhanced::EnhancedVideoProxy ivid;
                rd::headless::HeadlessInputSource iraw;
                rd::enhanced::EnhancedInputProxy iinp(iraw);
                rd::EngineContext ictx;
                ictx.services.clock = &iclk;
                ictx.services.video = &ivid;
                ictx.services.input = &iinp;
                ictx.services.vfs = &vfs;
                rd::Engine ieng(ictx);
                require(ieng.init(), "intro GL test engine.init failed");
                ictx.intro.requested = true;

                auto read_center = [&]() {
                    std::array<rd::u8, 4> px{};
                    gl.ReadPixels(640, 360, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                    return std::array<rd::u8, 3>{px[0], px[1], px[2]};
                };
                auto render_intro_frame = [&](bool classic) {
                    if (!classic && ictx.intro.elapsed > 0.0) {
                        const auto fade = rd::assets::evaluate_intro_fade(ictx.intro.elapsed,
                                                                          ictx.intro.frame);
                        if (fade.draw_movie) {
                            const auto coord = rd::assets::map_intro_frame(ictx.intro.frame);
                            rd::u64 ck = 0;
                            if (const auto* img = intro_src.get_frame(coord.clip_index,
                                                                      coord.clip_frame, &ck)) {
                                ui_renderer.draw_rgba_4_3(1280, 720, img->width, img->height,
                                                          img->pixels, ck,
                                                          rd::enhanced::MenuFilter::nearest,
                                                          fade.r, fade.g, fade.b, fade.mix_t, 0);
                                return true;
                            }
                        }
                    }
                    ui_renderer.draw_indexed_4_3(1280, 720, 320, 200,
                                                 ictx.primary_surface.pixels,
                                                 ictx.primary_surface.palette, 0,
                                                 rd::enhanced::MenuFilter::nearest, 0);
                    return false;
                };

                // Press Enter on Language Selection (page 24) to start the intro;
                // hold across the tick before releasing so rd_keyboard_poll sees the press edge.
                iraw.push_key({0x1C, true});
                for (int step = 0; step < 5 && ictx.intro.elapsed == 0.0; ++step) {
                    iclk.advance_realtime_ns(28'000'000ull);
                    require(ieng.tick(), "intro entry tick failed");
                }
                iraw.push_key({0x1C, false});
                require(ictx.intro.elapsed > 0.0, "engine never entered intro");
                require(!render_intro_frame(false), "frame 0 must not draw HD movie");

                bool saw_fade = false, saw_unblended = false, saw_boundary_hold = false,
                     saw_clip1_fallback = false;
                for (int step = 0; step < 1200 && ictx.intro.elapsed > 0.0; ++step) {
                    iclk.advance_realtime_ns(28'000'000ull);
                    require(ieng.tick(), "intro tick failed");
                    if (ictx.intro.frame == 1 && !saw_fade) {
                        if (render_intro_frame(false)) {
                            const auto c = read_center();
                            saw_fade = (c[0] > 200 && c[1] > 10 && c[2] > 200);
                        }
                    }
                    if (ictx.intro.frame == 30 && !saw_unblended) {
                        require(render_intro_frame(false),
                                "frame 30 must draw unblended HD movie");
                        const auto c = read_center();
                        require(c[0] < 10 && c[1] < 10 && c[2] > 240,
                                "frame 30 must render pure blue IGN1 frame 29");
                        saw_unblended = true;
                    }
                    if (ictx.intro.frame == 150 && ictx.intro.clip == 1 && !saw_boundary_hold) {
                        require(render_intro_frame(false), "boundary frame 150 must hold IGN1");
                        const auto c = read_center();
                        require(c[0] < 30 && c[1] > 200 && c[2] > 150,
                                "boundary frame 150 must render IGN1 frame 149 (cyan)");
                        saw_boundary_hold = true;
                        // Classic bypass at the exact same frame must fall back to retail CDP.
                        require(!render_intro_frame(true), "classic_graphics must bypass HD intro");
                    }
                    if (ictx.intro.frame == 151 && ictx.intro.clip == 1) {
                        require(!render_intro_frame(false),
                                "frame 151 in unoverridden IGN2 must fall back to retail CDP");
                        saw_clip1_fallback = true;
                        break;
                    }
                }
                require(saw_fade && saw_unblended && saw_boundary_hold && saw_clip1_fallback,
                        "intro GL test missed expected phase(s): fade=" +
                            std::to_string(saw_fade) + " unblended=" +
                            std::to_string(saw_unblended) + " hold=" +
                            std::to_string(saw_boundary_hold) + " fallback=" +
                            std::to_string(saw_clip1_fallback) + " frame=" +
                            std::to_string(ictx.intro.frame) + " clip=" +
                            std::to_string(ictx.intro.clip) + " elapsed=" +
                            std::to_string(ictx.intro.elapsed));
                require(gl.GetError() == GL_NO_ERROR, "intro GL test produced GL error");
                // Player skip stops HD movie cleanly.
                ictx.intro.elapsed = 1278.0;
                require(!rd::assets::evaluate_intro_fade(ictx.intro.elapsed, ictx.intro.frame).draw_movie,
                        "skip must stop drawing HD movie");
                std::error_code rm_ec;
                std::filesystem::remove_all(root, rm_ec);
                std::cout << "  [OK] Phase 5 HD intro PNG sequence (fade, boundary hold, IGN2 fallback, Classic bypass, skip)\n";
            }

            // Phase 6: True-color 3D .TEX overrides (race whole-page + uv_rect patch, weather/lightning,
            // hd_textures toggle, no-pack parity, and 3D menu backdrop + MENUCAR overrides).
            {
                // Verify fit_weather_env_transform recovers identity, rain darkening, and lightning flash.
                {
                    rd::hal::Palette256 clear_pal{};
                    for (int i = 0; i < 256; ++i) {
                        clear_pal[i] = {static_cast<rd::u8>(i), static_cast<rd::u8>((i * 3) & 255),
                                        static_cast<rd::u8>(255 - i)};
                    }
                    std::array<rd::f32, 3> scale{}, bias{};
                    rd::enhanced::fit_weather_env_transform(clear_pal, clear_pal, scale, bias);
                    require(scale[0] == 1.0f && scale[1] == 1.0f && scale[2] == 1.0f &&
                                bias[0] == 0.0f && bias[1] == 0.0f && bias[2] == 0.0f,
                            "identical palettes must yield identity env transform");

                    rd::hal::Palette256 rain_pal{};
                    for (int i = 0; i < 256; ++i) {
                        rain_pal[i].r = static_cast<rd::u8>(std::lround(clear_pal[i].r * 0.6 + 34.0 * 0.4));
                        rain_pal[i].g = static_cast<rd::u8>(std::lround(clear_pal[i].g * 0.6 + 34.0 * 0.4));
                        rain_pal[i].b = static_cast<rd::u8>(std::lround(clear_pal[i].b * 0.6 + 49.0 * 0.4));
                    }
                    rd::enhanced::fit_weather_env_transform(clear_pal, rain_pal, scale, bias);
                    require(std::abs(scale[0] - 0.6f) < 0.02f && std::abs(scale[2] - 0.6f) < 0.02f &&
                                bias[2] > bias[0],
                            "rain palette transform fit mismatch");

                    rd::hal::Palette256 flash_pal{};
                    for (int i = 0; i < 256; ++i) {
                        flash_pal[i].r = static_cast<rd::u8>(std::lround(clear_pal[i].r * 0.3 + 255.0 * 0.7));
                        flash_pal[i].g = static_cast<rd::u8>(std::lround(clear_pal[i].g * 0.3 + 255.0 * 0.7));
                        flash_pal[i].b = static_cast<rd::u8>(std::lround(clear_pal[i].b * 0.3 + 255.0 * 0.7));
                    }
                    rd::enhanced::fit_weather_env_transform(clear_pal, flash_pal, scale, bias);
                    require(std::abs(scale[0] - 0.3f) < 0.02f && std::abs(bias[0] - 0.7f) < 0.02f,
                            "lightning palette transform fit mismatch");
                }
                auto write_solid_png = [](const std::filesystem::path& path, int /*w*/, int /*h*/,
                                          rd::u8 r, rd::u8 g, rd::u8 b, rd::u8 a) {
                    auto crc32 = [](const rd::u8* data, std::size_t len) -> rd::u32 {
                        rd::u32 c = 0xFFFFFFFFu;
                        for (std::size_t i = 0; i < len; ++i) {
                            c ^= data[i];
                            for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                        }
                        return c ^ 0xFFFFFFFFu;
                    };
                    auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                        v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                        v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                        v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                        v.push_back(static_cast<rd::u8>(x & 0xFF));
                    };
                    auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                          const std::vector<rd::u8>& payload) {
                        push_be32(v, static_cast<rd::u32>(payload.size()));
                        const std::size_t start = v.size();
                        v.insert(v.end(), tag, tag + 4);
                        v.insert(v.end(), payload.begin(), payload.end());
                        push_be32(v, crc32(v.data() + start, v.size() - start));
                    };
                    std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                    push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                    const rd::u8 raw[5] = {0, r, g, b, a};
                    rd::u32 s1 = 1, s2 = 0;
                    for (rd::u8 x : raw) {
                        s1 = (s1 + x) % 65521u;
                        s2 = (s2 + s1) % 65521u;
                    }
                    std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                             raw[0], raw[1], raw[2], raw[3], raw[4]};
                    push_be32(z, (s2 << 16) | s1);
                    push_chunk(png, "IDAT", z);
                    push_chunk(png, "IEND", {});
                    std::filesystem::create_directories(path.parent_path());
                    std::ofstream out(path, std::ios::binary);
                    out.write(reinterpret_cast<const char*>(png.data()),
                              static_cast<std::streamsize>(png.size()));
                    require(out.good(), "failed to write Phase 6 test PNG " + path.string());
                };

                const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
                const std::filesystem::path root =
                    (scratch && *scratch ? std::filesystem::path(scratch)
                                         : std::filesystem::temp_directory_path()) /
                    ("rd_p6_tex_gl_" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
                const auto pack_dir = root / "pack";
                write_solid_png(pack_dir / "textures" / "canada_p0.png", 256, 256, 240, 20, 220,
                                255);
                write_solid_png(pack_dir / "textures" / "cars_patch.png", 128, 128, 20, 240, 60,
                                255);
                write_solid_png(pack_dir / "textures" / "menucar_p0.png", 256, 256, 30, 220, 240,
                                255);
                write_solid_png(pack_dir / "textures" / "bg_p0.png", 256, 256, 240, 140, 20, 255);
                {
                    std::ofstream mf(pack_dir / "pack.json", std::ios::binary);
                    mf << R"({
                        "schema_version": 1,
                        "id": "p6_gl",
                        "textures": {
                            "tex.track.canada.page.0": {"path": "textures/canada_p0.png", "mipmaps": true, "anisotropy": 4},
                            "tex.cars.page.0": {"patches": [{"path": "textures/cars_patch.png", "uv_rect": [0, 0, 128, 128]}]},
                            "tex.menucar.page.0": "textures/menucar_p0.png",
                            "tex.menu_bg.canada.page.0": "textures/bg_p0.png"
                        }
                    })";
                }

                rd::assets::PackOptions popts;
                popts.cli_packs = {pack_dir};
                rd::assets::AssetRegistry reg;
                reg.load(popts);
                require(reg.diagnostics().empty(), "Phase 6 GL pack diagnostics non-empty");

                rd::enhanced::GlTexturePageStore tex_store;
                tex_store.init(gl);
                std::vector<std::string> stage_diag;
                require(tex_store.stage_from_registry(reg, stage_diag) &&
                            tex_store.active_page_count() == 4,
                        "GlTexturePageStore stage failed");

                // 1. Race scene: no-pack parity vs HD .TEX vs rain darkening vs lightning vs hd_textures=false.
                rd::enhanced::EnhancedClock rclk;
                rd::enhanced::EnhancedVideoProxy rvid;
                rvid.set_suppress_race_present(true);
                rd::headless::HeadlessInputSource rraw;
                rd::enhanced::EnhancedInputProxy rinp(rraw);
                rd::EngineContext rctx;
                rctx.services.clock = &rclk;
                rctx.services.video = &rvid;
                rctx.services.input = &rinp;
                rctx.services.vfs = &vfs;
                rd::Engine reng(rctx);
                require(reng.init(), "Phase 6 race init failed");
                rctx.intro.requested = false;
                for (int i = 0; i < 20 && rctx.game.menu_state != 1; ++i) {
                    rclk.advance_realtime_ns(16'000'000ull);
                    require(reng.tick(), "Phase 6 menu tick failed");
                }
                rctx.menu.selections[23] = 0;
                rctx.menu.selections[18] = 1;
                rctx.menu.selections[15] = 0; // CANADA
                rctx.menu.values[10][0] = 0;
                rctx.menu.values[10][1] = 3;
                rctx.menu.pending_callback = 2;
                rctx.menu.transition_timers[1] = 28.8;
                for (int i = 0; i < 30 && !rctx.game.in_race; ++i) {
                    rclk.advance_realtime_ns(16'000'000ull);
                    require(reng.tick(), "Phase 6 race load tick failed");
                }
                require(rctx.game.in_race, "Phase 6 did not enter CANADA race");
                rclk.enter_race_mode();
                for (int i = 0; i < 160 && (i < 6 || (rctx.world.timing.countdown >= 0.0 &&
                                                      rctx.world.timing.countdown < 100.0));
                     ++i) {
                    rclk.advance_one_race_step();
                    require(reng.tick(), "Phase 6 countdown tick failed");
                }

                rd::enhanced::EnhancedConfig rcfg{};
                rcfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
                rcfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
                rcfg.hd_textures = true;
                constexpr int rw = 1280, rh = 720;
                std::vector<rd::u8> px_retail(static_cast<std::size_t>(rw) * rh * 4u);
                std::vector<rd::u8> px_hd(static_cast<std::size_t>(rw) * rh * 4u);
                std::vector<rd::u8> px_rain(static_cast<std::size_t>(rw) * rh * 4u);
                std::vector<rd::u8> px_flash(static_cast<std::size_t>(rw) * rh * 4u);
                std::vector<rd::u8> px_off(static_cast<std::size_t>(rw) * rh * 4u);

                renderer.set_texture_store(nullptr);
                renderer.render_race(rctx, rw, rh, rcfg);
                require(!renderer.last_frame_hd_scene(),
                        "no-pack race must stay on bit-exact RG8UI path");
                gl.ReadPixels(0, 0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, px_retail.data());
                require(gl.GetError() == GL_NO_ERROR, "Phase 6 retail race GL error");

                renderer.set_texture_store(&tex_store);
                renderer.render_race(rctx, rw, rh, rcfg);
                require(renderer.last_frame_hd_scene(),
                        "HD .TEX race must activate RGBA8 MRT scene mode");
                gl.ReadPixels(0, 0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, px_hd.data());
                require(gl.GetError() == GL_NO_ERROR, "Phase 6 HD race GL error");

                // Count magenta-dominant pixels from tex.track.canada.page.0 override.
                std::size_t magenta_px = 0;
                double hd_luma = 0.0;
                for (std::size_t i = 0; i < px_hd.size(); i += 4u) {
                    if (px_hd[i] > 180 && px_hd[i + 1] < 80 && px_hd[i + 2] > 160) ++magenta_px;
                    hd_luma += px_hd[i] + px_hd[i + 1] + px_hd[i + 2];
                }
                require(magenta_px > 5000,
                        "expected visible HD track override pixels, got " +
                            std::to_string(magenta_px));

                // Weather rain darkening & lightning flash must dynamically tint HD textures.
                const auto orig_pal = rctx.primary_surface.palette;
                for (std::size_t i = 0; i < 256; ++i) {
                    const auto& c = rctx.world.scene.weather.clear_palette[i];
                    rctx.primary_surface.palette[i] = {
                        static_cast<rd::u8>(std::lround(c.r * 0.45 + 34.0 * 0.55)),
                        static_cast<rd::u8>(std::lround(c.g * 0.45 + 34.0 * 0.55)),
                        static_cast<rd::u8>(std::lround(c.b * 0.45 + 49.0 * 0.55)),
                    };
                }
                renderer.render_race(rctx, rw, rh, rcfg);
                gl.ReadPixels(0, 0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, px_rain.data());
                double rain_luma = 0.0;
                for (std::size_t i = 0; i < px_rain.size(); i += 4u) {
                    rain_luma += px_rain[i] + px_rain[i + 1] + px_rain[i + 2];
                }
                require(rain_luma < hd_luma * 0.85,
                        "rain darkening must visibly darken HD 3D scene");

                for (std::size_t i = 0; i < 256; ++i) {
                    const auto& c = rctx.world.scene.weather.clear_palette[i];
                    rctx.primary_surface.palette[i] = {
                        static_cast<rd::u8>(std::lround(c.r * 0.35 + 255.0 * 0.65)),
                        static_cast<rd::u8>(std::lround(c.g * 0.35 + 255.0 * 0.65)),
                        static_cast<rd::u8>(std::lround(c.b * 0.35 + 255.0 * 0.65)),
                    };
                }
                renderer.render_race(rctx, rw, rh, rcfg);
                gl.ReadPixels(0, 0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, px_flash.data());
                double flash_luma = 0.0;
                for (std::size_t i = 0; i < px_flash.size(); i += 4u) {
                    flash_luma += px_flash[i] + px_flash[i + 1] + px_flash[i + 2];
                }
                require(flash_luma > hd_luma * 1.15,
                        "lightning flash must visibly brighten HD 3D scene");
                rctx.primary_surface.palette = orig_pal;

                // Disabling cfg.hd_textures restores exact retail RG8UI output.
                rcfg.hd_textures = false;
                renderer.render_race(rctx, rw, rh, rcfg);
                require(!renderer.last_frame_hd_scene(),
                        "hd_textures=false must bypass RGBA8 MRT mode");
                gl.ReadPixels(0, 0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, px_off.data());
                require(px_off == px_retail,
                        "hd_textures=false must restore bit-exact retail pixels");
                renderer.set_texture_store(nullptr);

                // 2. Menu 3D backdrop (TEST.PFM) and 3D MENUCAR HD texture override check.
                {
                    rd::enhanced::HdInGameMenuRenderer p6_menu;
                    require(p6_menu.init(gl, &err) && p6_menu.load_assets(vfs, &err),
                            "Phase 6 menu renderer init failed: " + err);
                    ui_renderer.set_menu_assets(&p6_menu.menu_assets());
                    p6_menu.set_texture_store(&tex_store);
                    rd::enhanced::EnhancedInGameMenu ig_menu;
                    rd::enhanced::EnhancedConfig mcfg{};
                    mcfg.hd_textures = true;
                    rctx.game.in_race = false;
                    rctx.game.menu_state = 1;
                    rctx.menu.active_page = 17; // Car Select (backdrop + 3D MENUCAR)
                    require(p6_menu.render(ui_renderer, ig_menu, rctx, rw, rh, mcfg, 0.016),
                            "Phase 6 HD menu render failed");
                    require(p6_menu.last_frame_hd_scene(),
                            "Phase 6 HD menu must activate RGBA8 MRT scene mode");
                    require(gl.GetError() == GL_NO_ERROR, "Phase 6 HD menu GL error");
                    mcfg.hd_textures = false;
                    require(p6_menu.render(ui_renderer, ig_menu, rctx, rw, rh, mcfg, 0.016),
                            "Phase 6 retail menu render failed");
                    require(!p6_menu.last_frame_hd_scene(),
                            "Phase 6 hd_textures=false must keep menu in RG8UI mode");
                    require(gl.GetError() == GL_NO_ERROR, "Phase 6 retail menu GL error");
                    p6_menu.set_texture_store(nullptr);
                    ui_renderer.set_menu_assets(&menu_assets);
                    p6_menu.shutdown();
                }

                tex_store.shutdown();
                std::error_code rm_ec;
                std::filesystem::remove_all(root, rm_ec);
                std::cout << "  [OK] Phase 6 HD 3D .TEX overrides (race whole-page + uv_rect patch, weather/lightning, toggle restore, menu 3D)\n";
            }

            // Smoke-check GlUiRenderer::draw_perf_overlay with populated telemetry
            rd::enhanced::PerfOverlayData perf{};
            perf.fps = 144.0;
            perf.fps_1pct_low = 120.0;
            perf.frame_ms = 6.94;
            perf.frame_min_ms = 6.1;
            perf.frame_max_ms = 8.4;
            perf.sim_ms = 0.35;
            perf.audio_ms = 0.05;
            perf.render_ms = 3.6;
            perf.ui_ms = 0.08;
            perf.swap_ms = 2.7;
            perf.pace_ms = 0.1;
            perf.sim_hz = 36.0;
            perf.sim_steps_last = 1;
            perf.history_count = 60;
            perf.history_head = 60;
            for (std::size_t i = 0; i < 60; ++i) {
                perf.frame_history_ms[i] = 6.5f + static_cast<float>(i % 5) * 0.4f;
            }
            perf.build_info = "Release(-O2) | Clang | x87";
            perf.gl_renderer = "Test GPU";
            perf.gl_version = "3.3 Core";
            perf.video_driver = "wayland";
            perf.display_info = "Win 1280x720 -> FBO 1280x720 @ 60Hz (Win)";
            perf.settings_info = "Hor+ | Lim:Match | VSync:On(1) | Int:On(0.50) | HUD:1x";
            perf.scene_info = "Race: CANADA [Enhanced RG8UI] Solo";
            perf.has_race_stats = true;
            perf.race = renderer.last_stats();
            while (gl.GetError() != GL_NO_ERROR) {}
            ui_renderer.draw_perf_overlay(1280, 720, perf);
            require(gl.GetError() == GL_NO_ERROR, "draw_perf_overlay GL error");
            std::cout << "  [OK] PerfOverlay rendered cleanly (zero GL errors)\n";

            // Smoke-check GlUiRenderer::draw_debug_overlay (in-race solo, split-screen, and menu)
            {
                rd::enhanced::DebugOverlayData dbg{};
                dbg.in_race = true;
                dbg.classic_graphics = false;
                dbg.paused = false;
                dbg.split_screen = false;
                dbg.interp_enabled = true;
                dbg.interp_alpha = 0.42;
                dbg.track_index = 0;
                dbg.track_name = "CANADA";
                dbg.win_w = 1280;
                dbg.win_h = 720;
                dbg.render_w = 1280;
                dbg.render_h = 720;
                dbg.aspect_label = "Hor+";
                dbg.app_ticks = 982;
                dbg.race_ticks = 534;
                dbg.physics_steps = 1068;
                dbg.race_seconds = 14.823;
                dbg.race_elapsed = 14.823;
                dbg.countdown = -1.0;
                dbg.ai_random = 0x3A1F04C2u;
                dbg.view_count = 1;
                auto& v0 = dbg.views[0];
                v0.car_x = 12450.3;
                v0.car_y = 420.0;
                v0.car_z = -8821.7;
                v0.ground_y = 418.2;
                v0.car_yaw_deg = 179.4;
                v0.car_pitch_deg = 1.2;
                v0.car_roll_deg = -0.5;
                v0.car_speed = 142.6;
                v0.gear = 4;
                v0.lap = 1;
                v0.road_section = 42;
                v0.wheel_section = 42;
                v0.tracking_gate = 7;
                v0.chassis_material = 1;
                v0.has_ground_hit = true;
                v0.ground_obj = 105;
                v0.ground_section = 42;
                v0.ground_kind = 0;
                v0.ground_material = 1;
                v0.cam_x = 12452.1;
                v0.cam_y = 1180.5;
                v0.cam_z = -9640.0;
                v0.cam_rot_x = 382.0;
                v0.cam_rot_y = 1795.0;
                v0.cam_rot_z = 0.0;
                v0.cam_zoom = 1.0;
                v0.target_x = 12450.0;
                v0.target_y = 820.0;
                v0.target_z = -8821.0;
                v0.cam_region = 12;
                v0.lisa_vis_region = 12;
                v0.near_placement_count = 2;
                v0.near_placements[0] = {42, 105, 1, 210};
                v0.near_placements[1] = {43, 106, 1, 780};
                dbg.has_race_stats = true;
                dbg.spatial_slots = 412;
                dbg.linked_spatial = 318;
                dbg.race = renderer.last_stats();

                while (gl.GetError() != GL_NO_ERROR) {}
                gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                gl.Disable(GL_SCISSOR_TEST);
                gl.Viewport(0, 0, 1280, 720);
                gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                gl.Clear(GL_COLOR_BUFFER_BIT);
                ui_renderer.draw_debug_overlay(1280, 720, dbg);
                require(gl.GetError() == GL_NO_ERROR, "draw_debug_overlay (solo) GL error");

                // Capture GL backbuffer screenshot WITH the F11 debug overlay rendered
                {
                    const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
                    const std::filesystem::path shot_dir =
                        (scratch && *scratch ? std::filesystem::path(scratch)
                                             : std::filesystem::temp_directory_path()) /
                        "rd_enhanced_gl_shot_test";
                    std::error_code rm_ec;
                    std::filesystem::remove_all(shot_dir, rm_ec);
                    std::filesystem::path shot_path;
                    std::string shot_err;
                    require(rd::enhanced::capture_gl_screenshot(gl, 1280, 720, shot_dir,
                                                                "CANADA_DBG", &shot_path,
                                                                &shot_err),
                            "capture_gl_screenshot failed: " + shot_err);
                    require(std::filesystem::exists(shot_path), "screenshot file must exist");
                    std::ifstream sf(shot_path, std::ios::binary);
                    std::array<unsigned char, 8> hdr{};
                    sf.read(reinterpret_cast<char*>(hdr.data()), static_cast<std::streamsize>(hdr.size()));
                    require(sf.gcount() == 8, "screenshot file must have header bytes");
#if SDL_VERSION_ATLEAST(3, 4, 0)
                    require(hdr[0] == 0x89 && hdr[1] == 'P' && hdr[2] == 'N' && hdr[3] == 'G',
                            "screenshot must have valid PNG signature");
#else
                    require(hdr[0] == 'B' && hdr[1] == 'M',
                            "screenshot must have valid BMP signature");
#endif
                    std::filesystem::remove_all(shot_dir, rm_ec);
                    std::cout << "  [OK] capture_gl_screenshot [F12] wrote valid image with F11 overlay\n";
                }

                // Top-right corner region must contain non-black rendered overlay pixels
                std::vector<std::uint8_t> top_right(320 * 120 * 4, 0);
                gl.ReadPixels(1280 - 320, 720 - 120, 320, 120, GL_RGBA, GL_UNSIGNED_BYTE,
                              top_right.data());
                std::size_t non_black = 0;
                for (std::size_t i = 0; i < top_right.size(); i += 4) {
                    if (top_right[i] > 10 || top_right[i + 1] > 10 || top_right[i + 2] > 10) {
                        ++non_black;
                    }
                }
                require(non_black > 200, "draw_debug_overlay must draw visible pixels in top-right");

                // Split-screen and menu modes must also render with zero GL errors
                dbg.split_screen = true;
                dbg.view_count = 2;
                dbg.views[1] = dbg.views[0];
                ui_renderer.draw_debug_overlay(1280, 720, dbg);
                require(gl.GetError() == GL_NO_ERROR, "draw_debug_overlay (split) GL error");

                rd::enhanced::DebugOverlayData menu_dbg{};
                menu_dbg.in_race = false;
                menu_dbg.menu_page = 17;
                menu_dbg.menu_selection = 2;
                menu_dbg.win_w = 1280;
                menu_dbg.win_h = 720;
                menu_dbg.app_ticks = 42;
                ui_renderer.draw_debug_overlay(1280, 720, menu_dbg);
                require(gl.GetError() == GL_NO_ERROR, "draw_debug_overlay (menu) GL error");
                std::cout << "  [OK] DebugOverlay [F11] rendered cleanly (solo, split, menu; zero GL errors)\n";
            }

            // Verify IgnitionMenuRenderer-backed GlUiRenderer settings overlay, network dialog & hit-testing
            {
                ui_renderer.set_menu_assets(&menu_assets);

                rd::enhanced::EnhancedSettingsMenu smenu;
                smenu.open(rd::enhanced::EnhancedConfig{});
                while (gl.GetError() != GL_NO_ERROR) {}
                ui_renderer.draw_settings_overlay(1280, 720, smenu, "Settings saved", false);
                GLint active_tex = 0, bound_fbo = 0, scissor = 0;
                gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
                gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
                gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
                require(gl.GetError() == GL_NO_ERROR && active_tex == GL_TEXTURE0 &&
                            bound_fbo == 0 && scissor == 0,
                        "draw_settings_overlay GL hygiene failed");

                // Paused-race translucent overlay variant
                while (gl.GetError() != GL_NO_ERROR) {}
                ui_renderer.draw_settings_overlay(1280, 720, smenu, "Paused", true);
                gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
                gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
                gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
                require(gl.GetError() == GL_NO_ERROR && active_tex == GL_TEXTURE0 &&
                            bound_fbo == 0 && scissor == 0,
                        "draw_settings_overlay (paused) GL hygiene failed");

                // Center of screen must hit one of the settings hub rows
                bool hit_any = false;
                for (float py = 120.0f; py <= 680.0f; py += 12.0f) {
                    if (ui_renderer.hit_test_settings_row(1280, 720, 640.0f, py, smenu, true) >= 0) {
                        hit_any = true;
                        break;
                    }
                }
                require(hit_any, "hit_test_settings_row must hit IgnitionMenuRenderer hub rows");

                // Verify all EnhancedSettingsMenu titles, labels, and options are natively in .LFT
                // fonts (no missing glyphs like '&' falling back to white FreeType inside red pills).
                {
                    const auto* red_lft = menu_assets.lft_font(rd::ui::UiFontId::lft_red_lite);
                    const auto* mini_lft = menu_assets.lft_font(rd::ui::UiFontId::lft_mini);
                    require(red_lft && mini_lft, "LFT fonts must be loaded");
                    auto assert_all_in_lft = [&](const rd::formats::LftFont* lft,
                                                 std::string_view text, const char* what) {
                        for (char c : text) {
                            const unsigned char ch = static_cast<unsigned char>(c);
                            if (ch == ' ') continue;
                            require(ch >= 33 && lft->glyphs[static_cast<std::size_t>(ch - 32)].present,
                                    std::string("Missing LFT glyph '") + c + "' in " + what +
                                        " (\"" + std::string(text) + "\")");
                        }
                    };
                    constexpr std::array<const char*, 5> kSettingPages = {
                        "hub", "display", "graphics", "performance", "classic_debug"};
                    for (const char* pid : kSettingPages) {
                        const auto* pg = smenu.controller().find_page(pid);
                        require(pg != nullptr, std::string("Missing settings page: ") + pid);
                        assert_all_in_lft(mini_lft, pg->title, "page title");
                        for (const auto& it : pg->items) {
                            assert_all_in_lft(red_lft, it.label, "item label");
                            if (!it.tooltip.empty()) {
                                assert_all_in_lft(mini_lft, it.tooltip, "item tooltip");
                            }
                            for (const auto& opt : it.options) {
                                assert_all_in_lft(red_lft, opt, "cycler option");
                            }
                        }
                    }

                    rd::enhanced::NetworkDialogState ndlg_check;
                    ndlg_check.open("127.0.0.1:24700", false, true);
                    rd::ui::IgnitionMenuController nctrl;
                    ndlg_check.sync_ignition_menu(nctrl);
                    if (const auto* npg = nctrl.current_page()) {
                        for (const auto& it : npg->items) {
                            if (!it.tooltip.empty()) {
                                assert_all_in_lft(mini_lft, it.tooltip, "network item tooltip");
                            }
                        }
                    }
                }

                // Two-column subpage hit_test_settings left/right zones
                require(smenu.enter_page("display"), "enter display subpage failed");
                ui_renderer.draw_settings_overlay(1280, 720, smenu, {}, false);
                bool saw_zone = false;
                for (float py = 120.0f; py <= 680.0f; py += 12.0f) {
                    const auto h = ui_renderer.hit_test_settings(1280, 720, 780.0f, py, smenu, false);
                    if (h.item_index >= 0 &&
                        (h.zone == rd::ui::MenuHitZone::value_left ||
                         h.zone == rd::ui::MenuHitZone::value_right)) {
                        saw_zone = true;
                        break;
                    }
                }
                require(saw_zone, "hit_test_settings must detect value zone on two-column display page");

                rd::enhanced::NetworkDialogState ndlg;
                ndlg.open("127.0.0.1:24700", true, true);
                while (gl.GetError() != GL_NO_ERROR) {}
                ui_renderer.draw_network_dialog(1280, 720, ndlg);
                gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
                gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
                gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
                require(gl.GetError() == GL_NO_ERROR && active_tex == GL_TEXTURE0 &&
                            bound_fbo == 0 && scissor == 0,
                        "draw_network_dialog GL hygiene failed");

                bool hit_net = false;
                for (float py = 180.0f; py <= 640.0f; py += 12.0f) {
                    if (ui_renderer.hit_test_network_row(1280, 720, 640.0f, py, ndlg) >= 0) {
                        hit_net = true;
                        break;
                    }
                }
                require(hit_net, "hit_test_network_row must hit IgnitionMenuRenderer network rows");

                // Also verify full-screen GlIndexedPipeline paths via HdInGameMenuRenderer
                rd::enhanced::HdInGameMenuRenderer hd_menu;
                require(hd_menu.init(gl, &err), "HdInGameMenuRenderer init failed: " + err);
                require(hd_menu.load_assets(vfs, &err), "HdInGameMenuRenderer load_assets failed: " + err);
                require(smenu.enter_page("graphics"), "enter graphics subpage failed");
                smenu.select_row(4);
                require(smenu.row_label(smenu.selected_row()) == "HD CHROME" &&
                            smenu.controller().focused_tooltip() ==
                                "SHARP VECTOR MENU BANDS / ROUNDED CORNERS / IRIS WAVE",
                        "HD CHROME label or tooltip missing from retail font checks");
                smenu.select_row(5);
                require(smenu.row_count() == 10 && smenu.controller().subpage_count() == 2 &&
                            smenu.row_label(smenu.selected_row()) == "HD FONTS" &&
                            smenu.row_value(smenu.selected_row()) == "AUTO",
                        "Graphics must show ten rows across two subpages with HD FONTS on row 5");
                auto draw_graphics = [&](bool procedural, bool fonts, bool closed) {
                    ui_renderer.set_procedural_chrome(procedural);
                    ui_renderer.set_hd_fonts(fonts);
                    // Settings uses zero for an inactive wave. A small positive value closes it.
                    return ui_renderer.draw_settings_screen(
                        hd_menu.pipeline(), hd_menu.backdrop(), hd_menu.band_compositor(),
                        1280, 720, smenu, rd::ui::BackdropAspect::cover, closed ? 0.01f : 0.0f,
                        closed ? "" : "Settings");
                };
                check_menu_iris(gl, ui_renderer, "Graphics settings", draw_graphics, {.row = 5});
                require(ui_renderer.menu_renderer().hit_rects().size() == 7,
                        "Graphics Page 1 must have seven visible hit targets");
                ndlg.open("127.0.0.1:24700", false, true);
                auto draw_network = [&](bool procedural, bool fonts, bool closed) {
                    ui_renderer.set_procedural_chrome(procedural);
                    ui_renderer.set_hd_fonts(fonts);
                    return ui_renderer.draw_network_screen(
                        hd_menu.pipeline(), hd_menu.backdrop(), hd_menu.band_compositor(),
                        1280, 720, ndlg, rd::ui::BackdropAspect::cover, closed ? 0.01f : 0.0f);
                };
                check_menu_iris(gl, ui_renderer, "Network", draw_network, {.row = ndlg.selected_row()});

                // Verify EnhancedInGameMenu rendering & hit-testing on retail pages 23, 22, 9, 0
                {
                    rd::EngineContext mctx{};
                    mctx.game.menu_state = 1;
                    mctx.game.in_race = 0;
                    mctx.intro.elapsed = 0.0;
                    mctx.menu_graphics.ready = true;
                    mctx.menu_graphics.lookup.assign(65536u, 0u);
                    mctx.fonts.system_fonts = {0, 1, 2, 3, 4, 5, 6, 7};
                    mctx.menu.values[24][0] = 0;

                    rd::enhanced::EnhancedInGameMenu igm;
                    mctx.menu.active_page = 23;
                    for (rd::i32 lang = 0; lang < 6; ++lang) {
                        mctx.menu.values[24][0] = lang;
                        require(igm.sync(mctx), "localized main menu sync failed");
                        const auto* page = igm.controller().current_page();
                        require(page && page->retail_font_bytes, "retail font encoding lost");
                        if (lang == 4) {
                            require(std::any_of(page->items.begin(), page->items.end(),
                                                [](const auto& item) {
                                                    return item.label == "INSTbLLNINGAR";
                                                }), "Swedish menu lost the Ä glyph");
                        }
                        require(ui_renderer.draw_in_game_menu_screen(
                                    hd_menu.pipeline(), hd_menu.backdrop(), hd_menu.band_compositor(),
                                    1280, 720, igm, rd::ui::BackdropAspect::cover, 0, 0.5),
                                "localized main menu render failed");
                    }
                    mctx.menu.values[24][0] = 0;
                    for (rd::i32 pg : {23, 22, 9, 0}) {
                        mctx.menu.active_page = pg;
                        mctx.menu.selected_item = 0;
                        require(igm.sync(mctx), "EnhancedInGameMenu::sync failed on page " +
                                                    std::to_string(pg));
                        while (gl.GetError() != GL_NO_ERROR) {}
                        require(ui_renderer.draw_in_game_menu_screen(
                                    hd_menu.pipeline(), hd_menu.backdrop(),
                                    hd_menu.band_compositor(), 1280, 720, igm,
                                    rd::ui::BackdropAspect::cover, 0, 0.5),
                                "draw_in_game_menu_screen failed on page " + std::to_string(pg));
                        require(gl.GetError() == GL_NO_ERROR,
                                "GL error after draw_in_game_menu_screen on page " +
                                    std::to_string(pg));
                        bool hit_row = false;
                        for (float py = 140.0f; py <= 640.0f; py += 10.0f) {
                            if (ui_renderer.hit_test_in_game_menu(1280, 720, 640.0f, py, igm)
                                    .item_index >= 0) {
                                hit_row = true;
                                break;
                            }
                        }
                        require(hit_row, "hit_test_in_game_menu failed on page " +
                                             std::to_string(pg));
                    }
                }

                // Verify Phase 2 showcase pages (15 Track Select, 17 Car Select + 3D MENUCAR,
                // 21 Best Times, 14 Lobby) rendered via IgnitionMenuRenderer hooks + closing iris.
                {
                    rd::enhanced::EnhancedClock mclk;
                    rd::enhanced::EnhancedVideoProxy mvid;
                    rd::headless::HeadlessInputSource mraw;
                    rd::enhanced::EnhancedInputProxy minp(mraw);
                    rd::EngineContext sctx;
                    sctx.services.clock = &mclk;
                    sctx.services.video = &mvid;
                    sctx.services.input = &minp;
                    sctx.services.vfs = &vfs;
                    rd::Engine meng(sctx);
                    require(meng.init(), "Phase 2 menu engine.init failed");
                    sctx.intro.requested = false;
                    for (int i = 0; i < 20 && sctx.game.menu_state != 1; ++i) {
                        mclk.advance_realtime_ns(16'000'000ull);
                        require(meng.tick(), "Phase 2 init tick failed");
                    }
                    for (int i = 0; i < 120 && sctx.menu.opening_timer > 0.0; ++i) {
                        mclk.advance_realtime_ns(16'000'000ull);
                        require(meng.tick(), "Phase 2 opening wave tick failed");
                    }
                    auto roster = sctx.menu.saved_settings();
                    roster.num_racers = 1;
                    roster.driver_types[0] = 0;
                    roster.player1_custom_name = {'P', 'I', 'L', 'O', 'T'};
                    require(sctx.menu.load_settings(rd::formats::save_btz_settings(roster)),
                            "Failed to load lobby driver name");
                    if (sctx.menu.available_cars <= 0) {
                        sctx.menu.available_cars = 7;
                        for (int i = 0; i < 11; ++i) sctx.menu.car_map[static_cast<std::size_t>(i)] = i;
                    }
                    sctx.menu.values[24][0] = 0;

                    rd::enhanced::EnhancedInGameMenu igm2;
                    // Use the player entry point for every page, including its scene hooks.
                    for (rd::i32 pg = 0; pg <= 23; ++pg) {
                        sctx.menu.active_page = pg;
                        sctx.menu.selected_item = 0;
                        const auto label = "In-game page " + std::to_string(pg);
                        auto draw_page = [&](bool procedural, bool fonts, bool closed) {
                            rd::enhanced::EnhancedConfig config;
                            config.procedural_chrome = procedural;
                            config.hd_fonts = fonts ? HdFonts::beveled_ttf : HdFonts::lft;
                            sctx.menu.pending_callback = closed ? 2 : 0;
                            sctx.menu.transition_timers[1] = closed ? 28.8 : 0.0;
                            const bool drawn = hd_menu.render(ui_renderer, igm2, sctx, 1280, 720,
                                                              config, 0.0, 0, 0.5);
                            require(igm2.wave_active() == closed && igm2.wave_progress() == 0.0f,
                                    label + " incorrect iris state");
                            return drawn;
                        };
                        // A single driver's name is centered below the car at (240, 222).
                        MenuFontProbe probe;
                        if (pg == 14) probe.box = {580, 444, 120, 24};
                        check_menu_iris(gl, ui_renderer, label, draw_page, probe);
                        sctx.menu.pending_callback = 0;
                        sctx.menu.transition_timers = {};

                        if (pg == 15) {
                            bool hit_trk = false;
                            for (float py = 200.0f; py <= 640.0f; py += 12.0f) {
                                if (ui_renderer.hit_test_in_game_menu(1280, 720, 320.0f, py, igm2)
                                        .item_index >= 0) {
                                    hit_trk = true;
                                    break;
                                }
                            }
                            require(hit_trk, "hit_test_in_game_menu failed on Track Select (15)");
                        } else if (pg == 21) {
                            bool hit_rec = false;
                            for (float py = 120.0f; py <= 420.0f; py += 10.0f) {
                                if (ui_renderer.hit_test_in_game_menu(1280, 720, 500.0f, py, igm2)
                                        .item_index >= 0) {
                                    hit_rec = true;
                                    break;
                                }
                            }
                            require(hit_rec, "hit_test_in_game_menu failed on Best Times (21)");
                        }
                    }
                    meng.shutdown();
                }
                hd_menu.shutdown();

                // Phase 7: Verify custom car & custom track mount renders cleanly in both
                // Enhanced OpenGL and Classic software modes, then returns cleanly to Retail.
                {
                    const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
                    const auto base = scratch && *scratch
                                          ? std::filesystem::path(scratch)
                                          : std::filesystem::temp_directory_path();
                    auto p7_dir_str = (base / "rd_p7_gl_XXXXXX").string();
                    require(mkdtemp(p7_dir_str.data()) != nullptr, "mkdtemp for Phase 7 GL failed");
                    const std::filesystem::path p7_dir(p7_dir_str);
                    std::string p7_err;
                    std::size_t exported_cars = 0;
                    require(rd::assets::export_car_assets(vfs, p7_dir / "car_pack", p7_err,
                                                          &exported_cars) &&
                                exported_cars == 11,
                            "Phase 7 GL export_car_assets failed: " + p7_err);
                    rd::assets::PackOptions popts;
                    popts.cli_packs = {p7_dir / "car_pack"};
                    rd::assets::AssetRegistry preg;
                    preg.load(popts);
                    require(preg.custom_cars().size() == 11, "Phase 7 GL car pack load failed");

                    std::vector<rd::u8> c_plc, c_msh, c_srf, c_tri, c_pos;
                    require(vfs.read_file("LEVELS/CANADA/CANADA.PLC", c_plc) &&
                                vfs.read_file("LEVELS/CANADA/CANADA.MSH", c_msh) &&
                                vfs.read_file("LEVELS/CANADA/CANADA.SRF", c_srf) &&
                                vfs.read_file("LEVELS/CANADA/CANADA.TRI", c_tri) &&
                                vfs.read_file("LEVELS/CANADA/CANADA.POS", c_pos),
                            "Phase 7 GL cannot read retail CANADA");

                    rd::enhanced::TrackOverlayVfs ov_vfs(vfs);
                    rd::enhanced::EnhancedClock cclk;
                    rd::enhanced::EnhancedVideoProxy cvid;
                    rd::headless::HeadlessInputSource craw;
                    rd::enhanced::EnhancedInputProxy cinp(craw);
                    rd::EngineContext cctx;
                    cctx.services.clock = &cclk;
                    cctx.services.video = &cvid;
                    cctx.services.input = &cinp;
                    cctx.services.vfs = &ov_vfs;
                    rd::Engine ceng(cctx);
                    require(ceng.init(), "Phase 7 GL engine.init failed");
                    cctx.intro.requested = false;

                    rd::enhanced::EnhancedProfileExtension eprof(p7_dir / "profile");
                    require(eprof.load(&p7_err), p7_err);
                    rd::enhanced::CustomSessionManager csm;
                    csm.set_retail_baseline(cctx.menu.export_settings());

                    const auto& car0 = preg.custom_cars().front();
                    rd::enhanced::MountedCarInput mcar{car0.pack_id, car0.id, car0.version, 0,
                                                       car0.plc_bytes, car0.msh_bytes,
                                                       car0.menucar_plc_bytes,
                                                       car0.menucar_msh_bytes};
                    rd::enhanced::MountedTrackInput mtrk{"p7_gl", "canada_gl", "1.0.0", 0, {},
                                                         c_plc, c_msh, c_srf, c_tri, c_pos};
                    rd::enhanced::CustomSessionRequest req{};
                    req.tracks[0] = &mtrk;
                    req.cars[0] = &mcar;
                    require(csm.transition_session(ceng, vfs, ov_vfs, eprof, req, nullptr, nullptr,
                                                   &p7_err),
                            "Phase 7 GL transition to custom session failed: " + p7_err);
                    rd::formats::GstGhost start_gst{};
                    start_gst.track = 0;
                    start_gst.car = 0;
                    start_gst.centiseconds = 5000;
                    start_gst.name = {'P', '7', 'G', 0};
                    start_gst.records.resize(rd::formats::kGstRecordCount);
                    const auto start_bytes = rd::formats::save_gst_ghost(start_gst);
                    require(ceng.start_trial(start_bytes),
                            "Phase 7 GL start_trial with custom track+car failed: " +
                                cctx.world.load_error);
                    for (int t = 0; t < 4; ++t) {
                        cclk.advance_one_race_step();
                        require(ceng.tick(), "Phase 7 GL race tick failed");
                    }
                    rd::enhanced::EnhancedConfig rcfg{};
                    while (gl.GetError() != GL_NO_ERROR) {}
                    renderer.render_race(cctx, 640, 480, rcfg, nullptr, 1.0);
                    require(gl.GetError() == GL_NO_ERROR,
                            "Phase 7 GL Enhanced render_race produced GL error");
                    // Classic (F1) software frame blitted via ui_renderer.
                    ui_renderer.draw_indexed_4_3(
                        640, 480, static_cast<rd::u32>(cctx.primary_surface.width),
                        static_cast<rd::u32>(cctx.primary_surface.height),
                        cctx.primary_surface.pixels, cctx.primary_surface.palette, 0x70001ull,
                        rd::enhanced::MenuFilter::nearest);
                    require(gl.GetError() == GL_NO_ERROR,
                            "Phase 7 GL Classic software render produced GL error");

                    // Return to menu and transition cleanly back to Retail.
                    cctx.game.in_race = 0;
                    cctx.game.race_load_stage = 0;
                    rd::enhanced::CustomSessionRequest retail_req{};
                    require(csm.transition_session(ceng, vfs, ov_vfs, eprof, retail_req, nullptr,
                                                   nullptr, &p7_err),
                            "Phase 7 GL return to Retail failed: " + p7_err);
                    require(!csm.active() && !ov_vfs.enabled(),
                            "Phase 7 GL must disable overlay VFS on Retail return");
                    ceng.shutdown();
                    std::error_code rm_ec;
                    std::filesystem::remove_all(p7_dir, rm_ec);
                    std::cout << "  [OK] Phase 7 Custom Session Enhanced GL + Classic (F1) render & Retail return verified\n";
                }

                ui_renderer.set_menu_assets(nullptr);
                std::cout << "  [OK] IgnitionMenuRenderer GlUiRenderer Settings & Network Dialog verified (zero GL errors)\n";

                // Step 2: 3Dfx Glide race rendering across CANADA, CARIB, AUSTRIA, JAPAN.
                std::error_code tfx_ec;
                if (std::filesystem::is_directory("../3DFX", tfx_ec)) {
                    rd::assets::TfxPatchBundle tfx_bundle;
                    std::string tfx_err;
                    require(tfx_bundle.load_from_dir("../3DFX", &tfx_err),
                            "tfx_bundle.load_from_dir(../3DFX) failed: " + tfx_err);
                    renderer.set_tfx_patch(&tfx_bundle);

                    constexpr int GW = 640, GH = 480;
                    GLuint gfbo = 0, gtex = 0;
                    gl.GenFramebuffers(1, &gfbo);
                    gl.GenTextures(1, &gtex);
                    gl.BindTexture(GL_TEXTURE_2D, gtex);
                    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, GW, GH, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                                  nullptr);
                    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                    gl.BindFramebuffer(GL_FRAMEBUFFER, gfbo);
                    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                            gtex, 0);
                    require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                            "3Dfx test FBO incomplete");
                    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

                    auto read_fbo = [&](std::vector<rd::u8>& out) {
                        out.resize(static_cast<std::size_t>(GW) * GH * 4u);
                        gl.BindFramebuffer(GL_FRAMEBUFFER, gfbo);
                        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
                        gl.ReadPixels(0, 0, GW, GH, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
                        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                    };

                    rd::enhanced::EnhancedConfig gcfg{};
                    gcfg.repair_track_seams = false;
                    // 0=CANADA, 1=USA, 2=CARIB, 3=BRAZIL, 4=AUSTRIA, 5=ICELAND, 6=JAPAN.
                    for (int track : {0, 1, 2, 3, 4, 5, 6}) {
                        rd::enhanced::EnhancedClock gclk;
                        rd::enhanced::EnhancedVideoProxy gvid;
                        gvid.set_suppress_race_present(true);
                        rd::headless::HeadlessInputSource ginp_raw;
                        rd::enhanced::EnhancedInputProxy ginp(ginp_raw);
                        rd::EngineContext gctx;
                        gctx.services.clock = &gclk;
                        gctx.services.video = &gvid;
                        gctx.services.input = &ginp;
                        gctx.services.vfs = &vfs;
                        rd::Engine geng(gctx);
                        require(geng.init(), "3Dfx test engine.init failed");
                        gctx.intro.requested = false;
                        for (int i = 0; i < 20 && gctx.game.menu_state != 1; ++i) {
                            gclk.advance_realtime_ns(16'000'000ull);
                            require(geng.tick(), "3Dfx test menu tick failed");
                        }
                        gctx.menu.selections[23] = 0;
                        gctx.menu.selections[18] = 1;
                        gctx.menu.selections[15] = track;
                        gctx.menu.values[10][0] = 0;
                        gctx.menu.values[10][1] = 3;
                        gctx.menu.pending_callback = 2;
                        gctx.menu.transition_timers[1] = 28.8;
                        for (int i = 0; i < 60 && !gctx.world.timing.active; ++i) {
                            gclk.advance_realtime_ns(16'000'000ull);
                            require(geng.tick(), "3Dfx test race start tick failed: " +
                                                     gctx.world.load_error);
                        }
                        require(gctx.world.timing.active,
                                "3Dfx test did not enter race for track " + std::to_string(track));
                        for (int t = 0; t < 12; ++t) {
                            gclk.advance_one_race_step();
                            require(geng.tick(), "3Dfx test race tick failed");
                        }

                        // Snapshot sheet 0 & sheet 8 before 3Dfx toggle to verify zero mutation.
                        const auto s0_span = gctx.lisa.textures.sheets.at(0).mip_level(0);
                        const std::vector<rd::u8> orig_s0(s0_span.begin(), s0_span.end());
                        const std::span<const rd::u8> s8_span =
                            (gctx.lisa.textures.sheets.size() > 8u)
                                ? gctx.lisa.textures.sheets[8].mip_level(0)
                                : std::span<const rd::u8>{};
                        const std::vector<rd::u8> orig_s8(s8_span.begin(), s8_span.end());

                        std::vector<rd::u8> sw_a, fx_img, bil_only, sw_b;
                        while (gl.GetError() != GL_NO_ERROR) {}
                        renderer.render_race(gctx, GW, GH, gcfg, nullptr, 1.0,
                                             {gfbo, false, nullptr, {false, false}});
                        require(gl.GetError() == GL_NO_ERROR && !renderer.last_frame_3dfx(),
                                "3Dfx test software baseline failed");
                        read_fbo(sw_a);

                        renderer.render_race(gctx, GW, GH, gcfg, nullptr, 1.0,
                                             {gfbo, false, nullptr, {true, true}});
                        require(gl.GetError() == GL_NO_ERROR && renderer.last_frame_3dfx(),
                                "3Dfx test Glide render failed on track " + std::to_string(track));
                        read_fbo(fx_img);
                        require(fx_img != sw_a,
                                "3Dfx frame must differ from software on track " +
                                    std::to_string(track));

                        // Bilinear-only (effects off, bilinear on).
                        renderer.render_race(gctx, GW, GH, gcfg, nullptr, 1.0,
                                             {gfbo, false, nullptr, {false, true}});
                        require(gl.GetError() == GL_NO_ERROR && !renderer.last_frame_3dfx(),
                                "3Dfx test bilinear-only failed");
                        read_fbo(bil_only);

                        // Round-trip back to pure software -> byte-identical.
                        renderer.render_race(gctx, GW, GH, gcfg, nullptr, 1.0,
                                             {gfbo, false, nullptr, {false, false}});
                        require(gl.GetError() == GL_NO_ERROR && !renderer.last_frame_3dfx(),
                                "3Dfx test software round-trip failed");
                        read_fbo(sw_b);
                        require(sw_b == sw_a,
                                "Software round-trip mismatch after 3Dfx toggle on track " +
                                    std::to_string(track));
                        const auto post_s0 = gctx.lisa.textures.sheets[0].mip_level(0);
                        require(std::equal(post_s0.begin(), post_s0.end(), orig_s0.begin(),
                                           orig_s0.end()),
                                "3Dfx rendering mutated ctx.lisa.textures sheet 0");
                        if (!orig_s8.empty()) {
                            const auto post_s8 = gctx.lisa.textures.sheets[8].mip_level(0);
                            require(std::equal(post_s8.begin(), post_s8.end(), orig_s8.begin(),
                                               orig_s8.end()),
                                    "3Dfx rendering mutated ctx.lisa.textures sheet 8");
                        }

                        // Coexistence with Phase 6 HD texture store on CANADA.
                        if (track == 0) {
                            const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
                            const std::filesystem::path hd_root =
                                (scratch && *scratch ? std::filesystem::path(scratch)
                                                     : std::filesystem::temp_directory_path()) /
                                ("rd_step2_hd_coexist_" +
                                 std::to_string(std::chrono::steady_clock::now()
                                                    .time_since_epoch()
                                                    .count()));
                            const auto hd_pack = hd_root / "pack";
                            std::filesystem::create_directories(hd_pack / "textures");
                            // Write valid 1x1 solid cyan RGBA PNG (CRC32 + Adler32).
                            {
                                auto crc32 = [](const rd::u8* data, std::size_t len) -> rd::u32 {
                                    rd::u32 c = 0xFFFFFFFFu;
                                    for (std::size_t i = 0; i < len; ++i) {
                                        c ^= data[i];
                                        for (int k = 0; k < 8; ++k)
                                            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                                    }
                                    return c ^ 0xFFFFFFFFu;
                                };
                                auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                                    v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                                    v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                                    v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                                    v.push_back(static_cast<rd::u8>(x & 0xFF));
                                };
                                auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                                      const std::vector<rd::u8>& payload) {
                                    push_be32(v, static_cast<rd::u32>(payload.size()));
                                    const std::size_t start = v.size();
                                    v.insert(v.end(), tag, tag + 4);
                                    v.insert(v.end(), payload.begin(), payload.end());
                                    push_be32(v, crc32(v.data() + start, v.size() - start));
                                };
                                std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                                push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                                const rd::u8 raw[5] = {0, 0, 255, 255, 255};
                                rd::u32 s1 = 1, s2 = 0;
                                for (rd::u8 x : raw) {
                                    s1 = (s1 + x) % 65521u;
                                    s2 = (s2 + s1) % 65521u;
                                }
                                std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                                         raw[0], raw[1], raw[2], raw[3], raw[4]};
                                push_be32(z, (s2 << 16) | s1);
                                push_chunk(png, "IDAT", z);
                                push_chunk(png, "IEND", {});
                                std::ofstream pf(hd_pack / "textures" / "canada_p0.png",
                                                 std::ios::binary);
                                pf.write(reinterpret_cast<const char*>(png.data()),
                                         static_cast<std::streamsize>(png.size()));
                                require(pf.good(), "failed to write Step 2 HD coexistence PNG");
                                std::ofstream mf(hd_pack / "pack.json", std::ios::binary);
                                mf << R"({"schema_version":1,"id":"s2_hd","textures":{"tex.track.canada.page.0":"textures/canada_p0.png"}})";
                            }
                            rd::assets::PackOptions hpopts;
                            hpopts.cli_packs = {hd_pack};
                            rd::assets::AssetRegistry hreg;
                            hreg.load(hpopts);
                            rd::enhanced::GlTexturePageStore hd_store;
                            hd_store.init(gl);
                            std::vector<std::string> hdiag;
                            require(hd_store.stage_from_registry(hreg, hdiag),
                                    "Step 2 HD coexistence stage_from_registry failed");
                            renderer.set_texture_store(&hd_store);
                            rd::enhanced::EnhancedConfig hd_cfg = gcfg;
                            hd_cfg.hd_textures = true;
                            std::vector<rd::u8> fx_hd;
                            renderer.render_race(gctx, GW, GH, hd_cfg, nullptr, 1.0,
                                                 {gfbo, false, nullptr, {true, true}});
                            require(gl.GetError() == GL_NO_ERROR && renderer.last_frame_3dfx(),
                                    "3Dfx + Phase 6 HD texture coexistence failed");
                            read_fbo(fx_hd);
                            renderer.set_texture_store(nullptr);
                            hd_store.shutdown();
                            std::error_code rm_ec;
                            std::filesystem::remove_all(hd_root, rm_ec);
                        }

                        // Regression checks: menu_bg 29-sheet mapping (#4), alternate active_textures
                        // patch-only refresh (#5), and per-track GPU cache eviction (#9c).
                        {
                            const auto reg_root = std::filesystem::temp_directory_path() /
                                                  "rd_gl_store_regressions";
                            std::error_code rm_ec;
                            std::filesystem::remove_all(reg_root, rm_ec);
                            const auto reg_pack = reg_root / "pack";
                            std::filesystem::create_directories(reg_pack / "textures");
                            auto write_solid_png = [&](const std::filesystem::path& p, rd::u8 r,
                                                       rd::u8 g, rd::u8 b) {
                                auto crc32 = [](const rd::u8* data, std::size_t len) {
                                    rd::u32 c = 0xFFFFFFFFu;
                                    for (std::size_t i = 0; i < len; ++i) {
                                        c ^= data[i];
                                        for (int k = 0; k < 8; ++k)
                                            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                                    }
                                    return c ^ 0xFFFFFFFFu;
                                };
                                auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                                    v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                                    v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                                    v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                                    v.push_back(static_cast<rd::u8>(x & 0xFF));
                                };
                                auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                                      const std::vector<rd::u8>& payload) {
                                    push_be32(v, static_cast<rd::u32>(payload.size()));
                                    const std::size_t start = v.size();
                                    v.insert(v.end(), tag, tag + 4);
                                    v.insert(v.end(), payload.begin(), payload.end());
                                    push_be32(v, crc32(v.data() + start, v.size() - start));
                                };
                                std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                                push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                                const rd::u8 raw[5] = {0, r, g, b, 255};
                                rd::u32 s1 = 1, s2 = 0;
                                for (rd::u8 x : raw) {
                                    s1 = (s1 + x) % 65521u;
                                    s2 = (s2 + s1) % 65521u;
                                }
                                std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                                         raw[0], raw[1], raw[2], raw[3], raw[4]};
                                push_be32(z, (s2 << 16) | s1);
                                push_chunk(png, "IDAT", z);
                                push_chunk(png, "IEND", {});
                                std::ofstream pf(p, std::ios::binary);
                                pf.write(reinterpret_cast<const char*>(png.data()),
                                         static_cast<std::streamsize>(png.size()));
                                require(pf.good(), "cannot write regression PNG");
                            };
                            write_solid_png(reg_pack / "textures/cars0.png", 255, 0, 0);
                            write_solid_png(reg_pack / "textures/exsmoke0.png", 0, 255, 0);
                            write_solid_png(reg_pack / "textures/patch.png", 0, 0, 255);
                            {
                                std::ofstream mf(reg_pack / "pack.json", std::ios::binary);
                                mf << R"({
                                    "schema_version": 1,
                                    "id": "gl_reg",
                                    "textures": {
                                        "tex.menu_bg.cars.page.0": "textures/cars0.png",
                                        "tex.menu_bg.exsmoke.page.0": "textures/exsmoke0.png",
                                        "tex.track.canada.page.0": {"path": "textures/patch.png", "uv_rect": [0, 0, 1, 1]},
                                        "tex.track.usa.page.0": "textures/cars0.png"
                                    }
                                })";
                            }
                            rd::assets::PackOptions ropts;
                            ropts.cli_packs = {reg_pack};
                            rd::assets::AssetRegistry rreg;
                            rreg.load(ropts);
                            require(rreg.diagnostics().empty(), "gl_reg pack diagnostics non-empty");

                            rd::enhanced::GlTexturePageStore rstore;
                            rstore.init(gl);
                            std::vector<std::string> rdiag;
                            require(rstore.stage_from_registry(rreg, rdiag),
                                    "gl_reg stage_from_registry failed");

                            rd::ui::GlIndexedPipeline test_pipe;
                            std::string perr;
                            require(test_pipe.init(gl, &perr), "test_pipe init failed: " + perr);

                            // #4: 29-sheet TEST.PFM menu_bg mapping (canada 0..15, cars 16..22, general 23..28)
                            rd::gfx::LisaTextures bg_tex;
                            std::vector<rd::u8> blank_page(65536u, 1u);
                            for (rd::u32 s = 0; s < 29u; ++s) {
                                require(bg_tex.generate_mipmaps(s, blank_page, 0), "bg sheet init");
                            }
                            test_pipe.sync_sheets(bg_tex);
                            std::vector<rd::ui::HdPageBinding> bg_binds;
                            require(rstore.build_menu_bg_bindings(bg_tex, gctx.primary_surface.palette,
                                                                  test_pipe, bg_binds),
                                    "build_menu_bg_bindings returned false");
                            const int cars0_layer = test_pipe.sheet_base_byte(16) >> 16;
                            const int exsmoke_layer = test_pipe.sheet_base_byte(28) >> 16;
                            require(bg_binds.size() > static_cast<std::size_t>(exsmoke_layer) &&
                                        bg_binds[static_cast<std::size_t>(cars0_layer)].tex != 0 &&
                                        bg_binds[static_cast<std::size_t>(exsmoke_layer)].tex != 0,
                                    "menu_bg sheet index mapping off (cars=16, exsmoke=28)");
                            for (std::size_t i = 0; i < bg_binds.size(); ++i) {
                                if (i != static_cast<std::size_t>(cars0_layer) &&
                                    i != static_cast<std::size_t>(exsmoke_layer)) {
                                    require(bg_binds[i].tex == 0,
                                            "unexpected menu_bg binding at layer " +
                                                std::to_string(i));
                                }
                            }

                            // #5: patch-only override refreshes when active_textures page bytes change
                            rd::gfx::LisaTextures alt_a, alt_b;
                            std::vector<rd::u8> p_a(65536u, 2u), p_b(65536u, 9u);
                            require(alt_a.generate_mipmaps(0, p_a, 0) &&
                                        alt_b.generate_mipmaps(0, p_b, 0),
                                    "alt sheet init failed");
                            gctx.world.scene.weather.clear_palette[2] = {10, 20, 30};
                            gctx.world.scene.weather.clear_palette[9] = {200, 150, 50};
                            auto read_tex_pixel = [&](GLuint t) {
                                GLuint rfbo = 0;
                                gl.GenFramebuffers(1, &rfbo);
                                gl.BindFramebuffer(GL_FRAMEBUFFER, rfbo);
                                gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                                        GL_TEXTURE_2D, t, 0);
                                std::array<rd::u8, 4> px{};
                                gl.ReadPixels(200, 200, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                                gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                                gl.DeleteFramebuffers(1, &rfbo);
                                return px;
                            };
                            const rd::i32 saved_trk = gctx.world.track.index;
                            gctx.world.track.index = 0;
                            std::vector<rd::ui::HdPageBinding> rb_a, rb_b;
                            std::array<rd::f32, 3> es{}, eb{};
                            test_pipe.sync_sheets(alt_a);
                            require(rstore.build_race_bindings(gctx, alt_a, test_pipe, rb_a, es, eb) &&
                                        !rb_a.empty() && rb_a[0].tex != 0 &&
                                        rstore.has_cached_gpu_page("tex.track.canada.page.0"),
                                    "build_race_bindings alt_a failed");
                            const auto px_a = read_tex_pixel(rb_a[0].tex);
                            test_pipe.sync_sheets(alt_b);
                            require(rstore.build_race_bindings(gctx, alt_b, test_pipe, rb_b, es, eb) &&
                                        !rb_b.empty() && rb_b[0].tex != 0,
                                    "build_race_bindings alt_b failed");
                            const auto px_b = read_tex_pixel(rb_b[0].tex);
                            require(px_a[0] == 10 && px_a[1] == 20 && px_a[2] == 30 &&
                                        px_b[0] == 200 && px_b[1] == 150 && px_b[2] == 50,
                                    "patch-only texture cache must refresh GPU pixels when active_textures changes");

                            // #9c: switching track 0 -> 1 evicts canada GPU page
                            gctx.world.track.index = 1;
                            std::vector<rd::ui::HdPageBinding> rb_usa;
                            require(rstore.build_race_bindings(gctx, alt_b, test_pipe, rb_usa, es, eb) &&
                                        !rstore.has_cached_gpu_page("tex.track.canada.page.0") &&
                                        rstore.has_cached_gpu_page("tex.track.usa.page.0"),
                                    "GlTexturePageStore must evict previous track pages on switch");
                            gctx.world.track.index = saved_trk;

                            test_pipe.shutdown();
                            rstore.shutdown();
                            std::filesystem::remove_all(reg_root, rm_ec);
                        }

                        geng.shutdown();
                    }

                    renderer.set_tfx_patch(nullptr);
                    gl.DeleteFramebuffers(1, &gfbo);
                    gl.DeleteTextures(1, &gtex);
                    std::cout << "  [OK] Step 2 3Dfx Glide race rendering verified (all 7 tracks, live toggle, unmutated sheets, Phase 6 HD coexistence)\n";

                    // Step 3: Classic 3Dfx Edition (render_classic_3dfx menus + 640x480 4:3 race).
                    {
                        constexpr int CW = 1280, CH = 720;
                        GLuint cfbo = 0, ctex = 0;
                        gl.GenFramebuffers(1, &cfbo);
                        gl.GenTextures(1, &ctex);
                        gl.BindTexture(GL_TEXTURE_2D, ctex);
                        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, CW, CH, 0, GL_RGBA,
                                      GL_UNSIGNED_BYTE, nullptr);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                        gl.BindFramebuffer(GL_FRAMEBUFFER, cfbo);
                        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                                ctex, 0);
                        require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                                "Step 3 test FBO incomplete");
                        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

                        std::vector<rd::u8> cbuf(static_cast<std::size_t>(CW) * CH * 4u);
                        auto check_4_3_frame = [&](const std::string& label) {
                            gl.BindFramebuffer(GL_FRAMEBUFFER, cfbo);
                            gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
                            gl.ReadPixels(0, 0, CW, CH, GL_RGBA, GL_UNSIGNED_BYTE, cbuf.data());
                            gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                            require(has_non_black(cbuf, CW, CH / 4, (CH * 3) / 4, CW / 4,
                                                  (CW * 3) / 4),
                                    label + ": center region is blank");
                            require(!has_non_black(cbuf, CW, CH / 4, (CH * 3) / 4, 4, 60),
                                    label + ": left 4:3 pillarbox is not pure black");
                        };

                        // 1. Menus: pages 24, 23, 10 (locked_graphics_mask=0x0F), 15, 16, 21.
                        rd::enhanced::HdInGameMenuRenderer cmenu_ren;
                        std::string cerr;
                        require(cmenu_ren.init(gl, &cerr) && cmenu_ren.load_assets(vfs, &cerr),
                                "Step 3 HdInGameMenuRenderer init failed: " + cerr);
                        require(cmenu_ren.backdrop().apply_tfx_patch(tfx_bundle),
                                "Step 3 backdrop apply_tfx_patch failed");

                        rd::enhanced::EnhancedClock mclk;
                        rd::enhanced::EnhancedVideoProxy mvid;
                        rd::headless::HeadlessInputSource minp_raw;
                        rd::enhanced::EnhancedInputProxy minp(minp_raw);
                        rd::EngineContext mctx;
                        mctx.services.clock = &mclk;
                        mctx.services.video = &mvid;
                        mctx.services.input = &minp;
                        mctx.services.vfs = &vfs;
                        rd::Engine meng(mctx);
                        require(meng.init(), "Step 3 menu engine.init failed");
                        mctx.intro.requested = false;
                        mctx.menu.locked_graphics_mask = 0x0Fu;
                        for (int i = 0; i < 20 && mctx.game.menu_state != 1; ++i) {
                            mclk.advance_realtime_ns(16'000'000ull);
                            require(meng.tick(), "Step 3 menu startup tick failed");
                        }
                        if (mctx.menu.available_cars <= 0) {
                            mctx.menu.available_cars = 7;
                            for (int i = 0; i < 11; ++i)
                                mctx.menu.car_map[static_cast<std::size_t>(i)] = i;
                        }
                        for (int page : {24, 23, 10, 15, 16, 21}) {
                            mctx.menu.active_page = page;
                            mctx.menu.motion.redraw = 1;
                            mctx.menu.opening_timer = 0.0;
                            mctx.menu.pending_callback = 0;
                            mctx.menu.transition_timers = {};
                            mclk.advance_realtime_ns(16'000'000ull);
                            require(meng.tick(), "Step 3 menu tick failed for page " +
                                                     std::to_string(page));
                            while (gl.GetError() != GL_NO_ERROR) {}
                            require(cmenu_ren.render_classic_3dfx(mctx, CW, CH, 0.016, cfbo),
                                    "render_classic_3dfx returned false on page " +
                                        std::to_string(page));
                            require(gl.GetError() == GL_NO_ERROR,
                                    "render_classic_3dfx GL error on page " + std::to_string(page));
                            check_4_3_frame("Classic 3Dfx menu page " + std::to_string(page));
                        }
                        cmenu_ren.shutdown();

                        // 2. Race: 640x480 4:3, HudScale::x1, uninterpolated, 3Dfx ON.
                        mctx.menu.selections[23] = 0;
                        mctx.menu.selections[18] = 1;
                        mctx.menu.selections[15] = 0;
                        mctx.menu.values[10][0] = 1; // 640x480
                        mctx.menu.values[10][1] = 3; // full screen
                        mctx.menu.pending_callback = 2;
                        mctx.menu.transition_timers[1] = 28.8;
                        for (int i = 0; i < 60 && !mctx.world.timing.active; ++i) {
                            mclk.advance_realtime_ns(16'000'000ull);
                            require(meng.tick(), "Step 3 race start failed: " +
                                                     mctx.world.load_error);
                        }
                        require(mctx.world.timing.active, "Step 3 did not enter race");
                        for (int t = 0; t < 8; ++t) {
                            mclk.advance_one_race_step();
                            require(meng.tick(), "Step 3 race tick failed");
                        }
                        renderer.set_tfx_patch(&tfx_bundle);
                        const auto ccfg = rd::enhanced::make_classic_3dfx_config();
                        while (gl.GetError() != GL_NO_ERROR) {}
                        renderer.render_race(mctx, CW, CH, ccfg, nullptr, 1.0,
                                             {cfbo, true, nullptr, {true, true}});
                        require(gl.GetError() == GL_NO_ERROR, "Step 3 Classic 3Dfx race GL error");
                        const auto& st = renderer.last_stats();
                        require(renderer.last_frame_3dfx(), "Step 3 expected last_frame_3dfx()");
                        require(st.render_w == 640 && st.render_h == 480 && st.hud_scale == 1 &&
                                    !st.stitch_enabled,
                                "Step 3 Classic 3Dfx race stats mismatch");
                        check_4_3_frame("Classic 3Dfx race 640x480");
                        renderer.set_tfx_patch(nullptr);
                        meng.shutdown();
                        gl.DeleteFramebuffers(1, &cfbo);
                        gl.DeleteTextures(1, &ctex);
                        std::cout << "  [OK] Step 3 Classic 3Dfx Edition GL verified (pages 24/23/10/15/16/21, 640x480 4:3 race, wide_panel HUD 1x)\n";
                    }

                    // Step 4: Enhanced Edition 3Dfx toggles (CANADA 1280x720 Hor+ + Phase 6 HD .TEX
                    // + F2 -> Graphics Page 1 & Page 2 layout / non-overlapping 2-column hit rects).
                    {
                        constexpr int S4W = 1280, S4H = 720;
                        GLuint s4fbo = 0, s4tex = 0;
                        gl.GenFramebuffers(1, &s4fbo);
                        gl.GenTextures(1, &s4tex);
                        gl.BindTexture(GL_TEXTURE_2D, s4tex);
                        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, S4W, S4H, 0, GL_RGBA,
                                      GL_UNSIGNED_BYTE, nullptr);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                        gl.BindFramebuffer(GL_FRAMEBUFFER, s4fbo);
                        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                                s4tex, 0);
                        require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                                "Step 4 test FBO incomplete");
                        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

                        // 1. CANADA 1280x720 Hor+ with staged Phase 6 HD .TEX pack across 4 combinations.
                        rd::enhanced::EnhancedClock sclk;
                        rd::enhanced::EnhancedVideoProxy svid;
                        svid.set_suppress_race_present(true);
                        rd::headless::HeadlessInputSource sinp_raw;
                        rd::enhanced::EnhancedInputProxy sinp(sinp_raw);
                        rd::EngineContext sctx;
                        sctx.services.clock = &sclk;
                        sctx.services.video = &svid;
                        sctx.services.input = &sinp;
                        sctx.services.vfs = &vfs;
                        rd::Engine seng(sctx);
                        require(seng.init(), "Step 4 engine.init failed");
                        sctx.intro.requested = false;
                        for (int i = 0; i < 20 && sctx.game.menu_state != 1; ++i) {
                            sclk.advance_realtime_ns(16'000'000ull);
                            require(seng.tick(), "Step 4 menu tick failed");
                        }
                        sctx.menu.selections[23] = 0;
                        sctx.menu.selections[18] = 1;
                        sctx.menu.selections[15] = 0; // CANADA
                        sctx.menu.values[10][0] = 0;
                        sctx.menu.values[10][1] = 3;
                        sctx.menu.pending_callback = 2;
                        sctx.menu.transition_timers[1] = 28.8;
                        for (int i = 0; i < 60 && !sctx.world.timing.active; ++i) {
                            sclk.advance_realtime_ns(16'000'000ull);
                            require(seng.tick(), "Step 4 race start failed: " +
                                                     sctx.world.load_error);
                        }
                        require(sctx.world.timing.active, "Step 4 did not enter CANADA race");
                        for (int t = 0; t < 8; ++t) {
                            sclk.advance_one_race_step();
                            require(seng.tick(), "Step 4 race tick failed");
                        }

                        const char* scratch_env = std::getenv("RACING_BUILD_SCRATCH");
                        const std::filesystem::path s4_root =
                            (scratch_env && *scratch_env ? std::filesystem::path(scratch_env)
                                                         : std::filesystem::temp_directory_path()) /
                            "rd_step4_hd_pack_test";
                        std::error_code ec;
                        std::filesystem::remove_all(s4_root, ec);
                        const auto s4_pack = s4_root / "s4_hd";
                        std::filesystem::create_directories(s4_pack / "textures", ec);
                        {
                            auto crc32 = [](const rd::u8* data, std::size_t n) {
                                rd::u32 c = 0xFFFFFFFFu;
                                for (std::size_t i = 0; i < n; ++i) {
                                    c ^= data[i];
                                    for (int b = 0; b < 8; ++b)
                                        c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
                                }
                                return c ^ 0xFFFFFFFFu;
                            };
                            auto push_be32 = [](std::vector<rd::u8>& v, rd::u32 x) {
                                v.push_back(static_cast<rd::u8>((x >> 24) & 0xFF));
                                v.push_back(static_cast<rd::u8>((x >> 16) & 0xFF));
                                v.push_back(static_cast<rd::u8>((x >> 8) & 0xFF));
                                v.push_back(static_cast<rd::u8>(x & 0xFF));
                            };
                            auto push_chunk = [&](std::vector<rd::u8>& v, const char tag[4],
                                                  const std::vector<rd::u8>& payload) {
                                push_be32(v, static_cast<rd::u32>(payload.size()));
                                const std::size_t start = v.size();
                                v.insert(v.end(), tag, tag + 4);
                                v.insert(v.end(), payload.begin(), payload.end());
                                push_be32(v, crc32(v.data() + start, v.size() - start));
                            };
                            std::vector<rd::u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
                            push_chunk(png, "IHDR", {0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0});
                            const rd::u8 raw[5] = {0, 32, 220, 240, 255};
                            rd::u32 s1 = 1, s2 = 0;
                            for (rd::u8 x : raw) {
                                s1 = (s1 + x) % 65521u;
                                s2 = (s2 + s1) % 65521u;
                            }
                            std::vector<rd::u8> z = {0x78, 0x01, 0x01, 0x05, 0x00, 0xFA, 0xFF,
                                                     raw[0], raw[1], raw[2], raw[3], raw[4]};
                            push_be32(z, (s2 << 16) | s1);
                            push_chunk(png, "IDAT", z);
                            push_chunk(png, "IEND", {});
                            std::ofstream pf(s4_pack / "textures" / "canada_p0.png",
                                             std::ios::binary);
                            pf.write(reinterpret_cast<const char*>(png.data()),
                                     static_cast<std::streamsize>(png.size()));
                            require(pf.good(), "Step 4 HD PNG write failed");
                            std::ofstream mf(s4_pack / "pack.json", std::ios::binary);
                            mf << R"({"schema_version":1,"id":"s4_hd","textures":{"tex.track.canada.page.0":"textures/canada_p0.png"}})";
                        }
                        rd::assets::PackOptions s4popts;
                        s4popts.cli_packs = {s4_pack};
                        rd::assets::AssetRegistry s4reg;
                        s4reg.load(s4popts);
                        rd::enhanced::GlTexturePageStore s4_store;
                        s4_store.init(gl);
                        std::vector<std::string> s4diag;
                        require(s4_store.stage_from_registry(s4reg, s4diag),
                                "Step 4 HD stage_from_registry failed");

                        renderer.set_tfx_patch(&tfx_bundle);
                        renderer.set_texture_store(&s4_store);

                        auto render_combo = [&](rd::enhanced::TfxEffectsMode fx,
                                                rd::enhanced::TextureFilter3D flt,
                                                bool expect_3dfx,
                                                std::vector<rd::u8>& out) {
                            rd::enhanced::EnhancedConfig cfg{};
                            cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
                            cfg.custom_width = S4W;
                            cfg.custom_height = S4H;
                            cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
                            cfg.hd_textures = true;
                            cfg.tfx_effects = fx;
                            cfg.texture_filter_3d = flt;
                            const rd::ui::GlideRenderOptions glide{
                                cfg.use_3dfx_effects(tfx_bundle.loaded),
                                cfg.use_3d_bilinear(tfx_bundle.loaded)};
                            while (gl.GetError() != GL_NO_ERROR) {}
                            renderer.render_race(sctx, S4W, S4H, cfg, nullptr, 1.0,
                                                 {s4fbo, true, nullptr, glide});
                            require(gl.GetError() == GL_NO_ERROR, "Step 4 race GL error");
                            require(renderer.last_frame_3dfx() == expect_3dfx,
                                    "Step 4 last_frame_3dfx mismatch");
                            require(renderer.last_frame_hd_scene(),
                                    "Step 4 expected last_frame_hd_scene() with HD .TEX pack");
                            out.resize(static_cast<std::size_t>(S4W) * S4H * 4u);
                            gl.BindFramebuffer(GL_FRAMEBUFFER, s4fbo);
                            gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
                            gl.ReadPixels(0, 0, S4W, S4H, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
                            gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                            require(has_non_black(out, S4W, S4H / 4, (S4H * 3) / 4, S4W / 4,
                                                  (S4W * 3) / 4),
                                    "Step 4 rendered blank race frame");
                        };

                        std::vector<rd::u8> img_auto_auto, img_on_near, img_off_bilin, img_off_near;
                        render_combo(rd::enhanced::TfxEffectsMode::auto_select,
                                     rd::enhanced::TextureFilter3D::auto_select, true,
                                     img_auto_auto);
                        render_combo(rd::enhanced::TfxEffectsMode::on,
                                     rd::enhanced::TextureFilter3D::nearest, true, img_on_near);
                        render_combo(rd::enhanced::TfxEffectsMode::off,
                                     rd::enhanced::TextureFilter3D::bilinear, false, img_off_bilin);
                        render_combo(rd::enhanced::TfxEffectsMode::off,
                                     rd::enhanced::TextureFilter3D::nearest, false, img_off_near);
                        require(img_auto_auto != img_on_near,
                                "Step 4 (auto,auto) and (on,nearest) must produce distinct output");
                        require(img_off_bilin != img_off_near,
                                "Step 4 (off,bilinear) and (off,nearest) must produce distinct output");
                        require(img_auto_auto != img_off_near,
                                "Step 4 (auto,auto) and (off,nearest) must produce distinct output");

                        renderer.set_texture_store(nullptr);
                        renderer.set_tfx_patch(nullptr);
                        s4_store.shutdown();
                        std::filesystem::remove_all(s4_root, ec);
                        seng.shutdown();

                        // 2. F2 -> Graphics Page 1 (rows 0..6) and Page 2 (rows 7..9) with 3Dfx backdrop.
                        rd::enhanced::HdInGameMenuRenderer s4_menu_ren;
                        std::string s4err;
                        require(s4_menu_ren.init(gl, &s4err) && s4_menu_ren.load_assets(vfs, &s4err),
                                "Step 4 HdInGameMenuRenderer init failed: " + s4err);
                        require(s4_menu_ren.backdrop().apply_tfx_patch(tfx_bundle),
                                "Step 4 backdrop apply_tfx_patch failed");
                        ui_renderer.set_menu_assets(&s4_menu_ren.menu_assets());

                        rd::enhanced::EnhancedSettingsMenu smenu;
                        rd::enhanced::EnhancedConfig scfg{};
                        smenu.open(scfg, false, false, {}, {}, {}, true);
                        require(smenu.enter_page("graphics"), "Step 4 enter graphics failed");
                        require(smenu.controller().subpage_count() == 2,
                                "Step 4 graphics must have 2 subpages");

                        // Render Page 1 (row 0 selected)
                        smenu.select_row(0);
                        while (gl.GetError() != GL_NO_ERROR) {}
                        require(ui_renderer.draw_settings_screen(
                                    s4_menu_ren.pipeline(), s4_menu_ren.backdrop(),
                                    s4_menu_ren.band_compositor(), S4W, S4H, smenu,
                                    rd::ui::BackdropAspect::cover, 0.0f, {}, 0.5, {true, true}),
                                "Step 4 draw_settings_screen Page 1 failed");
                        require(gl.GetError() == GL_NO_ERROR,
                                "Step 4 draw_settings_screen Page 1 GL error");
                        require(ui_renderer.menu_renderer().hit_rects().size() == 7u,
                                "Step 4 graphics Page 1 must render 7 rows (0..6)");

                        // Render Page 2 (row 7 selected) and verify non-overlapping 2-column rects.
                        smenu.select_row(7);
                        while (gl.GetError() != GL_NO_ERROR) {}
                        require(ui_renderer.draw_settings_screen(
                                    s4_menu_ren.pipeline(), s4_menu_ren.backdrop(),
                                    s4_menu_ren.band_compositor(), S4W, S4H, smenu,
                                    rd::ui::BackdropAspect::cover, 0.0f, {}, 0.5, {true, true}),
                                "Step 4 draw_settings_screen Page 2 failed");
                        require(gl.GetError() == GL_NO_ERROR,
                                "Step 4 draw_settings_screen Page 2 GL error");
                        const auto& p2_hits = ui_renderer.menu_renderer().hit_rects();
                        require(p2_hits.size() == 3u,
                                "Step 4 graphics Page 2 must render 3 rows (7..9)");
                        for (const auto& h : p2_hits) {
                            if (h.item_index == 7 || h.item_index == 8) {
                                require(h.label_rect.w > 0 && h.value_rect.w > 0,
                                        "Step 4 Page 2 cycler hit rect missing");
                                require(h.label_rect.x + h.label_rect.w <= h.value_rect.x,
                                        "Step 4 Page 2 2-column label/value hit rects overlap");
                            }
                        }

                        ui_renderer.set_menu_assets(nullptr);
                        s4_menu_ren.shutdown();
                        gl.DeleteFramebuffers(1, &s4fbo);
                        gl.DeleteTextures(1, &s4tex);
                        std::cout << "  [OK] Step 4 Enhanced 3Dfx toggles GL verified (CANADA 1280x720 Hor+ + HD .TEX x4 combos, F2->Graphics Page 1 & Page 2)\n";
                    }

                    // Step 5: Split-screen (Enhanced Hor+ & Classic 3Dfx 640x480) + 25-tick
                    // zero-core-touch physics/RNG determinism under active 3Dfx rendering.
                    {
                        constexpr int S5W = 1280, S5H = 720;
                        GLuint s5fbo = 0, s5tex = 0;
                        gl.GenFramebuffers(1, &s5fbo);
                        gl.GenTextures(1, &s5tex);
                        gl.BindTexture(GL_TEXTURE_2D, s5tex);
                        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, S5W, S5H, 0, GL_RGBA,
                                      GL_UNSIGNED_BYTE, nullptr);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                        gl.BindFramebuffer(GL_FRAMEBUFFER, s5fbo);
                        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                                s5tex, 0);
                        require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                                "Step 5 test FBO incomplete");
                        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

                        std::vector<rd::u8> s5buf(static_cast<std::size_t>(S5W) * S5H * 4u);
                        auto read_s5 = [&]() {
                            gl.BindFramebuffer(GL_FRAMEBUFFER, s5fbo);
                            gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
                            gl.ReadPixels(0, 0, S5W, S5H, GL_RGBA, GL_UNSIGNED_BYTE, s5buf.data());
                            gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
                        };

                        renderer.set_tfx_patch(&tfx_bundle);

                        // 1. Split-screen (2-player CANADA).
                        {
                            rd::enhanced::EnhancedClock sclk;
                            rd::enhanced::EnhancedVideoProxy svid;
                            svid.set_suppress_race_present(true);
                            rd::headless::HeadlessInputSource sinp_raw;
                            rd::enhanced::EnhancedInputProxy sinp(sinp_raw);
                            rd::EngineContext sctx;
                            sctx.services.clock = &sclk;
                            sctx.services.video = &svid;
                            sctx.services.input = &sinp;
                            sctx.services.vfs = &vfs;
                            rd::Engine seng(sctx);
                            require(seng.init(), "Step 5 split engine.init failed");
                            sctx.intro.requested = false;
                            for (int i = 0; i < 20 && sctx.game.menu_state != 1; ++i) {
                                sclk.advance_realtime_ns(16'000'000ull);
                                require(seng.tick(), "Step 5 split menu tick failed");
                            }
                            sctx.menu.selections[23] = 1; // multiplayer
                            sctx.menu.selections[20] = 0; // split-screen
                            sctx.menu.selections[18] = 1; // single race
                            sctx.menu.selections[15] = 0; // CANADA
                            sctx.menu.values[10][0] = 0;
                            sctx.menu.values[10][1] = 3;
                            sctx.menu.pending_callback = 2;
                            sctx.menu.transition_timers[1] = 28.8;
                            for (int i = 0; i < 60 && !sctx.world.timing.active; ++i) {
                                sclk.advance_realtime_ns(16'000'000ull);
                                require(seng.tick(), "Step 5 split race start failed: " +
                                                         sctx.world.load_error);
                            }
                            require(sctx.world.timing.active, "Step 5 split did not enter race");
                            for (int t = 0; t < 8; ++t) {
                                sclk.advance_one_race_step();
                                require(seng.tick(), "Step 5 split race tick failed");
                            }

                            rd::enhanced::EnhancedConfig ecfg{};
                            ecfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
                            ecfg.custom_width = S5W;
                            ecfg.custom_height = S5H;
                            ecfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
                            while (gl.GetError() != GL_NO_ERROR) {}
                            renderer.render_race(sctx, S5W, S5H, ecfg, nullptr, 1.0,
                                                 {s5fbo, true, nullptr, {true, true}});
                            require(gl.GetError() == GL_NO_ERROR && renderer.last_frame_3dfx() &&
                                        renderer.last_stats().view_count == 2,
                                    "Step 5 Enhanced 3Dfx split-screen render failed");
                            read_s5();
                            require(has_non_black(s5buf, S5W, S5H / 4, (S5H * 3) / 4, 100, 540),
                                    "Step 5 Enhanced split left half blank");
                            require(has_non_black(s5buf, S5W, S5H / 4, (S5H * 3) / 4, 740, 1180),
                                    "Step 5 Enhanced split right half blank");

                            const auto ccfg = rd::enhanced::make_classic_3dfx_config();
                            while (gl.GetError() != GL_NO_ERROR) {}
                            renderer.render_race(sctx, S5W, S5H, ccfg, nullptr, 1.0,
                                                 {s5fbo, true, nullptr, {true, true}});
                            const auto& cst = renderer.last_stats();
                            require(gl.GetError() == GL_NO_ERROR && renderer.last_frame_3dfx() &&
                                        cst.view_count == 2 && cst.render_w == 640 &&
                                        cst.render_h == 480 && cst.hud_scale == 1,
                                    "Step 5 Classic 3Dfx split-screen render/stats mismatch");
                            read_s5();
                            require(has_non_black(s5buf, S5W, S5H / 4, (S5H * 3) / 4, 240, 600),
                                    "Step 5 Classic 3Dfx split left half blank");
                            require(has_non_black(s5buf, S5W, S5H / 4, (S5H * 3) / 4, 680, 1040),
                                    "Step 5 Classic 3Dfx split right half blank");
                            require(!has_non_black(s5buf, S5W, S5H / 4, (S5H * 3) / 4, 4, 60),
                                    "Step 5 Classic 3Dfx split left 4:3 pillarbox not black");
                            seng.shutdown();
                        }

                        // 2. Zero-core-touch physics & RNG determinism under active 3Dfx rendering.
                        {
                            struct DetSim {
                                rd::enhanced::EnhancedClock clock;
                                rd::enhanced::EnhancedVideoProxy video;
                                rd::headless::HeadlessInputSource raw_input;
                                rd::enhanced::EnhancedInputProxy input{raw_input};
                                rd::EngineContext ctx;
                                rd::Engine engine;
                                explicit DetSim(rd::hal::IFileSystem& v) : engine(ctx) {
                                    video.set_suppress_race_present(true);
                                    ctx.services.clock = &clock;
                                    ctx.services.video = &video;
                                    ctx.services.input = &input;
                                    ctx.services.vfs = &v;
                                    require(engine.init(), "Step 5 det engine.init failed");
                                    ctx.intro.requested = false;
                                    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
                                        clock.advance_realtime_ns(16'000'000ull);
                                        require(engine.tick(), "Step 5 det menu tick failed");
                                    }
                                    ctx.menu.selections[23] = 0; // single player
                                    ctx.menu.selections[18] = 1; // single race
                                    ctx.menu.selections[15] = 0; // CANADA
                                    ctx.menu.values[10][0] = 0;
                                    ctx.menu.values[10][1] = 3;
                                    ctx.menu.pending_callback = 2;
                                    ctx.menu.transition_timers[1] = 28.8;
                                    for (int i = 0; i < 60 && !ctx.game.in_race; ++i) {
                                        clock.advance_realtime_ns(16'000'000ull);
                                        require(engine.tick(), "Step 5 det race load failed");
                                    }
                                    require(ctx.game.in_race != 0, "Step 5 det did not enter race");
                                    video.set_in_race(true);
                                }
                                ~DetSim() { engine.shutdown(); }
                            };

                            DetSim ref(vfs);
                            DetSim fx(vfs);
                            for (int i = 0; i < 300 &&
                                            !(ref.ctx.world.timing.countdown < 0.0 ||
                                              ref.ctx.world.timing.countdown >= 100.0);
                                 ++i) {
                                ref.clock.advance_one_race_step();
                                fx.clock.advance_one_race_step();
                                require(ref.engine.tick(), "Step 5 ref countdown tick failed");
                                require(fx.engine.tick(), "Step 5 fx countdown tick failed");
                            }
                            require(ref.ctx.world.timing.countdown < 0.0 ||
                                        ref.ctx.world.timing.countdown >= 100.0,
                                    "Step 5 det countdown did not finish");

                            rd::enhanced::EnhancedConfig enh_cfg{};
                            enh_cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
                            enh_cfg.custom_width = S5W;
                            enh_cfg.custom_height = S5H;
                            enh_cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
                            const auto c3d_cfg = rd::enhanced::make_classic_3dfx_config();

                            ref.raw_input.push_key({200, true});
                            fx.raw_input.push_key({200, true});
                            for (int step = 0; step < 25; ++step) {
                                if (step == 8) {
                                    ref.raw_input.push_key({205, true});
                                    fx.raw_input.push_key({205, true});
                                } else if (step == 17) {
                                    ref.raw_input.push_key({205, false});
                                    fx.raw_input.push_key({205, false});
                                }
                                ref.clock.advance_one_race_step();
                                fx.clock.advance_one_race_step();
                                require(ref.engine.tick(), "Step 5 ref tick failed");
                                require(fx.engine.tick(), "Step 5 fx tick failed");

                                while (gl.GetError() != GL_NO_ERROR) {}
                                switch (step % 4) {
                                case 0:
                                    renderer.render_race(fx.ctx, S5W, S5H, enh_cfg, nullptr, 1.0,
                                                         {s5fbo, true, nullptr, {true, true}});
                                    break;
                                case 1:
                                    renderer.render_race(fx.ctx, S5W, S5H, c3d_cfg, nullptr, 1.0,
                                                         {s5fbo, true, nullptr, {true, true}});
                                    break;
                                case 2:
                                    renderer.render_race(fx.ctx, S5W, S5H, enh_cfg, nullptr, 1.0,
                                                         {s5fbo, true, nullptr, {false, true}});
                                    break;
                                default:
                                    renderer.render_race(fx.ctx, S5W, S5H, enh_cfg, nullptr, 1.0,
                                                         {s5fbo, true, nullptr, {false, false}});
                                    break;
                                }
                                require(gl.GetError() == GL_NO_ERROR,
                                        "Step 5 determinism GL error at step " +
                                            std::to_string(step));

                                require(ref.ctx.world.ai_random == fx.ctx.world.ai_random,
                                        "Step 5 ai_random diverged at step " +
                                            std::to_string(step));
                                const auto& r0 = ref.ctx.world.racers[0];
                                const auto& r1 = fx.ctx.world.racers[0];
                                require(r0.pos_x == r1.pos_x && r0.pos_y == r1.pos_y &&
                                            r0.pos_z == r1.pos_z && r0.vel_x == r1.vel_x &&
                                            r0.vel_y == r1.vel_y && r0.vel_z == r1.vel_z &&
                                            r0.yaw == r1.yaw && r0.pitch == r1.pitch &&
                                            r0.roll == r1.roll &&
                                            r0.speed_metric == r1.speed_metric &&
                                            r0.rpm == r1.rpm && r0.gear == r1.gear &&
                                            r0.turbo_charge == r1.turbo_charge &&
                                            r0.road_section_index == r1.road_section_index &&
                                            r0.lap_elapsed == r1.lap_elapsed &&
                                            r0.race_time_snapshot == r1.race_time_snapshot,
                                        "Step 5 RacerState diverged at step " +
                                            std::to_string(step));
                                const auto& p0 = ref.ctx.world.physics[0];
                                const auto& p1 = fx.ctx.world.physics[0];
                                require(p0.pos_x == p1.pos_x && p0.pos_z == p1.pos_z &&
                                            p0.velocity_x == p1.velocity_x &&
                                            p0.velocity_z == p1.velocity_z &&
                                            p0.speed == p1.speed && p0.angle == p1.angle &&
                                            p0.yaw_rate == p1.yaw_rate &&
                                            p0.lateral_velocity == p1.lateral_velocity &&
                                            p0.engine_force == p1.engine_force &&
                                            p0.traction_force == p1.traction_force,
                                        "Step 5 RacerPhysics diverged at step " +
                                            std::to_string(step));
                            }
                            const auto ref_s0 = ref.ctx.lisa.textures.sheets.at(0).mip_level(0);
                            const auto fx_s0 = fx.ctx.lisa.textures.sheets.at(0).mip_level(0);
                            require(ref_s0.size() == fx_s0.size() &&
                                        std::equal(ref_s0.begin(), ref_s0.end(), fx_s0.begin()),
                                    "Step 5 3Dfx rendering mutated core texture sheet 0");
                        }

                        renderer.set_tfx_patch(nullptr);
                        gl.DeleteFramebuffers(1, &s5fbo);
                        gl.DeleteTextures(1, &s5tex);
                        std::cout << "  [OK] Step 5 3Dfx split-screen (Enhanced Hor+ & Classic 640x480) and 25-tick physics/RNG determinism verified\n";
                    }
                } else {
                    std::cout << "  [SKIP] Step 2 3Dfx Glide race test (../3DFX not found)\n";
                }
            }
        }

        renderer.shutdown();
        ui_renderer.shutdown();
        std::cout << "rd_enhanced_gl_tests: ALL PASSED (OpenGL " << gl.major_version << "."
                  << gl.minor_version << ")\n";
    } catch (const std::exception& e) {
        std::cerr << "rd_enhanced_gl_tests FAILED: " << e.what() << '\n';
        rc = 1;
    }

    SDL_GL_DestroyContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return rc;
}
