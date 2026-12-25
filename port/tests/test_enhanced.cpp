#include "../apps/racing_dynamite/profile.hpp"
#include "headless_backend.hpp"
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/hal/game_time.h>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_in_game_menu.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/enhanced/free_camera.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/enhanced/lut_blend.hpp>
#include <rd/enhanced/network_dialog.hpp>
#include <rd/enhanced/settings_menu.hpp>
#include <rd/enhanced/track_seam_stitcher.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>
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

    // F1 toggles Original/Enhanced graphics on press edge only and is never forwarded to rd_core
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF1, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF1, true});
    proxy.poll();
    require(proxy.consume_graphics_toggle());
    require(!proxy.consume_graphics_toggle());
    rd::hal::KeyEvent ev{};
    require(!proxy.pop_key_event(ev), "F1 must never be forwarded");
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF1, true});
    proxy.poll();
    require(!proxy.consume_graphics_toggle(), "held F1 must not re-trigger");
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF1, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF1, true});
    proxy.poll();
    require(proxy.consume_graphics_toggle(), "re-pressed F1 must trigger");
    require(!proxy.pop_key_event(ev), "F1 release/press must never be forwarded");

    // F2 settings, F3 perf, F10 free cam, F11 debug, F12 screenshot; none forwarded to rd_core
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF2, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF2, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF3, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF3, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, true});
    proxy.poll();
    require(proxy.consume_settings_toggle());
    require(!proxy.consume_settings_toggle());
    require(proxy.consume_perf_toggle());
    require(!proxy.consume_perf_toggle());
    require(proxy.consume_free_cam_toggle(), "F10 press must trigger free cam toggle");
    require(!proxy.consume_free_cam_toggle(), "F10 consume must clear flag");
    require(proxy.consume_debug_toggle(), "F11 press must trigger debug toggle");
    require(!proxy.consume_debug_toggle(), "F11 consume must clear flag");
    require(proxy.consume_screenshot_request(), "F12 press must trigger screenshot request");
    require(!proxy.consume_screenshot_request(), "F12 consume must clear flag");
    require(!proxy.pop_key_event(ev), "F2/F3/F10/F11/F12 must never be forwarded");
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, true});
    proxy.poll();
    require(!proxy.consume_free_cam_toggle(), "held F10 must not re-trigger");
    require(!proxy.consume_debug_toggle(), "held F11 must not re-trigger");
    require(!proxy.consume_screenshot_request(), "held F12 must not re-trigger");
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF11, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, false});
    proxy.poll();
    require(proxy.consume_free_cam_toggle(), "re-pressed F10 must trigger");
    require(proxy.consume_debug_toggle(), "re-pressed F11 must trigger");
    require(proxy.consume_screenshot_request(), "re-pressed F12 must trigger");
    require(!proxy.pop_key_event(ev), "F10/F11/F12 release/press must never be forwarded");

    // Block legacy display keys in race (Enhanced mode), allow normal key F9 (0x43) pass-through
    proxy.set_in_race(true);
    proxy.set_block_legacy_display_keys(true);
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpPlus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanEquals, true});
    upstream.push_key({0x43, true}); // F9 pass-through
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 0x43 && ev.pressed);
    require(!proxy.pop_key_event(ev));

    // Unblock legacy display keys (Original Graphics mode) forwards them cleanly
    proxy.set_block_legacy_display_keys(false);
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpPlus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanMinus, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanEquals, true});
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == rd::enhanced::EnhancedInputProxy::kScanKpPlus && ev.pressed);
    require(proxy.pop_key_event(ev) && ev.pc_scancode == rd::enhanced::EnhancedInputProxy::kScanKpMinus && ev.pressed);
    require(proxy.pop_key_event(ev) && ev.pc_scancode == rd::enhanced::EnhancedInputProxy::kScanMinus && ev.pressed);
    require(proxy.pop_key_event(ev) && ev.pc_scancode == rd::enhanced::EnhancedInputProxy::kScanEquals && ev.pressed);
    require(!proxy.pop_key_event(ev));
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpPlus, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpMinus, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanMinus, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanEquals, false});
    proxy.poll();
    while (proxy.pop_key_event(ev)) {}
    proxy.set_block_legacy_display_keys(true);
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanKpPlus, true});
    proxy.poll();
    require(!proxy.pop_key_event(ev), "re-blocking legacy display keys must suppress Numpad +");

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
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 0x43 && !ev.pressed,
            "held F9 key must release on settings open");
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && !ev.pressed,
            "held Up key must release on settings open");
    require(!proxy.pop_key_event(ev), "upstream key must be suppressed while open");

    proxy.set_settings_open(false);
    require(proxy.axes(0).present);

    // Free Cam active also releases held driving keys and suppresses axes, while keeping Fn hotkeys alive
    upstream.push_key({200, true});
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && ev.pressed);
    proxy.set_free_cam_active(true);
    require(!proxy.is_key_held(200));
    require(!proxy.axes(0).present);
    upstream.push_key({28, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF10, false});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, true});
    upstream.push_key({rd::enhanced::EnhancedInputProxy::kScanF12, false});
    proxy.poll();
    require(proxy.consume_free_cam_toggle(), "F10 must trigger while free cam active");
    require(proxy.consume_screenshot_request(), "F12 must trigger while free cam active");
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && !ev.pressed,
            "held Up key must release on free cam open");
    require(!proxy.pop_key_event(ev), "driving keys must be suppressed during free cam");
    proxy.set_free_cam_active(false);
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
    menu.open(cfg, false, false);
    require(menu.current_page_id() == "hub", "settings menu must open on hub page");
    require(menu.row_count() == 6, "hub page must have 6 rows");

    // Enter DISPLAY subpage
    auto r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.page_changed && menu.current_page_id() == "display", "row 0 must enter display page");
    require(menu.row_count() == 6, "display page must have 6 rows");
    // Custom width/height (rows 2, 3) disabled when match_window
    require(!menu.row_enabled(2), "custom_width must be disabled in match_window");
    require(!menu.row_enabled(3), "custom_height must be disabled in match_window");

    // Cycle display mode -> Borderless
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.working_config().display_mode == rd::enhanced::DisplayMode::borderless);

    // Move to resolution preset (row 1) and step left to Custom
    menu.handle_input(rd::enhanced::MenuInput::down);
    require(menu.selected_row() == 1, "expected resolution_preset at row 1");
    r = menu.handle_input(rd::enhanced::MenuInput::left);
    require(r.live_apply && menu.working_config().resolution_mode == rd::enhanced::ResolutionMode::custom);
    require(menu.row_enabled(2) && menu.row_enabled(3), "custom W/H must enable in custom mode");

    // Enter Custom Width numeric edit, type odd value 1365 -> sanitizes to 1364
    menu.handle_input(rd::enhanced::MenuInput::down);
    menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(menu.editing_number(), "expected editing_number on custom_width");
    for (int i = 0; i < 6; ++i) menu.handle_input(rd::enhanced::MenuInput::backspace);
    for (char d : {'1', '3', '6', '5'}) menu.handle_digit(d);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(!menu.editing_number() && r.live_apply && menu.working_config().custom_width == 1364,
            "custom_width must sanitize odd 1365 to 1364");

    // Enter Custom Height numeric edit, type 720, cancel -> unchanged
    menu.handle_input(rd::enhanced::MenuInput::down);
    const rd::u32 old_h = menu.working_config().custom_height;
    menu.handle_input(rd::enhanced::MenuInput::confirm);
    for (int i = 0; i < 6; ++i) menu.handle_input(rd::enhanced::MenuInput::backspace);
    for (char d : {'7', '2', '0'}) menu.handle_digit(d);
    r = menu.handle_input(rd::enhanced::MenuInput::cancel);
    require(!menu.editing_number() && !r.close_requested && menu.working_config().custom_height == old_h,
            "cancelling custom_height edit must keep old value");

    // Aspect mode (row 4)
    menu.select_row(4);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply, "aspect_mode live_apply failed");

    // Back pops to hub
    r = menu.handle_input(rd::enhanced::MenuInput::cancel);
    require(r.page_changed && !r.close_requested && menu.current_page_id() == "hub",
            "cancel on display subpage must pop to hub");

    // Enter GRAPHICS subpage and cycle all 4 toggles/cyclers
    require(menu.enter_page("graphics") && menu.row_count() == 5, "graphics page must have 5 rows");
    for (int row = 0; row < 4; ++row) {
        menu.select_row(row);
        r = menu.handle_input(rd::enhanced::MenuInput::right);
        require(r.live_apply, "graphics row live_apply failed: " + menu.row_label(row));
    }
    require(menu.working_config().menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::aspect_4_3,
            "backdrop aspect cycle mismatch");
    menu.handle_input(rd::enhanced::MenuInput::cancel);

    // Enter PERFORMANCE subpage and cycle all 4 rows
    require(menu.enter_page("performance") && menu.row_count() == 5, "performance page must have 5 rows");
    for (int row = 0; row < 4; ++row) {
        menu.select_row(row);
        r = menu.handle_input(rd::enhanced::MenuInput::right);
        require(r.live_apply, "performance row live_apply failed: " + menu.row_label(row));
    }
    menu.handle_input(rd::enhanced::MenuInput::cancel);

    // Enter CLASSIC & DEBUG subpage: verify all 3 classic resolutions + session flag sync
    require(menu.enter_page("classic_debug") && menu.row_count() == 4,
            "classic_debug page must have 4 rows");
    menu.select_row(0);
    require(menu.working_config().classic_resolution == rd::enhanced::ClassicResolution::res_320x200);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply &&
            menu.working_config().classic_resolution == rd::enhanced::ClassicResolution::res_640x480);
    require(menu.row_value(0) == "640X480");
    require(rd::enhanced::to_core_resolution_mode(menu.working_config().classic_resolution) == 1);
    require(rd::enhanced::classic_resolution_from_core_mode(1) == rd::enhanced::ClassicResolution::res_640x480);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply &&
            menu.working_config().classic_resolution == rd::enhanced::ClassicResolution::res_800x600);
    require(menu.row_value(0) == "800X600");
    require(rd::enhanced::to_core_resolution_mode(menu.working_config().classic_resolution) == 2);
    require(rd::enhanced::classic_resolution_from_core_mode(2) == rd::enhanced::ClassicResolution::res_800x600);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply &&
            menu.working_config().classic_resolution == rd::enhanced::ClassicResolution::res_320x200);
    require(menu.row_value(0) == "320X200");
    require(rd::enhanced::to_core_resolution_mode(menu.working_config().classic_resolution) == 0);
    require(rd::enhanced::classic_resolution_from_core_mode(0) == rd::enhanced::ClassicResolution::res_320x200);

    // graphics_mode (row 1) and debug_overlay (row 2)
    menu.select_row(1);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.classic_graphics_changed && menu.classic_graphics(), "classic_graphics toggle failed");
    menu.select_row(2);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.debug_overlay_changed && menu.debug_overlay(), "debug_overlay toggle failed");
    menu.sync_session_flags(false, false);
    require(!menu.classic_graphics() && !menu.debug_overlay(), "sync_session_flags failed");
    menu.handle_input(rd::enhanced::MenuInput::cancel);

    // Reset Defaults confirm_action on hub row 4: NO cancels, YES resets & saves
    require(menu.current_page_id() == "hub");
    menu.select_row(4);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(menu.controller().in_confirm_prompt() && menu.controller().confirm_selected_index() == 1,
            "reset_defaults must prompt with NO default");
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(!menu.controller().in_confirm_prompt() && !r.save_requested &&
                menu.working_config().menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::aspect_4_3,
            "reset_defaults NO must not reset config");
    menu.handle_input(rd::enhanced::MenuInput::confirm);
    menu.handle_input(rd::enhanced::MenuInput::left); // select YES
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && r.save_requested && menu.working_config() == rd::enhanced::EnhancedConfig{},
            "reset_defaults YES must reset and request save");
    require(menu.working_config().repair_track_seams, "repair_track_seams must default to true");

    // Verify enhanced.json round-trip persists repair_track_seams=false
    {
        rd::enhanced::EnhancedConfig seam_cfg{};
        seam_cfg.repair_track_seams = false;
        const auto cfg_path = tmp / "seam_roundtrip.json";
        std::string err;
        require(rd::enhanced::save_enhanced_config(cfg_path, seam_cfg, &err),
                "save_enhanced_config failed: " + err);
        rd::enhanced::EnhancedConfig loaded{};
        require(rd::enhanced::load_enhanced_config(cfg_path, loaded, &err),
                "load_enhanced_config failed: " + err);
        require(!loaded.repair_track_seams, "repair_track_seams=false must round-trip via JSON");
    }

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
    ext.config().classic_resolution = rd::enhanced::ClassicResolution::res_800x600;
    ext.config().menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::aspect_4_3;
    ext.config().perf_overlay = true;
    std::string err;
    require(ext.save_config(&err), err);
    rd::enhanced::EnhancedConfig reloaded{};
    require(rd::enhanced::load_enhanced_config(tmp / "enhanced.json", reloaded, &err), err);
    require(reloaded.classic_resolution == rd::enhanced::ClassicResolution::res_800x600,
            "classic_resolution must persist in enhanced.json");
    require(reloaded.menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::aspect_4_3,
            "menu_backdrop_aspect must persist in enhanced.json");
    require(reloaded.perf_overlay, "perf_overlay must persist in enhanced.json");
    require(read_all_bytes(tmp / "IGN_WIN.BTZ") == btz_before, "IGN_WIN.BTZ modified by Enhanced save");

    // Backwards-compatible defaults when menu_backdrop_aspect is omitted (or legacy menu_ui_mode present)
    {
        const auto legacy_path = tmp / "legacy_enhanced.json";
        std::ofstream out(legacy_path);
        out << "{\n  \"display_mode\": \"windowed\",\n  \"menu_ui_mode\": \"original\"\n}\n";
        out.close();
        rd::enhanced::EnhancedConfig legacy_cfg{};
        legacy_cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::aspect_4_3;
        require(rd::enhanced::load_enhanced_config(legacy_path, legacy_cfg, &err), err);
        require(legacy_cfg.menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::cover,
                "missing menu_backdrop_aspect must default to cover");
    }

    // Back (hub row 5) closes menu and saves if dirty
    menu.select_row(5);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.close_requested, "hub BACK row must close menu");

    std::cout << "  [OK] EnhancedSettingsMenu multi-page hierarchy, confirm reset, session flags & BTZ safety\n";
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

    // Close settings and inject Esc to pop page 10 back to page 22 (simulate high-FPS guard:
    // never queue a second Esc tap while one is already pending in EnhancedInputProxy).
    input.set_settings_open(false);
    clock.set_frozen(false);
    for (int i = 0; i < 60 && ctx.menu.control_delay; ++i) step();
    require(!input.has_injected_events(), "expected empty injected queue before exit tap");
    input.inject_key_tap(rd::enhanced::EnhancedInputProxy::kScanEsc);
    require(input.has_injected_events(), "expected pending injected Esc tap");
    for (int i = 0; i < 10 && ctx.menu.active_page == 10; ++i) {
        if (ctx.menu.control_delay == 0 && !input.has_injected_events()) {
            input.inject_key_tap(rd::enhanced::EnhancedInputProxy::kScanEsc);
        }
        step();
    }
    require(ctx.menu.active_page == 22 && ctx.menu.depth == depth_on_10 - 1,
            "injected Esc must return from page 10 to Options page 22 (got page=" +
                std::to_string(ctx.menu.active_page) + " depth=" + std::to_string(ctx.menu.depth) +
                " expected_depth=" + std::to_string(depth_on_10 - 1) +
                " delay=" + std::to_string(ctx.menu.control_delay) + ")");
    // Advance 40 more ticks to verify no extra queued Esc bounces back to Main Menu (page 23).
    for (int i = 0; i < 40; ++i) step();
    require(ctx.menu.active_page == 22,
            "extra Esc must not bounce from Options page 22 to page " +
                std::to_string(ctx.menu.active_page));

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
    require(l1080.depth_bias == 10.0, "depth_bias must match 800x600 rd_race_display(2)");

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

