#include "../apps/racing_dynamite/profile.hpp"
#include "headless_backend.hpp"
#include <rd/core/engine.hpp>
#include <rd/core/hal/game_time.h>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/enhanced_save.hpp>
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

} // namespace

int main() {
    try {
        ScopedTempDir tmp("suite");
        test_enhanced_clock();
        test_video_proxy();
        test_input_proxy();
        test_settings_menu_and_btz_safety(tmp.path);
        test_engine_page_10_intercept();
        std::cout << "rd_enhanced_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_enhanced_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
