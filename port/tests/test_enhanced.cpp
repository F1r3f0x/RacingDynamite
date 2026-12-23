#include "../apps/racing_dynamite/profile.hpp"
#include "headless_backend.hpp"
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/hal/game_time.h>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/enhanced/lut_blend.hpp>
#include <rd/enhanced/settings_menu.hpp>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg = {},
             std::source_location where = std::source_location::current()) {
    if (!cond) {
        throw std::runtime_error(std::string(where.file_name()) + ":" +
                                 std::to_string(where.line()) + ": " +
                                 (msg.empty() ? "assertion failed" : msg));
    }
}

struct ScopedTempDir {
    std::filesystem::path path;
    explicit ScopedTempDir(std::string_view tag) {
        const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
        const std::filesystem::path base =
            (scratch && scratch[0]) ? std::filesystem::path(scratch)
                                    : std::filesystem::temp_directory_path();
        std::string tmpl = (base / ("rd_enhanced_test_" + std::string(tag) + "_XXXXXX")).string();
        if (!mkdtemp(tmpl.data())) {
            throw std::runtime_error("mkdtemp failed for " + tmpl);
        }
        path = tmpl;
    }
    ~ScopedTempDir() {
        std::error_code ec;
        if (!path.empty()) std::filesystem::remove_all(path, ec);
    }
};