void test_interpolation_math_and_snapping() {
    using namespace rd::enhanced;

    // Shortest-arc angle interpolation modulo 3600 tenths of a degree
    require(std::abs(lerp_angle_tenths(3590.0, 10.0, 0.5) - 0.0) < 1e-9, "3590->10 mid");
    require(std::abs(lerp_angle_tenths(10.0, 3590.0, 0.5) - 0.0) < 1e-9, "10->3590 mid");
    require(std::abs(lerp_angle_tenths(3500.0, 100.0, 0.25) - 3550.0) < 1e-9, "3500->100 q1");
    require(std::abs(lerp_angle_tenths(1800.0, 1800.0, 0.5) - 1800.0) < 1e-9, "same angle");

    auto make_snap = [] {
        RaceSnapshot s;
        s.valid = true;
        s.track_index = 0;
        s.objects.resize(6);
        // 0: vehicle
        s.objects[0] = {{100, 200, 300}, {3590, 0, 0}, true, InterpEntityKind::vehicle, 16};
        // 1: particle
        s.objects[1] = {{10, 20, 30}, {0, 0, 0}, true, InterpEntityKind::particle, 5};
        // 2: weather
        s.objects[2] = {{100, 0, 100}, {0, 0, 0}, true, InterpEntityKind::weather, 0};
        // 3: animated scenery (.POS)
        s.objects[3] = {{50, 50, 50}, {0, 100, 0}, true, InterpEntityKind::animated_scenery, 10};
        // 4: checkpoint
        s.objects[4] = {{0, 0, 0}, {0, 0, 0}, true, InterpEntityKind::checkpoint, 0};
        // 5: ghost
        s.objects[5] = {{200, 0, 200}, {0, 0, 0}, true, InterpEntityKind::ghost, 20};
        s.cameras[0].valid = true;
        s.cameras[0].cam.position = {0.0, 100.0, 0.0};
        s.cameras[0].cam.rotation = {0.0, 3590.0, 0.0};
        s.cameras[0].cam.zoom = 1.0;
        s.needle_angle[0] = 10.0;
        s.countdown = 20.0;
        s.results_fade = 80.0;
        return s;
    };

    InterpolationState interp;
    // Smooth case
    {
        auto prev = make_snap();
        auto curr = make_snap();
        curr.objects[0].position = {140, 200, 300};
        curr.objects[0].parameter = {10, 0, 0};
        curr.objects[1].position = {30, 20, 30};
        curr.objects[1].aux_state = 6; // age == prev.age + 1
        curr.objects[2].position = {200, 0, 100}; // delta 100 <= 400
        curr.objects[3].position = {90, 50, 50};
        curr.objects[3].aux_state = 11;
        curr.objects[4].position = {40, 0, 0};
        curr.objects[5].position = {240, 0, 200};
        curr.objects[5].aux_state = 21;
        curr.cameras[0].cam.position = {40.0, 100.0, 0.0};
        curr.cameras[0].cam.rotation = {0.0, 10.0, 0.0};
        curr.needle_angle[0] = 50.0;
        curr.countdown = 28.0;
        curr.results_fade = 72.0;

        interp.set_snapshots_for_test(prev, curr);
        const auto v0 = interp.interpolated_object(0, 0.5);
        require(std::abs(v0.position[0] - 120.0) < 1e-9 && v0.has_rotation &&
                    std::abs(v0.angles_tenths[0] - 0.0) < 1e-9,
                "vehicle smooth lerp");
        const auto pt = interp.interpolated_object(1, 0.5);
        require(std::abs(pt.position[0] - 20.0) < 1e-9, "particle smooth lerp age+1");
        const auto wx = interp.interpolated_object(2, 0.5);
        require(std::abs(wx.position[0] - 150.0) < 1e-9, "weather smooth lerp <=400");
        const auto sc = interp.interpolated_object(3, 0.5);
        require(std::abs(sc.position[0] - 70.0) < 1e-9, "POS scenery smooth lerp");
        const auto cp = interp.interpolated_object(4, 0.5);
        require(std::abs(cp.position[0] - 20.0) < 1e-9, "checkpoint smooth lerp");
        const auto gh = interp.interpolated_object(5, 0.5);
        require(std::abs(gh.position[0] - 220.0) < 1e-9, "ghost smooth lerp");
        const auto cam = interp.interpolated_camera(0, 0.5);
        require(std::abs(cam.position[0] - 20.0) < 1e-9 &&
                    std::abs(cam.rotation[1] - 0.0) < 1e-9,
                "camera smooth lerp");
        require(std::abs(interp.interpolated_needle(0, 0.5) - 30.0) < 1e-9);
        require(std::abs(interp.interpolated_countdown(0.5) - 24.0) < 1e-9);
        require(std::abs(interp.interpolated_results_fade(0.5) - 76.0) < 1e-9);
        // Paused freeze (alpha = 1.0) snaps strictly to curr
        require(std::abs(interp.interpolated_object(0, 1.0).position[0] - 140.0) < 1e-9);
    }

    // Discontinuity snap cases
    {
        auto prev = make_snap();
        auto curr = make_snap();
        curr.objects[0].position = {700, 200, 300}; // jump 600 > 500
        curr.objects[1].position = {30, 20, 30};
        curr.objects[1].aux_state = 0; // new spawn (not prev.age + 1)
        curr.objects[2].position = {900, 0, 100}; // weather wrap 800 > 400
        curr.objects[3].position = {90, 50, 50};
        curr.objects[3].aux_state = 0; // loop wrap
        curr.objects[4].position = {40, 0, 0};
        curr.objects[4].aux_state = 1; // active changed
        curr.objects[5].position = {240, 0, 200};
        curr.objects[5].aux_state = 0; // ghost loop wrap
        curr.cameras[0].cam.position = {100.0, 100.0, 0.0};
        curr.cameras[0].rear_view = true; // camera cut

        interp.set_snapshots_for_test(prev, curr);
        require(std::abs(interp.interpolated_object(0, 0.5).position[0] - 700.0) < 1e-9,
                "vehicle jump must snap");
        require(std::abs(interp.interpolated_object(1, 0.5).position[0] - 30.0) < 1e-9,
                "particle spawn must snap");
        require(std::abs(interp.interpolated_object(2, 0.5).position[0] - 900.0) < 1e-9,
                "weather wrap must snap");
        require(std::abs(interp.interpolated_object(3, 0.5).position[0] - 90.0) < 1e-9,
                "POS wrap must snap");
        require(std::abs(interp.interpolated_object(4, 0.5).position[0] - 40.0) < 1e-9,
                "checkpoint state change must snap");
        require(std::abs(interp.interpolated_object(5, 0.5).position[0] - 240.0) < 1e-9,
                "ghost wrap must snap");
        require(std::abs(interp.interpolated_camera(0, 0.5).position[0] - 100.0) < 1e-9,
                "camera rear_view toggle must snap");

        // Vehicle aux_state change (wreck / recovery / runtime_state 0->1) must snap even for small delta
        auto curr2 = prev;
        curr2.objects[0].position = {110, 200, 300};
        curr2.objects[0].aux_state = 17; // changed flag
        curr2.cameras[0].cam.zoom = -1.0; // mirror flip
        curr2.cameras[0].cam.position = {20.0, 100.0, 0.0};
        interp.set_snapshots_for_test(prev, curr2);
        require(std::abs(interp.interpolated_object(0, 0.5).position[0] - 110.0) < 1e-9,
                "vehicle aux_state change must snap");
        require(std::abs(interp.interpolated_camera(0, 0.5).position[0] - 20.0) < 1e-9,
                "camera zoom sign flip must snap");
    }

    std::cout << "  [OK] InterpolationState shortest-arc wrap, smooth lerps, and discontinuity snaps\n";
}