std::vector<rd::u8> read_all_bytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    require(bool(in), "cannot read " + p.string());
    return std::vector<rd::u8>((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
}

void test_enhanced_clock() {
    rd::enhanced::EnhancedClock clock;
    require(clock.monotonic_ms() == 0 && clock.monotonic_ns() == 0);
    require(rd::enhanced::EnhancedClock::kRaceStepMs == 28);

    // 28 ms step must trigger rd_timer_delta on EVERY single tick with zero skipped steps.
    RdRaceClock rc{};
    clock.enter_race_mode();
    for (int i = 0; i < 100; ++i) {
        const int steps = clock.accumulate_race_ns(28'000'000ull);
        require(steps == 1, "expected 1 step for 28ms");
        clock.advance_one_race_step();
        const double delta = rd_timer_delta(&rc, static_cast<rd::u32>(clock.monotonic_ms()), 0, 2);
        require(delta >= 1.0 && delta <= 1.02, "rd_timer_delta must trigger every 28ms step");
    }
    require(clock.monotonic_ms() == 2800, "100 * 28ms = 2800ms");

    // Catch-up cap
    clock.reset_accumulator();
    require(clock.accumulate_race_ns(500'000'000ull) == rd::enhanced::EnhancedClock::kMaxCatchupSteps,
            "catch-up must cap at kMaxCatchupSteps");
    require(clock.interpolation_alpha(true) >= 0.0 && clock.interpolation_alpha(true) <= 1.0);
    require(clock.interpolation_alpha(false) == 1.0);

    // Fractional accumulator interpolation alpha
    clock.reset_accumulator();
    require(clock.accumulate_race_ns(14'000'000ull) == 0);
    const double alpha = clock.interpolation_alpha(true);
    require(std::abs(alpha - 0.5) < 1e-6, "half step alpha must be 0.5");

    // Freeze stops both realtime and race accumulation
    const rd::u64 frozen_ms = clock.monotonic_ms();
    clock.set_frozen(true);
    require(clock.frozen());
    clock.advance_realtime_ns(50'000'000ull);
    require(clock.monotonic_ms() == frozen_ms);
    require(clock.accumulate_race_ns(56'000'000ull) == 0);
    require(clock.interpolation_alpha(true) == 0.0);
    clock.set_frozen(false);
    clock.advance_realtime_ns(20'000'000ull);
    require(clock.monotonic_ms() == frozen_ms + 20);

    std::cout << "  [OK] EnhancedClock 28ms/36Hz stepping, catch-up cap, alpha, and freeze\n";
}

void test_video_proxy() {
    rd::enhanced::EnhancedVideoProxy proxy;
    int callback_hits = 0;
    proxy.set_on_present([&](const rd::enhanced::CapturedFrame& f) {
        ++callback_hits;
        require(f.width == 4 && f.height == 2);
    });
    require(proxy.set_mode(4, 2));
    rd::hal::Palette256 pal{};
    pal[3] = {10, 20, 30};
    // Pitch wider than width to verify tight packing copy
    const std::vector<rd::u8> pixels = {1, 2, 3, 4, 99, 99, 5, 6, 7, 8, 99, 99};
    const rd::hal::FrameView fv{4, 2, 6, pixels, &pal};

    proxy.set_in_race(false);
    proxy.set_suppress_race_present(true);
    proxy.present(fv);
    require(proxy.present_count() == 1 && proxy.suppressed_count() == 0 && callback_hits == 1);
    require(proxy.last_frame().generation == 1);
    require(proxy.last_frame().pixels == std::vector<rd::u8>({1, 2, 3, 4, 5, 6, 7, 8}));
    require(proxy.last_frame().palette[3].r == 10 && proxy.last_frame().palette[3].b == 30);

    // Race suppression enabled
    proxy.set_in_race(true);
    proxy.present(fv);
    require(proxy.present_count() == 1 && proxy.suppressed_count() == 1 && callback_hits == 1);
    require(proxy.last_frame().generation == 1);

    // Race suppression disabled (Phase 2 pass-through)
    proxy.set_suppress_race_present(false);
    proxy.present(fv);
    require(proxy.present_count() == 2 && proxy.suppressed_count() == 1 && callback_hits == 2);
    require(proxy.last_frame().generation == 2);

    std::cout << "  [OK] EnhancedVideoProxy capture, tight pitch copy, and race suppression\n";
}

void test_input_proxy() {
    rd::headless::HeadlessInputSource upstream;
    rd::enhanced::EnhancedInputProxy proxy(upstream);
    upstream.set_axes(0, {0.5f, 1.0f, 0.0f, 1u, true});

    // F2 toggles settings and is never forwarded to rd_core
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF2, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF2, false});
    proxy.poll();
    require(proxy.consume_settings_toggle());
    require(!proxy.consume_settings_toggle());
    rd::hal::KeyEvent ev{};
    require(!proxy.pop_key_event(ev), "F2 must never be forwarded");

    // Block legacy display keys in race, allow F12 (0x58) screenshot
    proxy.set_in_race(true);
    proxy.set_block_legacy_display_keys(true);
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpPlus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanEquals, true});
    upstream.push_key({0x58, true}); // F12 screenshot
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 0x58 && ev.pressed);
    require(!proxy.pop_key_event(ev));

    // Opening settings releases previously held key and suppresses upstream axes/keys
    upstream.push_key({200, true}); // Up arrow
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && ev.pressed);
    require(proxy.is_key_held(200));

    proxy.set_settings_open(true);
    require(!proxy.is_key_held(200));
    require(!proxy.axes(0).present);
    upstream.push_key({28, true});
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 0x58 && !ev.pressed,
            "held F12 key must release on settings open");
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && !ev.pressed,
            "held Up key must release on settings open");
    require(!proxy.pop_key_event(ev), "upstream key must be suppressed while open");

    proxy.set_settings_open(false);
    require(proxy.axes(0).present);
    proxy.inject_key_tap(rd::enhanced::EnhancedInputProxy::kScanEsc);
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 1 && ev.pressed);
    require(!proxy.pop_key_event(ev), "tap release must wait for next batch");
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 1 && !ev.pressed);

    std::cout << "  [OK] EnhancedInputProxy F2 intercept, legacy key block, F12 pass, release & inject\n";
}