void test_physics_determinism_original_vs_enhanced() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present for determinism test\n";
        return;
    }

    struct SimInstance {
        rd::enhanced::EnhancedClock clock;
        rd::enhanced::EnhancedVideoProxy video;
        rd::headless::HeadlessInputSource raw_input;
        rd::enhanced::EnhancedInputProxy input{raw_input};
        rd::headless::PosixCaseInsensitiveVfs vfs{"build/port-assets/data"};
        rd::EngineContext ctx;
        rd::Engine engine;
        explicit SimInstance(bool suppress_race) : engine(ctx) {
            video.set_suppress_race_present(suppress_race);
            ctx.services.clock = &clock;
            ctx.services.video = &video;
            ctx.services.input = &input;
            ctx.services.vfs = &vfs;
            require(engine.init(), "init failed");
            ctx.intro.requested = false;
            for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "menu init failed: " + ctx.world.load_error);
            }
            ctx.menu.selections[23] = 0; // single player
            ctx.menu.selections[18] = 2; // time trial
            ctx.menu.selections[15] = 0; // CANADA
            ctx.menu.values[10][0] = 0;  // 320x200
            ctx.menu.values[10][1] = 3;  // full viewport
            ctx.menu.pending_callback = 2;
            ctx.menu.transition_timers[1] = 28.8;
            for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "race load failed: " + ctx.world.load_error);
            }
            require(ctx.game.in_race != 0, "did not enter time trial");
            video.set_in_race(suppress_race);
        }
        ~SimInstance() { engine.shutdown(); }
    };

    SimInstance orig(false);
    SimInstance enh(true);
    rd::enhanced::InterpolationState interp;
    rd::enhanced::EnhancedConfig enh_cfg;
    enh_cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
    enh_cfg.custom_width = 1920;
    enh_cfg.custom_height = 1080;
    enh_cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
    enh_cfg.interpolation = true;

    // Advance past the countdown wave and starting lights so both cars are actually driving
    for (int i = 0; i < 300 && orig.ctx.world.timing.countdown >= 0.0; ++i) {
        orig.clock.advance_one_race_step();
        enh.clock.advance_one_race_step();
        interp.capture_before_tick(enh.ctx);
        require(orig.engine.tick(), "orig countdown failed: " + orig.ctx.world.load_error);
        require(enh.engine.tick(), "enh countdown failed: " + enh.ctx.world.load_error);
        interp.capture_after_tick(enh.ctx);
        require(orig.ctx.world.ai_random == enh.ctx.world.ai_random, "ai_random diverged in countdown");
    }
    require(orig.ctx.world.timing.countdown < 0.0 && enh.ctx.world.timing.countdown < 0.0,
            "countdown did not finish before determinism driving loop");

    double peak_speed = 0.0;
    bool accel_held = false;
    int held_steer = 0; // -1 left (203), +1 right (205)

    // Run 150 active driving steps (~4.2s), checking bit-for-bit identical physics on every step
    for (int step = 0; step < 150; ++step) {
        const bool want_accel = true;
        if (want_accel != accel_held) {
            orig.raw_input.push_key({200, want_accel}); // Up arrow
            enh.raw_input.push_key({200, want_accel});
            accel_held = want_accel;
        }
        const int want_steer = (step >= 35 && step < 65) ? 1 : (step >= 80 && step < 110 ? -1 : 0);
        if (want_steer != held_steer) {
            if (held_steer != 0) {
                const rd::u8 prev_sc = held_steer > 0 ? 205 : 203;
                orig.raw_input.push_key({prev_sc, false});
                enh.raw_input.push_key({prev_sc, false});
            }
            if (want_steer != 0) {
                const rd::u8 next_sc = want_steer > 0 ? 205 : 203;
                orig.raw_input.push_key({next_sc, true});
                enh.raw_input.push_key({next_sc, true});
            }
            held_steer = want_steer;
        }

        orig.clock.advance_one_race_step();
        enh.clock.advance_one_race_step();
        interp.capture_before_tick(enh.ctx);
        require(orig.engine.tick(), "orig tick failed: " + orig.ctx.world.load_error);
        require(enh.engine.tick(), "enh tick failed: " + enh.ctx.world.load_error);
        interp.capture_after_tick(enh.ctx);

        // Simulate 144 Hz (4 render frames per 36 Hz sim step) read-only interpolation evaluation
        const auto layout = rd::enhanced::compute_viewport_layout(1920, 1080, enh_cfg, false);
        for (double alpha : {0.0, 0.25, 0.5, 0.75}) {
            const auto cam = interp.interpolated_camera(0, alpha);
            const auto basis = rd::enhanced::build_camera_basis(
                cam, layout.views[0].w, layout.views[0].h, layout.scale_x, layout.scale_y,
                layout.depth_bias);
            for (rd::u32 h = 0; h < enh.ctx.lisa.spatial_objects.size(); ++h) {
                const auto& obj = enh.ctx.lisa.spatial_objects[h];
                if (!obj.linked || obj.released) continue;
                const auto pose = interp.interpolated_object(h, alpha);
                (void)rd::enhanced::is_object_in_frustum_f64(basis, pose.position, 500.0);
                (void)rd::enhanced::build_object_matrix_f64(basis, pose.angles_tenths,
                                                           pose.has_rotation);
            }
            (void)interp.interpolated_needle(0, alpha);
            (void)interp.interpolated_countdown(alpha);
        }

        require(orig.ctx.world.ai_random == enh.ctx.world.ai_random,
                "ai_random diverged at step " + std::to_string(step));
        const auto& r0 = orig.ctx.world.racers[0];
        const auto& r1 = enh.ctx.world.racers[0];
        require(r0.pos_x == r1.pos_x && r0.pos_y == r1.pos_y && r0.pos_z == r1.pos_z &&
                    r0.vel_x == r1.vel_x && r0.vel_y == r1.vel_y && r0.vel_z == r1.vel_z &&
                    r0.yaw == r1.yaw && r0.pitch == r1.pitch && r0.roll == r1.roll &&
                    r0.speed_metric == r1.speed_metric && r0.rpm == r1.rpm &&
                    r0.gear == r1.gear && r0.turbo_charge == r1.turbo_charge &&
                    r0.road_section_index == r1.road_section_index &&
                    r0.lap_elapsed == r1.lap_elapsed &&
                    r0.race_time_snapshot == r1.race_time_snapshot,
                "RacerState diverged at step " + std::to_string(step));
        const auto& p0 = orig.ctx.world.physics[0];
        const auto& p1 = enh.ctx.world.physics[0];
        require(p0.pos_x == p1.pos_x && p0.pos_z == p1.pos_z &&
                    p0.velocity_x == p1.velocity_x && p0.velocity_z == p1.velocity_z &&
                    p0.speed == p1.speed && p0.angle == p1.angle &&
                    p0.yaw_rate == p1.yaw_rate && p0.lateral_velocity == p1.lateral_velocity &&
                    p0.engine_force == p1.engine_force && p0.traction_force == p1.traction_force,
                "RacerPhysics diverged at step " + std::to_string(step));
        peak_speed = std::max(peak_speed, std::abs(p0.speed));
    }

    require(orig.ctx.world.replay.captured.size() == enh.ctx.world.replay.captured.size() &&
                orig.ctx.world.replay.captured.size() > 50,
            "captured ghost record count diverged or too small: " +
                std::to_string(orig.ctx.world.replay.captured.size()));
    require(orig.engine.export_trial() == enh.engine.export_trial(),
            "exported .GST bytes diverged between Original 36Hz and Enhanced 144Hz");
    require(peak_speed > 5.0, "car must actually accelerate during determinism test (peak_speed=" +
                                  std::to_string(peak_speed) + ")");

    std::cout << "  [OK] Physics determinism: Original 36Hz vs Enhanced 144Hz bit-for-bit identical (150 driving steps, peak_speed="
              << peak_speed << ", gst_records=" << orig.ctx.world.replay.captured.size() << ")\n";
}

void test_network_dialog_state() {
    using namespace rd::enhanced;

    NetworkDialogState dlg;
    dlg.open("192.168.1.50:24700", false, false);
    require(!dlg.is_join() && !dlg.retry_warning(), "Initial mode should be HOST without retry");
    require(dlg.ip_address() == "192.168.1.50" && dlg.port() == "24700", "Endpoint parse failed");
    require(dlg.selected_row() == static_cast<int>(NetworkDialogRow::ip_address),
            "Initial focus should be IP address");

    // First char replaces IP, rejects letters, enforces max 15 chars
    dlg.handle_char('x');
    require(dlg.ip_address() == "192.168.1.50", "Letters must be rejected in IPv4 field");
    for (char c : std::string_view("10.0.0.42")) dlg.handle_char(c);
    require(dlg.ip_address() == "10.0.0.42", "IPv4 replacement failed");
    dlg.handle_input(NetworkDialogInput::backspace);
    require(dlg.ip_address() == "10.0.0.4", "IPv4 backspace failed");
    dlg.handle_char('9');
    require(dlg.ip_address() == "10.0.0.49", "IPv4 append failed");

    // Tab to Port field, replace digits, reject dots
    dlg.handle_input(NetworkDialogInput::tab_next);
    require(dlg.selected_row() == static_cast<int>(NetworkDialogRow::port), "Tab must move to Port");
    dlg.handle_char('.');
    require(dlg.port() == "24700", "Dot must be rejected in Port field");
    for (char c : std::string_view("313379")) dlg.handle_char(c);
    require(dlg.port() == "31337", "Port must clamp at 5 digits");

    // Navigate up to Role, toggle HOST -> JOIN via Right/Left/Confirm
    dlg.select_row(static_cast<int>(NetworkDialogRow::role));
    dlg.handle_input(NetworkDialogInput::right);
    require(dlg.is_join(), "Right on role must select JOIN");
    dlg.handle_input(NetworkDialogInput::left);
    require(!dlg.is_join(), "Left on role must select HOST");
    require(dlg.handle_input(NetworkDialogInput::confirm) == NetworkDialogOutcome::pending &&
                dlg.is_join(),
            "Confirm on role must toggle HOST/JOIN");

    // Confirm on Connect returns join with updated endpoint
    dlg.select_row(static_cast<int>(NetworkDialogRow::connect));
    require(dlg.handle_input(NetworkDialogInput::confirm) == NetworkDialogOutcome::join,
            "Confirm on Connect must return join");
    require(dlg.endpoint() == "10.0.0.49:31337", "Formatted endpoint mismatch");

    // Cancel and retry flag
    dlg.open("127.0.0.1:24700", true, false);
    require(dlg.retry_warning(), "Retry flag must be set");
    rd::ui::IgnitionMenuController synced;
    dlg.sync_ignition_menu(synced);
    require(synced.current_page() != nullptr && synced.current_page()->id == "network" &&
                synced.current_page()->items.size() == 5u &&
                synced.current_page()->items[1].text_value == "127.0.0.1" &&
                synced.current_page()->items[2].text_value == "24700" &&
                synced.selected_index() == static_cast<int>(NetworkDialogRow::ip_address),
            "sync_ignition_menu failed to mirror NetworkDialogState");
    require(dlg.handle_input(NetworkDialogInput::cancel) == NetworkDialogOutcome::cancelled,
            "Cancel must return cancelled");
    std::cout << "  [OK] NetworkDialogState parsing, HOST/JOIN toggle, IPv4/Port editing, sync & cancel\n";
}