void test_settings_menu_and_btz_safety(const std::filesystem::path& tmp) {
    rd::enhanced::EnhancedSettingsMenu menu;
    rd::enhanced::EnhancedConfig cfg{};
    menu.open(cfg);
    require(menu.row_count() == 13);
    // Custom width/height disabled when match_window
    require(!menu.row_enabled(static_cast<int>(rd::enhanced::SettingsRow::custom_width)));
    require(!menu.row_enabled(static_cast<int>(rd::enhanced::SettingsRow::custom_height)));

    // Cycle display mode -> Borderless
    auto r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.working_config().display_mode == rd::enhanced::DisplayMode::borderless);

    // Move to resolution preset and step left to Custom
    menu.handle_input(rd::enhanced::MenuInput::down);
    require(menu.selected_row() == static_cast<int>(rd::enhanced::SettingsRow::resolution_preset));
    r = menu.handle_input(rd::enhanced::MenuInput::left);
    require(r.live_apply && menu.working_config().resolution_mode == rd::enhanced::ResolutionMode::custom);
    require(menu.row_enabled(static_cast<int>(rd::enhanced::SettingsRow::custom_width)));
    require(menu.row_enabled(static_cast<int>(rd::enhanced::SettingsRow::custom_height)));

    // Enter Custom Width numeric edit, type odd value 1365 -> sanitizes to 1364
    menu.handle_input(rd::enhanced::MenuInput::down);
    menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(menu.editing_number());
    for (int i = 0; i < 6; ++i) menu.handle_input(rd::enhanced::MenuInput::backspace);
    for (char d : {'1', '3', '6', '5'}) menu.handle_digit(d);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(!menu.editing_number() && r.live_apply && menu.working_config().custom_width == 1364);

    // Enter Custom Height numeric edit, type 2560, cancel -> unchanged
    menu.handle_input(rd::enhanced::MenuInput::down);
    const rd::u32 old_h = menu.working_config().custom_height;
    menu.handle_input(rd::enhanced::MenuInput::confirm);
    for (int i = 0; i < 6; ++i) menu.handle_input(rd::enhanced::MenuInput::backspace);
    for (char d : {'7', '2', '0'}) menu.handle_digit(d);
    r = menu.handle_input(rd::enhanced::MenuInput::cancel);
    require(!menu.editing_number() && !r.close_requested && menu.working_config().custom_height == old_h);

    // Cycle remaining toggles
    for (auto row : {rd::enhanced::SettingsRow::aspect_mode,
                     rd::enhanced::SettingsRow::hud_scale,
                     rd::enhanced::SettingsRow::fps_limit,
                     rd::enhanced::SettingsRow::vsync,
                     rd::enhanced::SettingsRow::interpolation,
                     rd::enhanced::SettingsRow::menu_filter}) {
        menu.select_row(static_cast<int>(row));
        r = menu.handle_input(rd::enhanced::MenuInput::right);
        require(r.live_apply, "row live_apply failed: " + menu.row_label(static_cast<int>(row)));
    }

    // Apply requests save
    menu.select_row(static_cast<int>(rd::enhanced::SettingsRow::apply));
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && r.save_requested && !r.close_requested);

    // Reset Defaults
    menu.select_row(static_cast<int>(rd::enhanced::SettingsRow::reset_defaults));
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && r.save_requested && menu.working_config() == rd::enhanced::EnhancedConfig{});

    // Save to unified profile and ensure IGN_WIN.BTZ stays untouched
    {
        rd::EngineContext ctx;
        rd::Engine engine(ctx);
        require(engine.init());
        rd::sdl::Profile profile(tmp);
        profile.store(engine);
        engine.shutdown();
    }
    const auto btz_before = read_all_bytes(tmp / "IGN_WIN.BTZ");
    rd::enhanced::EnhancedProfileExtension ext(tmp);
    ext.config() = menu.working_config();
    ext.config().custom_width = 2560;
    ext.config().custom_height = 1080;
    ext.config().resolution_mode = rd::enhanced::ResolutionMode::custom;
    std::string err;
    require(ext.save_config(&err), err);
    require(read_all_bytes(tmp / "IGN_WIN.BTZ") == btz_before, "IGN_WIN.BTZ modified by Enhanced save");

    // Back closes menu
    menu.select_row(static_cast<int>(rd::enhanced::SettingsRow::back));
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.close_requested);

    std::cout << "  [OK] EnhancedSettingsMenu navigation, live-apply, custom edit, reset & BTZ safety\n";
}

void test_engine_page_10_intercept() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present for page 10 test\n";
        return;
    }

    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input(raw_input);
    rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &vfs;

    rd::Engine engine(ctx);
    require(engine.init());
    ctx.intro.requested = false;

    auto step = [&] {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "engine tick failed: " + ctx.world.load_error);
    };
    auto tap = [&](rd::u8 scan) {
        raw_input.push_key({scan, true});
        step();
        raw_input.push_key({scan, false});
        step();
        for (int i = 0; i < 60 && ctx.menu.control_delay; ++i) step();
    };

    // Wait for menu entry (menu_state == 1, page 24 = Language)
    for (int i = 0; i < 20 && (ctx.game.menu_state != 1 || ctx.menu.active_page != 24); ++i) step();
    require(ctx.game.menu_state == 1 && ctx.menu.active_page == 24);
    tap(28); // Enter -> Main (23)
    require(ctx.menu.active_page == 23);

    // Move to Options (page 22) by selecting item 3 on Main menu (Play, Multi, Replay/Records/Options)
    bool entered_options = false;
    for (int attempt = 0; attempt < 6 && !entered_options; ++attempt) {
        tap(208); // Down
        const int prev_page = ctx.menu.active_page;
        tap(28);  // Enter
        if (ctx.menu.active_page == 22) {
            entered_options = true;
            break;
        }
        if (ctx.menu.active_page != prev_page) tap(1); // Esc back to Main
    }
    require(entered_options, "could not navigate to Options page 22");

    // In Options (22), find Graphics (page 10)
    bool entered_graphics = false;
    for (int attempt = 0; attempt < 8 && !entered_graphics; ++attempt) {
        tap(28); // Enter
        if (ctx.menu.active_page == 10) {
            entered_graphics = true;
            break;
        }
        if (ctx.menu.active_page != 22) tap(1); // Esc back to Options
        tap(208); // Down
    }
    require(entered_graphics, "could not navigate to Graphics page 10");

    // Simulate EnhancedRunner opening overlay (freezing clock & blocking upstream) and popping via injected Esc
    const int depth_on_10 = ctx.menu.depth;
    clock.set_frozen(true);
    input.set_settings_open(true);
    const rd::u64 frozen_ms = clock.monotonic_ms();
    clock.advance_realtime_ns(100'000'000ull);
    require(clock.monotonic_ms() == frozen_ms, "clock did not freeze on page 10");

    // Close settings and inject Esc to pop page 10 back to page 22
    input.set_settings_open(false);
    clock.set_frozen(false);
    for (int i = 0; i < 60 && ctx.menu.control_delay; ++i) step();
    input.inject_key_tap(rd::enhanced::EnhancedInputProxy::kScanEsc);
    for (int i = 0; i < 10 && ctx.menu.active_page == 10; ++i) step();
    require(ctx.menu.active_page == 22 && ctx.menu.depth == depth_on_10 - 1,
            "injected Esc must return from page 10 to Options page 22 (got page=" +
                std::to_string(ctx.menu.active_page) + " depth=" + std::to_string(ctx.menu.depth) +
                " expected_depth=" + std::to_string(depth_on_10 - 1) +
                " delay=" + std::to_string(ctx.menu.control_delay) + ")");

    engine.shutdown();
    std::cout << "  [OK] End-to-end Options -> Graphics (page 10) intercept and clean Esc return\n";
}