void test_free_camera_controller() {
    auto project_world = [](const rd::gfx::LisaCamera& cam, std::array<rd::f64, 3> wp) {
        const auto basis = rd::enhanced::build_camera_basis(cam, 800, 600, 550.0, 550.0, 10.0);
        const rd::f64 rx = wp[0] - basis.cam_pos[0];
        const rd::f64 ry = wp[1] - basis.cam_pos[1];
        const rd::f64 rz = wp[2] - basis.cam_pos[2];
        const auto& vm = basis.view_mat;
        const rd::f64 xc = vm[0] * rx + vm[1] * ry + vm[2] * rz;
        const rd::f64 yc = vm[3] * rx + vm[4] * ry + vm[5] * rz;
        const rd::f64 zc = vm[6] * rx + vm[7] * ry + vm[8] * rz;
        return rd::enhanced::project_vertex(basis, xc, yc, zc);
    };

    // Wrapped LISA pitch (3450 tenths == -15 deg) must not clamp to +89
    rd::enhanced::FreeCameraController fc{};
    rd::gfx::LisaCamera src{};
    src.position = {100.0, 200.0, 300.0};
    src.rotation = {3450.0, 3700.0, 0.0};
    fc.sync_from_camera(src);
    require(std::abs(fc.pitch_deg - (-15.0)) < 1e-6, "wrapped pitch must normalize to -15 deg");
    require(std::abs(fc.yaw_deg - 10.0) < 1e-6, "wrapped yaw must normalize to 10 deg");

    // Mouse look right (+dx) must bring a point to the right of screen center toward center
    fc.position = {0.0, 0.0, 0.0};
    fc.yaw_deg = 0.0;
    fc.pitch_deg = 0.0;
    const std::array<rd::f64, 3> right_pt = {-300.0, 0.0, 1000.0};
    const auto p_before_r = project_world(fc.to_lisa_camera(), right_pt);
    require(p_before_r.screen_x > 400.0, "test point must start to right of screen center");
    fc.apply_mouse_look(100.0, 0.0); // 15 deg right
    const auto p_after_r = project_world(fc.to_lisa_camera(), right_pt);
    require(std::abs(p_after_r.screen_x - 400.0) < std::abs(p_before_r.screen_x - 400.0),
            "mouse right (+dx) must turn camera toward right-of-center point");

    // Mouse look down (+dy) must bring a point below screen center toward center
    fc.yaw_deg = 0.0;
    fc.pitch_deg = 0.0;
    const std::array<rd::f64, 3> lower_pt = {0.0, -300.0, 1000.0};
    const auto p_before_d = project_world(fc.to_lisa_camera(), lower_pt);
    require(p_before_d.screen_y > 300.0, "test point must start below screen center");
    fc.apply_mouse_look(0.0, 100.0); // 15 deg down
    const auto p_after_d = project_world(fc.to_lisa_camera(), lower_pt);
    require(std::abs(p_after_d.screen_y - 300.0) < std::abs(p_before_d.screen_y - 300.0),
            "mouse down (+dy) must tilt camera downward toward lower point");

    // Forward movement reduces zc to a centered forward point
    fc.position = {0.0, 0.0, 0.0};
    fc.yaw_deg = 25.0;
    fc.pitch_deg = 10.0;
    const auto base = rd::enhanced::build_camera_basis(fc.to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
    const std::array<rd::f64, 3> fwd_pt = {base.view_mat[6] * 1000.0, base.view_mat[7] * 1000.0,
                                           base.view_mat[8] * 1000.0};
    const auto f0 = project_world(fc.to_lisa_camera(), fwd_pt);
    fc.step_movement(1.0, 0.0, 0.0, 0.1, false, false);
    const auto f1 = project_world(fc.to_lisa_camera(), fwd_pt);
    require(f1.zc < f0.zc - 100.0, "forward movement must move closer to centered target");

    // Strafe right (+right) shifts a centered point to the left on screen
    fc.position = {0.0, 0.0, 0.0};
    const auto s0 = project_world(fc.to_lisa_camera(), fwd_pt);
    fc.step_movement(0.0, 1.0, 0.0, 0.1, false, false);
    const auto s1 = project_world(fc.to_lisa_camera(), fwd_pt);
    require(s1.screen_x < s0.screen_x - 10.0, "strafe right must shift centered target left");

    // Up movement (+up) increases position[1] and shifts centered point downward on screen
    fc.position = {0.0, 0.0, 0.0};
    const auto u0 = project_world(fc.to_lisa_camera(), fwd_pt);
    fc.step_movement(0.0, 0.0, 1.0, 0.1, false, false);
    const auto u1 = project_world(fc.to_lisa_camera(), fwd_pt);
    require(fc.position[1] > 100.0 && u1.screen_y > u0.screen_y + 10.0,
            "up movement must raise camera and shift centered target down");

    // Boost / slow / wheel speed adjustment
    fc.position = {0.0, 0.0, 0.0};
    fc.move_speed = 1000.0;
    fc.step_movement(0.0, 0.0, 1.0, 0.1, true, false);
    require(std::abs(fc.position[1] - 300.0) < 1e-6, "boost must apply 3x speed");
    fc.position = {0.0, 0.0, 0.0};
    fc.step_movement(0.0, 0.0, 1.0, 0.1, false, true);
    require(std::abs(fc.position[1] - 25.0) < 1e-6, "slow must apply 0.25x speed");
    fc.adjust_speed(100.0);
    require(fc.move_speed == 20000.0, "speed must clamp at upper bound");
    fc.adjust_speed(-100.0);
    require(fc.move_speed == 100.0, "speed must clamp at lower bound");

    std::cout << "  [OK] FreeCameraController wrapped sync, mouse look, WASD/up basis & speed clamps\n";
}

void test_track_seam_stitcher() {
    auto append_u32 = [](std::vector<rd::u8>& out, rd::u32 v) {
        out.push_back(static_cast<rd::u8>(v & 0xffu));
        out.push_back(static_cast<rd::u8>((v >> 8) & 0xffu));
        out.push_back(static_cast<rd::u8>((v >> 16) & 0xffu));
        out.push_back(static_cast<rd::u8>((v >> 24) & 0xffu));
    };
    auto append_i32 = [&](std::vector<rd::u8>& out, rd::i32 v) {
        append_u32(out, static_cast<rd::u32>(v));
    };
    struct SynTri {
        rd::u32 op;
        rd::u32 v0, v1, v2;
        std::array<rd::i32, 6> uv;
        rd::u32 page;
    };
    auto build_mesh = [&](const std::vector<std::array<rd::i32, 3>>& local_verts,
                          const std::vector<SynTri>& tris) -> std::vector<rd::u8> {
        std::vector<rd::u8> buf;
        append_u32(buf, static_cast<rd::u32>(local_verts.size()));
        append_u32(buf, static_cast<rd::u32>(tris.size()));
        for (const auto& v : local_verts) {
            append_i32(buf, v[0]);
            append_i32(buf, v[1]);
            append_i32(buf, v[2]);
        }
        for (const auto& t : tris) {
            append_u32(buf, t.op);
            append_u32(buf, t.v0);
            append_u32(buf, t.v1);
            append_u32(buf, t.v2);
            for (rd::i32 u : t.uv) append_i32(buf, u);
            append_u32(buf, t.page);
        }
        return buf;
    };
    const std::array<rd::i32, 6> kDefaultUv = {0, 0, 256 * 16, 0, 256 * 16, 256 * 16};

    // Note: TrackSeamStitcher maps local (vx, vy, vz) -> world (pos.x + vx, pos.y - vy, pos.z + vz).
    // For flat horizontal quads in XZ with world normal +Y, use CCW in (x, -z) i.e. (0,0,0)->(0,0,L)->(W,0,0).
    // 1. Closed 3-edge non-collinear T-junction sliver (h = 10, L = 100 -> aspect = 10 >= 4)
    //    Ring triangles close the outer corners so (0, 4, 1) is an isolated interior hole.
    {
        auto m = build_mesh(
            {
                {0, 0, 0}, {100, 0, 0}, {100, 0, 100}, {0, 0, 100},  // 0..3 lower quad
                {50, 0, -10},                                         // 4 T-junc vertex 10u out
                {0, 0, -60}, {100, 0, -60},                           // 5..6 upper corners
                {-60, 0, 0}, {160, 0, 0},                             // 7..8 left/right flanks
            },
            {
                {17, 0, 2, 1, kDefaultUv, 0},
                {17, 0, 3, 2, kDefaultUv, 0},
                {17, 0, 4, 5, kDefaultUv, 0},
                {17, 4, 1, 6, kDefaultUv, 0},
                {17, 4, 6, 5, kDefaultUv, 0},
                {17, 0, 5, 7, kDefaultUv, 0},
                {17, 0, 7, 3, kDefaultUv, 0},
                {17, 1, 8, 6, kDefaultUv, 0},
                {17, 1, 2, 8, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{7, {0, 0, 0}, m, false}};
        st.build_from_meshes(inputs, 10);
        require(st.stats().loop3_tris == 1 && st.stats().loop4_tris == 0,
                "expected 1 loop3 stitch for non-collinear T-junction, got loop3=" +
                    std::to_string(st.stats().loop3_tris) +
                    " loop4=" + std::to_string(st.stats().loop4_tris) +
                    " rib=" + std::to_string(st.stats().ribbon_tris));
        require(st.range_for_object(7).count == 1, "expected stitch attached to object 7");
    }

    // 2. Closed 4-edge narrow quad sliver (width = 10, len = 100 -> 2 tris)
    {
        // Ring triangles isolate (1, 0, 4, 5) as an interior 4-edge slit surrounded by +Y faces
        auto m2 = build_mesh(
            {
                {0, 0, 0}, {100, 0, 0}, {100, 0, 100}, {0, 0, 100},
                {0, 0, -10}, {100, 0, -10}, {100, 0, -100}, {0, 0, -100},
                {-60, 0, -5}, {160, 0, -5},
            },
            {
                {17, 0, 2, 1, kDefaultUv, 0},
                {17, 0, 3, 2, kDefaultUv, 0},
                {17, 4, 5, 6, kDefaultUv, 0},
                {17, 4, 6, 7, kDefaultUv, 0},
                {17, 0, 4, 8, kDefaultUv, 0},
                {17, 0, 8, 3, kDefaultUv, 0},
                {17, 4, 7, 8, kDefaultUv, 0},
                {17, 5, 1, 9, kDefaultUv, 0},
                {17, 1, 2, 9, kDefaultUv, 0},
                {17, 5, 9, 6, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{3, {0, 0, 0}, m2, false}};
        st.build_from_meshes(inputs, 5);
        require(st.stats().loop4_tris == 2,
                "expected 2 loop4 stitch tris for narrow 4-edge slit, got " +
                    std::to_string(st.stats().loop4_tris));
    }

    // 3. Hollow rectangular pillar end-cap (width=10, len=100, vertical walls around Y with opposing normals) -> rejected!
    {
        auto m = build_mesh(
            {
                {0, 0, 0}, {100, 0, 0}, {100, 0, 10}, {0, 0, 10},
                {0, 80, 0}, {100, 80, 0}, {100, 80, 10}, {0, 80, 10},
            },
            {
                {17, 0, 4, 5, kDefaultUv, 0}, {17, 0, 5, 1, kDefaultUv, 0},
                {17, 1, 5, 6, kDefaultUv, 0}, {17, 1, 6, 2, kDefaultUv, 0},
                {17, 2, 6, 7, kDefaultUv, 0}, {17, 2, 7, 3, kDefaultUv, 0},
                {17, 3, 7, 4, kDefaultUv, 0}, {17, 3, 4, 0, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{0, {0, 0, 0}, m, false}};
        st.build_from_meshes(inputs, 1);
        require(st.stats().total_tris() == 0,
                "hollow pillar end-cap must be rejected, got " +
                    std::to_string(st.stats().total_tris()));
    }

    // 4. Parallel 4-unit bridge deck/fascia gap (above 3u topology weld) -> Pass B ribbon stitches with 2 tris
    {
        auto m = build_mesh(
            {
                {0, 0, 0}, {200, 0, 0}, {200, 0, 100}, {0, 0, 100}, // top deck
                {0, 4, 0}, {200, 4, 0}, {200, 24, 0}, {0, 24, 0},   // front fascia 4u lower (local +Y = world -Y)
            },
            {
                // Top deck normal: +Y (world)
                {17, 0, 3, 2, kDefaultUv, 0}, {17, 0, 2, 1, kDefaultUv, 0},
                // Front fascia normal: -Z (world)
                {17, 4, 5, 6, kDefaultUv, 0}, {17, 4, 6, 7, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{2, {0, 0, 0}, m, false}};
        st.build_from_meshes(inputs, 4);
        require(st.stats().ribbon_tris == 2,
                "expected 2 ribbon stitch tris for 4u bridge deck/fascia gap, got " +
                    std::to_string(st.stats().ribbon_tris));
    }

    // 5. Back-to-back opposite walls 4u apart -> rejected (dot(n_uv, n_pq) == -1 < -0.25)
    {
        auto m = build_mesh(
            {
                {0, 0, 0}, {200, 0, 0}, {200, 50, 0}, {0, 50, 0},   // wall facing -Z
                {0, 0, 4}, {200, 0, 4}, {200, 50, 4}, {0, 50, 4},   // wall facing +Z
            },
            {
                {17, 0, 1, 2, kDefaultUv, 0}, {17, 0, 2, 3, kDefaultUv, 0},
                {17, 5, 4, 7, kDefaultUv, 0}, {17, 5, 7, 6, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{0, {0, 0, 0}, m, false}};
        st.build_from_meshes(inputs, 1);
        require(st.stats().total_tris() == 0,
                "back-to-back opposite walls must be rejected, got " +
                    std::to_string(st.stats().total_tris()));
    }

    // 6. Closest-first interval claiming deduplication: edge A has closer edge B (4u) AND farther edge C (10u)
    {
        auto m = build_mesh(
            {
                // Edge A: (0,0,0) -> (200,0,0) from +Y face
                {0, 0, 0}, {200, 0, 0}, {200, 0, 100}, {0, 0, 100},
                // Edge B: 4u away (should win!)
                {0, 0, -4}, {200, 0, -4}, {200, 0, -50}, {0, 0, -50},
                // Edge C: 10u away (overlapping same interval -> must be skipped by interval claiming!)
                {0, 0, -10}, {200, 0, -10}, {200, 0, -60}, {0, 0, -60},
            },
            {
                {17, 0, 3, 2, kDefaultUv, 0}, {17, 0, 2, 1, kDefaultUv, 0},
                {17, 4, 5, 6, kDefaultUv, 0}, {17, 4, 6, 7, kDefaultUv, 0},
                {17, 8, 9, 10, kDefaultUv, 0}, {17, 8, 10, 11, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{0, {0, 0, 0}, m, false}};
        st.build_from_meshes(inputs, 1);
        require(st.stats().ribbon_tris == 2,
                "expected only closer A-B ribbon (2 tris), got " +
                    std::to_string(st.stats().ribbon_tris));
        bool any_spans_0_to_10 = false;
        for (const auto& tri : st.triangles()) {
            double min_z = std::min({tri.world_pos[0][2], tri.world_pos[1][2], tri.world_pos[2][2]});
            double max_z = std::max({tri.world_pos[0][2], tri.world_pos[1][2], tri.world_pos[2][2]});
            if (min_z <= -9.5 && max_z >= -0.5) any_spans_0_to_10 = true;
        }
        require(!any_spans_0_to_10, "farther overlapping ribbon A-C must be suppressed by closer A-B");
    }

    // 7. op == 21 / extended_run inherits -80 bucket bias when adaptive_batches=true
    {
        auto m = build_mesh(
            {
                {0, 0, 0}, {200, 0, 0}, {200, 0, 100}, {0, 0, 100},
                {0, 4, 0}, {200, 4, 0}, {200, 24, 0}, {0, 24, 0},
            },
            {
                {21, 0, 3, 2, kDefaultUv, 0}, // op=21 starts extended_run!
                {17, 0, 2, 1, kDefaultUv, 0}, // consecutive op=17 inherits extended_run!
                {17, 4, 5, 6, kDefaultUv, 0},
                {17, 4, 6, 7, kDefaultUv, 0},
            });
        rd::enhanced::TrackSeamStitcher st;
        const rd::enhanced::StitchInputMesh inputs[] = {{1, {0, 0, 0}, m, true}};
        st.build_from_meshes(inputs, 2);
        require(st.stats().ribbon_tris == 2, "expected 2 ribbon tris for op=21 extended_run test");
        bool saw_bias = false;
        for (const auto& tri : st.triangles()) {
            if (tri.bucket_bias == -80) saw_bias = true;
        }
        require(saw_bias, "extended_run op=17/21 source edge must propagate bucket_bias=-80");
    }

    // 8. Retail CANADA & CARIB sanity check (if assets present)
    std::error_code ec;
    if (std::filesystem::is_directory("build/port-assets/data", ec)) {
        for (int track_idx : {0, 2}) {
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
            require(engine.init(), "engine.init failed");
            ctx.intro.requested = false;
            for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "menu tick failed");
            }
            ctx.menu.selections[23] = 0;
            ctx.menu.selections[18] = 1;
            ctx.menu.selections[15] = track_idx;
            ctx.menu.values[10][0] = 0;
            ctx.menu.values[10][1] = 3;
            ctx.menu.pending_callback = 2;
            ctx.menu.transition_timers[1] = 28.8;
            for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "load tick failed");
            }
            require(ctx.game.in_race != 0, "failed to load track " + std::to_string(track_idx));
            rd::enhanced::TrackSeamStitcher st;
            require(st.ensure_built(ctx), "initial ensure_built must return true");
            require(!st.ensure_built(ctx), "repeated ensure_built must hit cache");
            const auto n = st.stats().total_tris();
            require(n > 50 && n < 400,
                    "unexpected retail stitch count for track " + std::to_string(track_idx) +
                        ": " + std::to_string(n));
            engine.shutdown();
        }
    }

    std::cout << "  [OK] TrackSeamStitcher (loop3/loop4, hollow cap & back-wall reject, interval dedup, op21 bias, retail)\n";
}

void test_enhanced_in_game_menu() {
    using namespace rd::enhanced;

    rd::EngineContext ctx{};
    ctx.game.menu_state = 1;
    ctx.game.in_race = 0;
    ctx.intro.elapsed = 0.0;
    ctx.menu_graphics.ready = true;
    ctx.menu_graphics.lookup.assign(65536u, 0u);
    ctx.fonts.system_fonts = {0, 1, 2, 3, 4, 5, 6, 7};
    ctx.menu.values[24][0] = 0; // English

    // supports_page across all 25 pages
    for (rd::i32 p = 0; p < 25; ++p) {
        ctx.menu.active_page = p;
        const bool expected = !(p == 14 || p == 15 || p == 16 || p == 17 || p == 21 || p == 24);
        require(EnhancedInGameMenu::supports_page(ctx) == expected,
                "supports_page mismatch on page " + std::to_string(p));
    }

    // Idle credits must fall back to HdInGameMenuRenderer
    ctx.menu.active_page = 23;
    ctx.menu.idle_time = 99999.0;
    require(!EnhancedInGameMenu::supports_page(ctx), "idle credits must not be claimed");
    ctx.menu.idle_time = 0.0;

    EnhancedInGameMenu igm;

    // Page 23: Main Menu (5 rows, single-column action)
    ctx.menu.active_page = 23;
    ctx.menu.selected_item = 2;
    require(igm.sync(ctx), "sync page 23 failed");
    require(igm.controller().current_page() != nullptr &&
                igm.controller().current_page()->items.size() == 5u &&
                !igm.controller().current_page()->uses_two_columns() &&
                igm.controller().selected_index() == 2,
            "page 23 layout/selection mismatch");
    require(igm.click_action_scancode(2, false) == EnhancedInputProxy::kScanEnter,
            "main menu click must map to Enter");

    // Page 22: Options Hub (7 rows, max_visible_rows=8 -> 1 subpage)
    ctx.menu.active_page = 22;
    ctx.menu.selected_item = 1;
    require(igm.sync(ctx), "sync page 22 failed");
    require(igm.controller().current_page()->items.size() == 7u &&
                igm.controller().subpage_count() == 1,
            "page 22 must keep all 7 rows on 1 subpage");

    // Page 9: Game Options (3 two-column cyclers)
    ctx.menu.active_page = 9;
    ctx.menu.selected_item = 1;
    ctx.menu.values[9] = {0, 1, 1, 0, 0, 0, 0, 0};
    require(igm.sync(ctx), "sync page 9 failed");
    require(igm.controller().current_page()->items.size() == 3u &&
                igm.controller().current_page()->uses_two_columns(),
            "page 9 must be two-column");
    require(igm.click_action_scancode(1, true) == EnhancedInputProxy::kScanLeft &&
                igm.click_action_scancode(1, false) == EnhancedInputProxy::kScanRight,
            "cycler click left/right scancodes mismatch");

    // Page 7: P1 Key Bindings (8 rows, key_binder + binding_key + conflict)
    ctx.menu.active_page = 7;
    ctx.menu.selected_item = 3;
    ctx.menu.binding_key = true;
    require(igm.sync(ctx), "sync page 7 failed");
    require(igm.controller().current_page()->items.size() == 8u &&
                igm.controller().subpage_count() == 1 &&
                igm.controller().current_page()->items[3].kind == rd::ui::MenuItemKind::key_binder,
            "page 7 must have 8 key_binder rows on 1 subpage");
    require(igm.click_action_scancode(3, true) == EnhancedInputProxy::kScanEnter,
            "key_binder click must map to Enter");
    ctx.menu.binding_key = false;
    ctx.menu.motion.conflict = 1;
    require(igm.sync(ctx) && igm.is_conflict() &&
                !igm.controller().current_page()->info_lines.empty(),
            "conflict state must display info_lines");
    ctx.menu.motion.conflict = 0;

    // Page 12: P1 Setup (7 rows: row 0 text_field, rows 1..3 cycler, rows 4..6 action)
    ctx.menu.active_page = 12;
    ctx.menu.selected_item = 0;
    ctx.menu.editing_name = true;
    require(igm.sync(ctx), "sync page 12 failed");
    const auto& p12 = igm.controller().current_page()->items;
    require(p12.size() == 7u && p12[0].kind == rd::ui::MenuItemKind::text_field &&
                p12[1].kind == rd::ui::MenuItemKind::cycler &&
                p12[4].kind == rd::ui::MenuItemKind::action,
            "page 12 mixed row kinds mismatch");
    require(igm.click_action_scancode(0, false) == EnhancedInputProxy::kScanEnter,
            "text_field click must map to Enter");
    ctx.menu.editing_name = false;

    // Page 0: Confirmation (top_banner + YES/NO)
    ctx.menu.active_page = 0;
    ctx.menu.selected_item = 1;
    require(igm.sync(ctx), "sync page 0 failed");
    require(!igm.controller().current_page()->top_banner.empty() &&
                igm.controller().current_page()->items.size() == 2u,
            "page 0 must have top_banner and 2 items");

    // Page 3: Info notice (info_lines)
    ctx.menu.active_page = 3;
    require(igm.sync(ctx) && igm.is_info_page() &&
                igm.controller().current_page()->info_lines.size() == 4u,
            "page 3 must populate 4 info_lines");

    // Page 18: Race Mode with Championship disabled
    ctx.menu.active_page = 18;
    ctx.menu.championship_enabled = false;
    ctx.menu.selected_item = 1;
    require(igm.sync(ctx) && !igm.item_enabled(0) && igm.item_enabled(1) &&
                igm.click_action_scancode(0, false) == 0,
            "disabled Championship row must be unclickable");

    std::cout << "  [OK] EnhancedInGameMenu (all 25 pages eligibility, sync, conflict, click scancodes)\n";
}

void test_skip_software_race_render() {
    auto setup = [](rd::EngineContext& ctx, bool skip_sw) {
        ctx.services.skip_software_race_render = skip_sw;
        ctx.primary_surface.width = 320;
        ctx.primary_surface.height = 200;
        ctx.primary_surface.pixels.assign(320u * 200u, 0xA5u);
        ctx.sprites.init();
        ctx.fonts.init();
        ctx.lisa.init_rasterizer_bridge(320, 200);
        for (int i = 0; i < 9; ++i) {
            ctx.fonts.fonts[i].in_use = 1;
            ctx.fonts.fonts[i].height = 8;
            ctx.world.hud_fonts[i] = i;
        }
        auto& w = ctx.world;
        w.settings.resolution_mode = 0;
        w.settings.game_mode = 0;
        w.settings.language_id = 0;
        w.raster.width = 320;
        w.raster.height = 200;
        w.raster.layout = 0;
        w.raster.panel_lookup.assign(65536u, 0u);
        w.raster.table.assign(65536u, 0u);
        w.raster.shade.assign(65536u, 0u);
        w.raster.transparency.assign(65536u, 0u);
        w.raster.small_panel.assign(123u * 139u, 0u);
        w.raster.normal_panel.assign(227u * 271u, 0u);
        w.raster.signs[0].assign(56u * 56u, 0u);
        w.raster.result_sprites = std::make_unique<rd::gfx::SpriteAtlas>();
        w.raster.result_sprites->init();
        w.racers.resize(1);
        w.physics.resize(1);
        w.cameras.resize(1);
        w.players.resize(1);
        w.scene.arrows.resize(1);
        w.timing.delta = 0.028;
        w.timing.countdown = 60.0;
        w.timing.elapsed = 1.5;
        w.timing.finish = 10.0;
        w.ai_random = 0x12345678u;
        auto& r = w.racers[0];
        r.rpm = 4200.0;
        r.needle_angle = 45.0;
        r.gear = 2;
        r.gear_frame = 1.0;
        r.turbo_active = 1;
        r.turbo_charge = 0.7;
        r.turbo_flash = 3;
        r.yaw = 0.0;
        r.road_section_index = 0;
        w.cameras[0].height_offset = 12.0;
        w.physics[0].speed = 32.0;
        w.track.attributes.resize(1);
        w.track.attributes[0].byte_24_31 = 3;
        w.track.sequence.resize(1);
        w.track.sequence[0].forward.placement = 0;
        w.track.sequence[0].forward.angle = 0.0;
        w.timing.countdown = -1.0;
        w.raster.set_viewports(0, false);
    };

    rd::EngineContext ctx_ref, ctx_skip;
    setup(ctx_ref, false);
    setup(ctx_skip, true);
    rd::Engine eng_ref(ctx_ref), eng_skip(ctx_skip);

    const rd::gfx::LisaRasterContext frame_ref{
        ctx_ref.primary_surface.pixels, ctx_ref.world.raster.viewports[0],
        ctx_ref.world.raster.table, ctx_ref.world.raster.shade,
        ctx_ref.world.raster.panel_lookup, ctx_ref.world.raster.transparency};
    const rd::gfx::LisaRasterContext frame_skip{
        ctx_skip.primary_surface.pixels, ctx_skip.world.raster.viewports[0],
        ctx_skip.world.raster.table, ctx_skip.world.raster.shade,
        ctx_skip.world.raster.panel_lookup, ctx_skip.world.raster.transparency};

    require(eng_ref.draw_hud(0, frame_ref), "ref draw_hud failed");
    require(eng_skip.draw_hud(0, frame_skip), "skip draw_hud failed");

    const auto& rr = ctx_ref.world.racers[0];
    const auto& rs = ctx_skip.world.racers[0];
    require(rr.needle_angle == rs.needle_angle, "needle_angle mismatch");
    require(rr.gear_frame == rs.gear_frame, "gear_frame mismatch");
    require(rr.turbo_flash == rs.turbo_flash, "turbo_flash mismatch");
    require(rr.turbo_icon == rs.turbo_icon, "turbo_icon mismatch");
    require(rr.start_panel == rs.start_panel, "start_panel mismatch");
    require(rr.sign_tile == rs.sign_tile, "sign_tile mismatch");
    require(rr.wrong_way_timer == rs.wrong_way_timer, "wrong_way_timer mismatch");
    require(ctx_ref.world.ai_random == ctx_skip.world.ai_random, "ai_random mismatch");
    require(std::memcmp(&ctx_ref.world.finish_hud, &ctx_skip.world.finish_hud,
                        sizeof(RdFinishHud)) == 0,
            "finish_hud mismatch");
    for (rd::u8 px : ctx_skip.primary_surface.pixels) {
        require(px == 0xA5u, "skip draw_hud modified primary_surface");
    }

    // Pursuit last-place warning still fires when skipping software draw.
    rd::EngineContext ctx_pursue;
    setup(ctx_pursue, true);
    ctx_pursue.world.settings.game_mode = 3;
    ctx_pursue.world.pursuit.remaining = 0;
    ctx_pursue.world.racers[0].current_standing_rank = 0;
    rd::Engine eng_pursue(ctx_pursue);
    const rd::gfx::LisaRasterContext frame_pursue{
        ctx_pursue.primary_surface.pixels, ctx_pursue.world.raster.viewports[0],
        ctx_pursue.world.raster.table, ctx_pursue.world.raster.shade,
        ctx_pursue.world.raster.panel_lookup, ctx_pursue.world.raster.transparency};
    require(eng_pursue.draw_hud(0, frame_pursue), "pursuit skip draw_hud failed");
    require(std::string_view(ctx_pursue.world.notifications[0].text) == "WARNING, YOU'RE LAST!",
            "pursuit last-place notification missing");
    for (rd::u8 px : ctx_pursue.primary_surface.pixels) {
        require(px == 0xA5u, "pursuit skip draw_hud modified primary_surface");
    }

    // render_grid projection_mode parity across tracks 0..6 and boundary sections.
    struct Case { int track; int section; int init_proj; };
    const Case cases[] = {
        {0, 0x25, 0}, {0, 0x80, 0}, {0, 0x10, 0x1e},
        {1, -0x75, 0}, {1, 0, 0x1e},
        {2, 0x10, 7},
        {3, 0x10, 0}, {3, 0xc0, 0}, {3, 0x50, 0x19},
        {4, 0x0a, 0}, {4, 0x20, 0x23},
        {5, 0x20, 0}, {5, 0x50, 0x1e},
        {6, 0x20, 9},
    };
    for (const auto& c : cases) {
        rd::EngineContext a, b;
        setup(a, false);
        setup(b, true);
        a.world.track.index = c.track;
        b.world.track.index = c.track;
        a.world.racers[0].road_section_index = c.section;
        b.world.racers[0].road_section_index = c.section;
        a.lisa.camera.projection_mode = c.init_proj;
        b.lisa.camera.projection_mode = c.init_proj;
        const int ref_proj = a.world.raster.draw_background(
            a.primary_surface.pixels, c.track, c.section, false, c.init_proj);
        rd::Engine eb(b);
        require(eb.render_grid(0), "skip render_grid failed");
        require(b.lisa.camera.projection_mode == ref_proj,
                "projection_mode mismatch for track " + std::to_string(c.track));
        for (rd::u8 px : b.primary_surface.pixels) {
            require(px == 0xA5u, "skip render_grid modified primary_surface");
        }
    }

    // Results-page skip_software_race_render: skips software 3D while rendering results board
    // onto a zero-cleared primary_surface using exact un-blended source palette indices.
    {
        rd::EngineContext ctx_res;
        setup(ctx_res, true);
        ctx_res.menu_graphics.lookup.assign(65536u, 0u);
        ctx_res.menu_graphics.panel_tiles.assign(37720u, 0x33u);
        auto& w = ctx_res.world;
        w.results.page = 1;
        w.results.visible = true;
        w.results.revealed = 1;
        w.results.reveal_width = 160;
        w.racers[0].has_quit_or_finished = 1;
        w.racers[0].finish_position = 1;
        w.racers[0].race_time_snapshot = 42.5;
        w.players[0].car_model_id = 0;
        w.players[0].driver_name = {'A', 'B', 'C', 0};
        ctx_res.lisa.draw_commands.clear();
        rd::Engine eng_res(ctx_res);
        require(eng_res.render_race_frame(false), "skip results render_race_frame failed");
        require(ctx_res.lisa.draw_commands.empty(), "skip results invoked software lisa3d");
        require(ctx_res.primary_surface.pixels[0] == 0u,
                "skip results did not zero-clear background pixels");
        std::size_t nonzero = 0;
        for (rd::u8 px : ctx_res.primary_surface.pixels) {
            if (px != 0u) ++nonzero;
        }
        require(nonzero > 0u, "skip results did not draw results board pixels");
    }

    std::cout << "  [OK] skip_software_race_render (HUD state parity, pursuit notice, projection mode, results)\n";
}

void test_skip_software_menu_3d() {
    rd::EngineContext ctx;
    require(!ctx.services.skip_software_menu_3d, "skip_software_menu_3d defaults false");
    require(!ctx.menu_graphics.gpu_menu_active, "gpu_menu_active defaults false");
    require(ctx.menu_graphics.panel_rect == std::array<rd::i32, 4>{0, 0, 320, 200},
            "panel_rect default mismatch");
    rd::MenuModels models;
    require(models.pass_offsets == std::array<rd::u32, 4>{0, 0, 0, 0},
            "pass_offsets default mismatch");
    rd::gfx::MenuBackdrop backdrop;
    require(backdrop.packets().empty(), "backdrop packets empty by default");
    require(backdrop.shade().empty(), "backdrop shade empty by default");
    require(backdrop.transparent().empty(), "backdrop transparent empty by default");
    require(backdrop.textures().sheets.empty(), "backdrop textures empty by default");
    std::cout << "  [OK] skip_software_menu_3d defaults and MenuBackdrop accessors\n";
}

} // namespace

int main() {
    try {
        ScopedTempDir tmp("suite");
        test_enhanced_clock();
        test_video_proxy();
        test_input_proxy();
        test_free_camera_controller();
        test_settings_menu_and_btz_safety(tmp.path);
        test_network_dialog_state();
        test_enhanced_in_game_menu();
        test_engine_page_10_intercept();
        test_lut_blend_fitter();
        test_lisa_projection_64bit();
        test_track_seam_stitcher();
        test_original_btz_preserved_during_enhanced_race();
        test_interpolation_math_and_snapping();
        test_physics_determinism_original_vs_enhanced();
        test_skip_software_race_render();
        test_skip_software_menu_3d();
        std::cout << "rd_enhanced_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_enhanced_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