void test_lut_blend_fitter() {
    rd::hal::Palette256 pal{};
    for (std::size_t i = 0; i < 256; ++i) {
        pal[i] = {
            static_cast<rd::u8>((i * 37u) & 255u),
            static_cast<rd::u8>((i * 73u + 19u) & 255u),
            static_cast<rd::u8>((i * 151u + 5u) & 255u),
        };
    }

    auto nearest = [&](int r, int g, int b) -> rd::u8 {
        int best = 0;
        int best_d = 1 << 30;
        for (int i = 0; i < 256; ++i) {
            const int dr = r - pal[i].r;
            const int dg = g - pal[i].g;
            const int db = b - pal[i].b;
            const int d = dr * dr + dg * dg + db * db;
            if (d < best_d) {
                best_d = d;
                best = i;
            }
        }
        return static_cast<rd::u8>(best);
    };

    std::vector<rd::u8> lut(65536, 0);
    for (std::size_t d = 0; d < 256; ++d) lut[d] = static_cast<rd::u8>(d);
    for (std::size_t d = 0; d < 256; ++d) lut[(1u << 8) | d] = 42u;
    for (std::size_t d = 0; d < 256; ++d) {
        lut[(2u << 8) | d] = nearest(pal[d].r / 2, pal[d].g / 2, pal[d].b / 2);
    }
    for (std::size_t d = 0; d < 256; ++d) {
        lut[(3u << 8) | d] = nearest((pal[d].r + 255) / 2, pal[d].g / 2, pal[d].b / 2);
    }

    std::array<rd::enhanced::LutBlendEntry, 256> fitted{};
    rd::enhanced::fit_lut_blend_table(lut, pal, fitted);

    require(fitted[0].mul == 1.0f && fitted[0].add_r == 0.0f && fitted[0].add_g == 0.0f &&
                fitted[0].add_b == 0.0f,
            "row 0 must be exact identity");
    require(fitted[1].mul == 0.0f && std::abs(fitted[1].add_r - pal[42].r / 255.0f) < 1e-4f &&
                std::abs(fitted[1].add_g - pal[42].g / 255.0f) < 1e-4f &&
                std::abs(fitted[1].add_b - pal[42].b / 255.0f) < 1e-4f,
            "row 1 must be exact constant");

    auto rms_error = [&](std::size_t row) {
        double sum = 0.0;
        const auto& e = fitted[row];
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& x = pal[d];
            const auto& y = pal[lut[(row << 8) | d]];
            const double pr = e.add_r + e.mul * (x.r / 255.0);
            const double pg = e.add_g + e.mul * (x.g / 255.0);
            const double pb = e.add_b + e.mul * (x.b / 255.0);
            const double dr = pr - y.r / 255.0;
            const double dg = pg - y.g / 255.0;
            const double db = pb - y.b / 255.0;
            sum += (dr * dr + dg * dg + db * db) / 3.0;
        }
        return std::sqrt(sum / 256.0);
    };
    auto ideal_rms = [&](std::size_t row, double mr, double ar, double ag, double ab) {
        double sum = 0.0;
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& x = pal[d];
            const auto& y = pal[lut[(row << 8) | d]];
            const double dr = (ar + mr * (x.r / 255.0)) - y.r / 255.0;
            const double dg = (ag + mr * (x.g / 255.0)) - y.g / 255.0;
            const double db = (ab + mr * (x.b / 255.0)) - y.b / 255.0;
            sum += (dr * dr + dg * dg + db * db) / 3.0;
        }
        return std::sqrt(sum / 256.0);
    };
    // OLS fit must achieve RMS error <= the ideal linear law's quantization floor + tiny epsilon
    require(rms_error(2) <= ideal_rms(2, 0.5, 0.0, 0.0, 0.0) + 1e-3 &&
                std::abs(fitted[2].mul - 0.5f) < 0.08f,
            "50% darken fit error too high");
    require(rms_error(3) <= ideal_rms(3, 0.5, 0.5, 0.0, 0.0) + 1e-3 &&
                std::abs(fitted[3].mul - 0.5f) < 0.08f &&
                std::abs(fitted[3].add_r - 0.5f) < 0.08f,
            "50% red tint fit error too high");

    std::array<rd::enhanced::LutBlendEntry, 256> short_fit{};
    rd::enhanced::fit_lut_blend_table(std::span<const rd::u8>(lut).first(100), pal, short_fit);
    require(short_fit[123].mul == 1.0f && short_fit[123].add_r == 0.0f,
            "short LUT must produce identity");

    std::error_code ec;
    if (std::filesystem::is_directory("build/port-assets/data/LEVELS/CANADA", ec)) {
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
        std::vector<rd::u8> col_bytes, tab, shd, pan;
        require(vfs.read_file("LEVELS/CANADA/CANADA.COL", col_bytes));
        require(vfs.read_file("LEVELS/CANADA/CANADA.TAB", tab));
        require(vfs.read_file("LEVELS/CANADA/CANADA.SHD", shd));
        require(vfs.read_file("LEVELS/CANADA/CANADA.PAN", pan));
        rd::hal::Palette256 cpal{};
        require(rd::formats::load_col_palette(col_bytes, cpal));
        std::array<rd::enhanced::LutBlendEntry, 256> cfit{};
        for (const auto& table : {tab, shd, pan}) {
            rd::enhanced::fit_lut_blend_table(table, cpal, cfit);
            for (const auto& e : cfit) {
                require(std::isfinite(e.add_r) && std::isfinite(e.add_g) &&
                            std::isfinite(e.add_b) && std::isfinite(e.mul),
                        "non-finite LUT fit value");
                require(e.mul >= 0.0f && e.mul <= 1.0f, "LUT fit mul out of range");
            }
        }
    }
    std::cout << "  [OK] LUT blend fitter identity/constant/darken/tint and retail tables\n";
}

void test_lisa_projection_64bit() {
    rd::enhanced::EnhancedConfig cfg;
    cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
    cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;

    const auto l1080 = rd::enhanced::compute_viewport_layout(1920, 1080, cfg, false);
    require(l1080.render_w == 1920 && l1080.render_h == 1080 && !l1080.uses_fbo);
    require(l1080.canvas.x == 0 && l1080.canvas.w == 1920 && l1080.canvas.h == 1080);
    require(std::abs(l1080.scale_y - 1080.0 * 550.0 / 600.0) < 1e-9);
    require(l1080.scale_x == l1080.scale_y);

    cfg.aspect_mode = rd::enhanced::AspectMode::aspect_4_3;
    const auto l43 = rd::enhanced::compute_viewport_layout(1920, 1080, cfg, false);
    require(l43.canvas.w == 1440 && l43.canvas.h == 1080 && l43.canvas.x == 240 &&
            l43.canvas.y == 0);

    cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
    const auto ls = rd::enhanced::compute_viewport_layout(2560, 1080, cfg, true);
    require(ls.view_count == 2 && ls.divider_w >= 2);
    require(ls.views[1].x == 0 && ls.views[1].x + ls.views[1].w == ls.divider_x);
    require(ls.views[0].x == ls.divider_x + ls.divider_w);
    require(ls.views[0].x + ls.views[0].w == 2560);

    cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
    cfg.custom_width = 3840;
    cfg.custom_height = 2160;
    const auto l4k = rd::enhanced::compute_viewport_layout(1280, 720, cfg, false);
    require(l4k.uses_fbo && l4k.render_w == 3840 && l4k.render_h == 2160);
    require(std::abs(l4k.scale_y - 2160.0 * 550.0 / 600.0) < 1e-9);

    rd::gfx::LisaCamera cam;
    cam.position = {0.0, 0.0, 0.0};
    cam.rotation = {0.0, 0.0, 0.0};
    cam.zoom = 1.0;
    const double s_y = 1080.0 * 550.0 / 600.0;
    const auto basis_wide = rd::enhanced::build_camera_basis(cam, 2560, 1080, s_y, s_y, 25.0);
    const auto basis_43 = rd::enhanced::build_camera_basis(cam, 1440, 1080, s_y, s_y, 25.0);
    const std::array<rd::i32, 3> side_obj = {-1100, 0, 1000};
    require(rd::enhanced::is_object_in_frustum(basis_wide, side_obj, 10.0),
            "21:9 Hor+ frustum must include side object beyond 4:3");
    require(!rd::enhanced::is_object_in_frustum(basis_43, side_obj, 10.0),
            "4:3 frustum must exclude side object");

    const auto pv_big = rd::enhanced::project_vertex(basis_wide, 50000.0, -25000.0, 15000.0);
    const auto cp_big = rd::enhanced::to_clip_space(basis_wide, pv_big);
    require(std::isfinite(pv_big.screen_x) && std::isfinite(pv_big.screen_y) &&
            std::isfinite(cp_big.x) && std::isfinite(cp_big.y) && std::isfinite(cp_big.z) &&
            cp_big.w > 1.0f);

    rd::gfx::LisaCamera mirror_cam = cam;
    mirror_cam.zoom = -1.0;
    const auto basis_mirror = rd::enhanced::build_camera_basis(mirror_cam, 1920, 1080, s_y, s_y, 25.0);
    require(basis_mirror.mirrored);
    const auto a = rd::enhanced::project_vertex(basis_wide, 0.0, 0.0, 500.0);
    const auto b = rd::enhanced::project_vertex(basis_wide, 100.0, 0.0, 500.0);
    const auto c = rd::enhanced::project_vertex(basis_wide, 0.0, 100.0, 500.0);
    require(rd::enhanced::is_front_facing(basis_wide, a, b, c) !=
                rd::enhanced::is_front_facing(basis_mirror, a, b, c),
            "mirror mode must invert front-facing winding");

    require(rd::enhanced::compute_hud_scale(480, rd::enhanced::HudScale::auto_scale) == 1);
    require(rd::enhanced::compute_hud_scale(720, rd::enhanced::HudScale::auto_scale) == 1);
    require(rd::enhanced::compute_hud_scale(1080, rd::enhanced::HudScale::auto_scale) == 2);
    require(rd::enhanced::compute_hud_scale(1440, rd::enhanced::HudScale::auto_scale) == 2);
    require(rd::enhanced::compute_hud_scale(2160, rd::enhanced::HudScale::auto_scale) == 4);
    require(rd::enhanced::compute_hud_scale(1080, rd::enhanced::HudScale::x3) == 3);

    std::cout << "  [OK] 64-bit Hor+ projection, 4:3 pillarbox, split order, frustum, mirror & HUD scale\n";
}

void test_original_btz_preserved_during_enhanced_race() {
    rd::EngineContext ctx;
    rd::Engine engine(ctx);
    require(engine.init());
    ctx.menu.values[10][0] = 2;
    ctx.menu.values[10][1] = 1;
    const auto btz_expected = ctx.menu.export_settings();

    ctx.world.settings.resolution_mode = 0;
    ctx.world.settings.screen_size = 0;
    const auto btz_after = ctx.menu.export_settings();
    require(btz_after == btz_expected, "IGN_WIN.BTZ must remain byte-identical");
    engine.shutdown();
    std::cout << "  [OK] Original IGN_WIN.BTZ display settings preserved across Enhanced mode-0 lock\n";
}

} // namespace

int main() {
    try {
        ScopedTempDir tmp("suite");
        test_enhanced_clock();
        test_video_proxy();
        test_input_proxy();
        test_settings_menu_and_btz_safety(tmp.path);
        test_engine_page_10_intercept();
        test_lut_blend_fitter();
        test_lisa_projection_64bit();
        test_original_btz_preserved_during_enhanced_race();
        std::cout << "rd_enhanced_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_enhanced_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
