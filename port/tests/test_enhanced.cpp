#include "../apps/racing_dynamite/profile.hpp"
#include "headless_backend.hpp"
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/hal/game_time.h>
#include <rd/enhanced/audio_override_vfs.hpp>
#include <rd/enhanced/custom_session.hpp>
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
#include <rd/enhanced/track_overlay_vfs.hpp>
#include <rd/enhanced/track_seam_stitcher.hpp>
#include <sndfile.h>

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

void test_shared_display_preferences() {
    ScopedTempDir tmp("original_display");
    rd::sdl::Profile original(tmp.path);
    rd::EngineContext ctx;
    rd::Engine engine(ctx);
    require(engine.init());
    ctx.menu.values[10][0] = 2;
    ctx.menu.values[10][1] = 1;
    original.store(engine);
    rd::sdl::Profile enhanced(tmp.path);
    enhanced.load(engine);
    enhanced.preserve_original_display(ctx.menu);
    ctx.world.settings = ctx.menu.apply_settings();
    ctx.world.settings.resolution_mode = 0;
    ctx.world.settings.screen_size = 0;
    ctx.world.racers.resize(1);
    require(ctx.menu.sync_race_settings(ctx.world));
    ctx.world.settings.track_records[0][0].times[0] = 12345;
    ctx.menu.sync_records(ctx.world.settings);
    enhanced.store(engine);
    require(ctx.menu.values[10][0] == 0 && ctx.menu.values[10][1] == 3,
            "saving the shared profile changed the live Enhanced display");
    original.load(engine);
    const auto& saved = ctx.menu.saved_settings();
    require(saved.resolution_mode == 2 && saved.screen_size == 2 && saved.menu_lap_count == 1,
            "Enhanced teardown overwrote Original display values");
    require(saved.track_records[0][0].times[0] == 12345, "shared record was lost");
    engine.shutdown();
}

void test_enhanced_clock() {
    using rd::enhanced::tick_mode;
    using rd::enhanced::TickMode;
    for (bool paused : {false, true}) {
        for (bool settings : {false, true}) {
            for (bool focus : {false, true}) {
                require(tick_mode(true, true, paused, settings, focus) == TickMode::race,
                        "LAN race must keep stepping with any local overlay");
                const auto local = settings || !focus ? TickMode::frozen :
                                   paused ? TickMode::local_pause : TickMode::race;
                require(tick_mode(false, true, paused, settings, focus) == local,
                        "local race time or pause controls gated incorrectly");
            }
        }
    }
    require(tick_mode(false, false, false, false, true) == TickMode::realtime);
    require(tick_mode(true, false, false, true, false) == TickMode::realtime);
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

    std::cout << "  [OK] EnhancedClock 28 ms stepping, catch-up cap, alpha, and freeze\n";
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

    // A LAN race keeps polling the core while the window is inactive.
    upstream.push_key({200, true});
    proxy.poll();
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && ev.pressed);
    proxy.inject_key_tap(28);
    proxy.set_window_active(false);
    require(!proxy.is_key_held(200) && !proxy.axes(0).present);
    require(proxy.pop_key_event(ev) && ev.pc_scancode == 200 && !ev.pressed);
    require(!proxy.pop_key_event(ev), "focus loss must discard pending menu taps");
    proxy.set_settings_open(true);
    proxy.set_window_active(true);
    require(!proxy.axes(0).present, "returning focus must not unblock Settings");
    proxy.set_settings_open(false);
    require(proxy.axes(0).present);

    std::cout << "  [OK] EnhancedInputProxy F2 intercept, legacy key block, F12 pass, release & inject\n";
}

void test_settings_menu_and_btz_safety(const std::filesystem::path& tmp) {
    using rd::enhanced::HdFonts;
    rd::enhanced::EnhancedSettingsMenu menu;
    rd::enhanced::EnhancedConfig cfg{};
    require(cfg.procedural_chrome, "HD CHROME must default to ON");
    require(cfg.hd_fonts == HdFonts::auto_select && cfg.use_hd_fonts(),
            "HD FONTS must default to AUTO with HD CHROME enabled");
    require(cfg.enabled_packs.empty(), "installed packs must be opt-in");
    cfg.enabled_packs = {"z_base", "a_override"};
    menu.open(cfg, false, false, {}, {}, {}, true);
    require(menu.current_page_id() == "hub", "settings menu must open on hub page");
    require(menu.row_count() == 8 && menu.controller().subpage_count() == 1,
            "hub page must have 8 rows on one page");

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

    // Enter GRAPHICS and change all nine options across both subpages.
    require(menu.enter_page("graphics") && menu.row_count() == 10 &&
                menu.controller().subpage_count() == 2,
            "graphics page must have 10 rows split across 2 subpages");
    require(menu.row_label(4) == "HD CHROME" && menu.row_value(4) == "ON");
    require(menu.row_label(5) == "HD FONTS" && menu.row_value(5) == "AUTO");
    require(menu.row_label(6) == "HD TEXTURES" && menu.row_value(6) == "ON");
    require(menu.row_label(7) == "3DFX EFFECTS" && menu.row_value(7) == "AUTO");
    require(menu.row_label(8) == "3D TEX FILTER" && menu.row_value(8) == "AUTO");
    require(menu.row_label(9) == "BACK");
    for (int row = 0; row < 5; ++row) {
        menu.select_row(row);
        r = menu.handle_input(rd::enhanced::MenuInput::right);
        require(r.live_apply, "graphics row live_apply failed: " + menu.row_label(row));
    }
    require(!menu.working_config().procedural_chrome && menu.row_value(4) == "OFF" &&
                !menu.working_config().use_hd_fonts(),
            "AUTO fonts must switch off with HD CHROME");
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && menu.working_config().procedural_chrome && menu.row_value(4) == "ON" &&
                menu.working_config().use_hd_fonts(),
            "AUTO fonts must switch back on with HD CHROME");
    menu.select_row(6);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && !menu.working_config().hd_textures && menu.row_value(6) == "OFF",
            "HD TEXTURES toggle must switch off");
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && menu.working_config().hd_textures && menu.row_value(6) == "ON",
            "HD TEXTURES toggle must switch back on");
    menu.select_row(5);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.row_value(5) == "OFF" &&
                menu.working_config().hd_fonts == HdFonts::lft && !menu.working_config().use_hd_fonts(),
            "HD FONTS OFF must select LFT text with HD CHROME enabled");
    menu.select_row(4);
    menu.handle_input(rd::enhanced::MenuInput::left);
    menu.select_row(5);
    r = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(r.live_apply && menu.row_value(5) == "ON" &&
                menu.working_config().hd_fonts == HdFonts::beveled_ttf &&
                !menu.working_config().procedural_chrome && menu.working_config().use_hd_fonts(),
            "HD FONTS ON must select beveled text with HD CHROME disabled");
    require(menu.working_config().menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::aspect_4_3,
            "backdrop aspect cycle mismatch");
    menu.select_row(7);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && r.notice_text.empty() && menu.row_value(7) == "ON" &&
                menu.working_config().tfx_effects == rd::enhanced::TfxEffectsMode::on,
            "3DFX EFFECTS ON failed when .TFX is available");
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.row_value(7) == "OFF" &&
                menu.working_config().tfx_effects == rd::enhanced::TfxEffectsMode::off,
            "3DFX EFFECTS OFF failed");
    menu.select_row(8);
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.row_value(8) == "NEAREST" &&
                menu.working_config().texture_filter_3d == rd::enhanced::TextureFilter3D::nearest,
            "3D TEX FILTER NEAREST failed");
    r = menu.handle_input(rd::enhanced::MenuInput::right);
    require(r.live_apply && menu.row_value(8) == "BILINEAR" &&
                menu.working_config().texture_filter_3d == rd::enhanced::TextureFilter3D::bilinear,
            "3D TEX FILTER BILINEAR failed");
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

    // Reset Defaults confirm_action on hub row 6: NO cancels, YES resets & saves
    require(menu.current_page_id() == "hub");
    menu.select_row(6);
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
    require(r.live_apply && r.save_requested && menu.working_config() == cfg,
            "reset_defaults YES must reset settings, preserve pack selection and request save");
    require(menu.working_config().repair_track_seams, "repair_track_seams must default to true");
    require(menu.working_config().tfx_effects == rd::enhanced::TfxEffectsMode::auto_select &&
                menu.working_config().texture_filter_3d ==
                    rd::enhanced::TextureFilter3D::auto_select,
            "reset_defaults must restore 3DFX EFFECTS and 3D TEX FILTER to AUTO");

    // Verify missing-.TFX notice when selecting 3DFX EFFECTS = ON without a .TFX patch.
    {
        rd::enhanced::EnhancedSettingsMenu no_tfx_menu;
        no_tfx_menu.open(cfg, false, false, {}, {}, {}, false);
        require(no_tfx_menu.enter_page("graphics"), "enter graphics failed (no tfx)");
        no_tfx_menu.select_row(7);
        const auto nr = no_tfx_menu.handle_input(rd::enhanced::MenuInput::right);
        require(nr.live_apply &&
                    no_tfx_menu.working_config().tfx_effects == rd::enhanced::TfxEffectsMode::on &&
                    nr.notice_text == "NO .TFX PATCH INSTALLED - USING SOFTWARE SHADING",
                "missing-.TFX notice did not trigger when setting 3DFX EFFECTS to ON");
    }

    // Asset Packs subpage: toggle, reorder, live reload, rescan, and empty-state banner.
    {
        rd::enhanced::EnhancedSettingsMenu pack_menu;
        rd::enhanced::EnhancedConfig pcfg{};
        pcfg.enabled_packs = {"alpha"};
        std::vector<rd::enhanced::PackMenuEntry> packs = {
            {"alpha", "Alpha Pack", true, false, 12},
            {"beta", "Beta Pack", false, false, 5},
            {"cli_top", "CLI Top", false, true, 1},
        };
        pack_menu.open(pcfg, false, false, packs);
        pack_menu.select_row(4);
        r = pack_menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(r.page_changed && pack_menu.current_page_id() == "asset_packs",
                "hub row 4 must enter asset_packs");
        require(pack_menu.row_count() == 5, "expected 2 installed + 1 cli + reload + back");
        require(pack_menu.row_label(0) == "ALPHA PACK" && pack_menu.row_value(0) == "ON");
        require(pack_menu.row_label(1) == "BETA PACK" && pack_menu.row_value(1) == "OFF");
        require(pack_menu.row_label(2) == "CLI TOP" && pack_menu.row_value(2) == "CLI" &&
                    !pack_menu.row_enabled(2),
                "CLI pack row must be read-only");
        // Toggle beta ON
        pack_menu.select_row(1);
        r = pack_menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(r.packs_changed && r.save_requested &&
                    pack_menu.working_config().enabled_packs ==
                        std::vector<std::string>({"alpha", "beta"}),
                "toggling beta ON must append it to enabled_packs");
        // Reorder beta UP above alpha via Left
        r = pack_menu.handle_input(rd::enhanced::MenuInput::left);
        require(r.packs_changed && r.save_requested && pack_menu.selected_row() == 0 &&
                    pack_menu.working_config().enabled_packs ==
                        std::vector<std::string>({"beta", "alpha"}),
                "reordering beta up must update enabled_packs order");
        // Reload packs action
        pack_menu.select_row(3);
        r = pack_menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(r.reload_packs_requested, "reload_packs row must request reload");
        // Rescan adds gamma while staying on asset_packs
        packs.push_back({"gamma", "Gamma Pack", true, false, 3});
        pack_menu.set_available_packs(packs);
        require(pack_menu.current_page_id() == "asset_packs" && pack_menu.row_count() == 6,
                "set_available_packs must refresh asset_packs in place");
        // Empty pack list shows top banner + reload + back
        rd::enhanced::EnhancedSettingsMenu empty_menu;
        empty_menu.open(rd::enhanced::EnhancedConfig{}, false, false, {});
        require(empty_menu.enter_page("asset_packs") && empty_menu.row_count() == 2 &&
                    empty_menu.controller().current_page()->top_banner == "NO PACKS FOUND",
                "empty pack manager must show NO PACKS FOUND banner");
    }

    // Verify explicit OFF values persist independently of HD CHROME.
    {
        rd::enhanced::EnhancedConfig seam_cfg{};
        seam_cfg.repair_track_seams = false;
        seam_cfg.hd_fonts = HdFonts::lft;
        const auto cfg_path = tmp / "seam_roundtrip.json";
        std::string err;
        require(rd::enhanced::save_enhanced_config(cfg_path, seam_cfg, &err),
                "save_enhanced_config failed: " + err);
        rd::enhanced::EnhancedConfig loaded{};
        require(rd::enhanced::load_enhanced_config(cfg_path, loaded, &err),
                "load_enhanced_config failed: " + err);
        require(!loaded.repair_track_seams, "repair_track_seams=false must round-trip via JSON");
        require(loaded.hd_fonts == HdFonts::lft && !loaded.use_hd_fonts(),
                "hd_fonts=lft must round-trip via JSON");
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
    ext.config().procedural_chrome = false;
    ext.config().hd_fonts = HdFonts::beveled_ttf;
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
    require(!reloaded.procedural_chrome, "procedural_chrome=false must persist in enhanced.json");
    require(reloaded.hd_fonts == HdFonts::beveled_ttf && reloaded.use_hd_fonts(),
            "hd_fonts=beveled_ttf must persist in enhanced.json");
    require(reloaded.enabled_packs == cfg.enabled_packs,
            "enabled_packs must preserve user priority order in enhanced.json");
    require(read_all_bytes(tmp / "IGN_WIN.BTZ") == btz_before, "IGN_WIN.BTZ modified by Enhanced save");

    // Older profiles can omit graphics options and include the legacy menu_ui_mode.
    {
        const auto legacy_path = tmp / "legacy_enhanced.json";
        std::ofstream out(legacy_path);
        out << "{\n  \"display_mode\": \"windowed\",\n  \"menu_ui_mode\": \"original\"\n}\n";
        out.close();
        rd::enhanced::EnhancedConfig legacy_cfg{};
        legacy_cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::aspect_4_3;
        legacy_cfg.procedural_chrome = false;
        legacy_cfg.hd_fonts = HdFonts::lft;
        legacy_cfg.enabled_packs = cfg.enabled_packs;
        require(rd::enhanced::load_enhanced_config(legacy_path, legacy_cfg, &err), err);
        require(legacy_cfg.enabled_packs.empty(), "missing enabled_packs must default to an empty list");
        require(legacy_cfg.procedural_chrome, "missing procedural_chrome must default to true");
        require(legacy_cfg.hd_fonts == HdFonts::auto_select && legacy_cfg.use_hd_fonts(),
                "missing hd_fonts must default to AUTO");
        require(legacy_cfg.menu_backdrop_aspect == rd::enhanced::MenuBackdropAspect::cover,
                "missing menu_backdrop_aspect must default to cover");

        std::ofstream(legacy_path) << R"({"hd_fonts":"unknown","procedural_chrome":false})";
        require(rd::enhanced::load_enhanced_config(legacy_path, legacy_cfg, &err), err);
        require(legacy_cfg.hd_fonts == HdFonts::auto_select && !legacy_cfg.use_hd_fonts(),
                "unknown hd_fonts must fall back to AUTO");

        std::ofstream(legacy_path) << R"({"enabled_packs":["z_base",false,42,"a_override"]})";
        require(rd::enhanced::load_enhanced_config(legacy_path, legacy_cfg, &err), err);
        require(legacy_cfg.enabled_packs == cfg.enabled_packs,
                "ignore non-string pack entries without dropping other IDs");
    }

    // Back (hub row 7) closes menu and saves if dirty
    menu.select_row(7);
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

        // Particle slot reuse with changed kind/lifetime signature must snap even when age=prev_age+1;
        // same signature advancing by 2 ticks must interpolate smoothly.
        auto curr_reuse = prev;
        curr_reuse.objects[1].position = {30, 20, 30};
        curr_reuse.objects[1].aux_state = static_cast<rd::i32>(6u | (1u << 16) | (10u << 20));
        interp.set_snapshots_for_test(prev, curr_reuse);
        require(std::abs(interp.interpolated_object(1, 0.5).position[0] - 30.0) < 1e-9,
                "reused particle slot with different signature must snap");

        auto curr_age2 = prev;
        curr_age2.objects[1].position = {30, 20, 30};
        curr_age2.objects[1].aux_state = 7; // prev_age + 2, same signature
        interp.set_snapshots_for_test(prev, curr_age2);
        require(std::abs(interp.interpolated_object(1, 0.5).position[0] - 20.0) < 1e-9,
                "particle advancing by 2 ticks must interpolate smoothly");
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
    int skipped_frames = 0;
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
        enh.ctx.services.skip_software_race_render =
            rd::enhanced::EnhancedVideoProxy::can_skip_race_raster(enh.ctx);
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
        // Exercise both directions of the live Classic switch against the
        // software baseline, including restoration of render-only grid links.
        enh.ctx.services.skip_software_race_render =
            (step < 60 || step >= 90) &&
            rd::enhanced::EnhancedVideoProxy::can_skip_race_raster(enh.ctx);
        if (enh.ctx.services.skip_software_race_render) ++skipped_frames;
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

        // Sample four read-only render poses per 28 ms simulation step.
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

    require(skipped_frames > 0, "no active GPU-only race ticks were exercised");
    require(orig.ctx.world.replay.captured.size() == enh.ctx.world.replay.captured.size() &&
                orig.ctx.world.replay.captured.size() > 50,
            "captured ghost record count diverged or too small: " +
                std::to_string(orig.ctx.world.replay.captured.size()));
    require(orig.engine.export_trial() == enh.engine.export_trial(),
            "exported .GST bytes diverged between software and interpolated runs");
    require(peak_speed > 5.0, "car must actually accelerate during determinism test (peak_speed=" +
                                  std::to_string(peak_speed) + ")");

    std::cout << "  [OK] Physics determinism: software and interpolated runs bit-for-bit identical (150 driving steps, peak_speed="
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

void test_delayed_car_click() {
    using namespace rd::enhanced;
    PendingMenuAction pending{17, -1, EnhancedInputProxy::kScanEnter};
    rd::MenuState menu;
    menu.active_page = 17;
    require(pending.next_scan(menu, true) == 0);
    menu.active_page = 16;
    require(pending.next_scan(menu, false) == 0 && pending.page == -1,
            "a queued click crossed a page change");
    if (!std::filesystem::is_directory("build/port-assets/data")) return;

    EnhancedClock clock;
    EnhancedVideoProxy video;
    rd::headless::HeadlessInputSource raw;
    EnhancedInputProxy input(raw);
    rd::headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.vfs = &files;
    rd::Engine engine(ctx);
    require(engine.init());
    ctx.intro.requested = false;
    auto step = [&] {
        if (const auto scan = pending.next_scan(ctx.menu, input.has_injected_events())) {
            input.inject_key_tap(scan);
        }
        clock.advance_realtime_ns(16'000'000);
        require(engine.tick(), "car selection menu tick failed");
    };
    for (int i = 0; i < 12; ++i) step();
    for (const auto scan : {28, 28, 208, 28}) {
        input.inject_key_tap(scan);
        step();
        step();
    }
    require(ctx.menu.active_page == 17, "failed to enter car selection");
    auto click = [&](float x) {
        pending = {ctx.menu.active_page, -1,
                   EnhancedInGameMenu::hit_test_car_select_click(160, 0, 960, 720, x, 520)};
    };
    click(900);
    for (int i = 0; i < 7; ++i) step();
    require(ctx.menu.control_delay > 0 && !input.has_injected_events());
    click(640);
    for (int i = 0; i < 25; ++i) step();
    require(ctx.menu.active_page == 15 && pending.page == -1,
            "a quick confirmation click must survive the car change delay");
    engine.shutdown();
}

void test_menu_wipe() {
    using namespace rd::enhanced;
    rd::EngineContext ctx{};
    ctx.game.menu_state = 1;
    ctx.menu.active_page = 24;
    auto wipe = menu_wipe_for_frame(MenuWipe::pending_startup, ctx, true);
    require(wipe == MenuWipe::pending_startup, "language selection must wait for Main");

    // Skip the movie, then enter Play while the software menu is fading in.
    ctx.menu.active_page = 23;
    ctx.intro.elapsed = 1278.0;
    wipe = menu_wipe_for_frame(wipe, ctx, false);
    require(wipe == MenuWipe::pending_startup, "intro fade must wait for the HD frame");
    ctx.menu.active_page = 18;
    wipe = menu_wipe_for_frame(wipe, ctx, false);
    require(wipe == MenuWipe::none, "entering Play during the fade must skip the wipe");
    ctx.intro.elapsed = 0.0;
    wipe = menu_wipe_for_frame(wipe, ctx, true);
    ctx.menu.active_page = 23;
    require(menu_wipe_for_frame(wipe, ctx, true) == MenuWipe::none,
            "Back must not start a skipped wipe");

    wipe = menu_wipe_for_frame(MenuWipe::pending_startup, ctx, true);
    require(wipe == MenuWipe::startup, "first Main frame must start the wipe");
    ctx.menu.active_page = 18;
    wipe = menu_wipe_for_frame(wipe, ctx, true);
    require(wipe == MenuWipe::none, "startup wipe must stop on leaving Main");
    require(menu_wipe_for_frame(MenuWipe::toggle, ctx, true) == MenuWipe::toggle,
            "manual graphics switches must still work in submenus");
    ctx.menu.active_page = 23;
    require(menu_wipe_for_frame(wipe, ctx, true) == MenuWipe::none,
            "Back must not restart an interrupted wipe");
    ctx.game.race_load_stage = 2;
    require(menu_wipe_for_frame(MenuWipe::pending_startup, ctx, false) == MenuWipe::none,
            "a direct race launch must skip the startup wipe");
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

    // supports_page across all 25 pages (Phase 1 + Phase 2: 0..23 true, 24 false)
    for (rd::i32 p = 0; p < 25; ++p) {
        ctx.menu.active_page = p;
        const bool expected = (p >= 0 && p <= 23);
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

    // Page 15: Track Select (7 tracks, custom_left_x=42, courses beyond course_count disabled)
    ctx.menu.active_page = 15;
    ctx.menu.selected_item = 0;
    ctx.menu.selections[18] = 1;
    ctx.menu.codes = {};
    require(igm.sync(ctx) && igm.is_track_select_page(), "sync page 15 failed");
    require(igm.controller().current_page()->items.size() == 7u &&
                igm.controller().current_page()->custom_left_x == 42 &&
                igm.controller().current_page()->custom_base_y == 122,
            "page 15 layout mismatch");
    require(igm.item_enabled(0) && !igm.item_enabled(6),
            "page 15 must disable locked tracks beyond course_count()");

    // Pages 16 & 17: Car Select (empty items, split-screen prompt)
    ctx.menu.active_page = 17;
    ctx.menu.selections[23] = 1;
    ctx.menu.selections[20] = 0;
    require(igm.sync(ctx) && igm.is_car_select_page() &&
                igm.controller().current_page()->items.empty() &&
                !igm.controller().current_page()->footer_hint.empty(),
            "page 17 car select sync mismatch");
    ctx.menu.active_page = 16;
    require(igm.sync(ctx) && igm.is_car_select_page(), "page 16 car select sync mismatch");

    // Car Select mouse hit-test zones (left/center/right circles on 480x360 inside 1280x720)
    require(EnhancedInGameMenu::hit_test_car_select_click(160, 0, 960, 720, 380.0f, 520.0f) ==
                EnhancedInputProxy::kScanLeft,
            "car select left circle hit_test mismatch");
    require(EnhancedInGameMenu::hit_test_car_select_click(160, 0, 960, 720, 640.0f, 520.0f) ==
                EnhancedInputProxy::kScanEnter,
            "car select center circle hit_test mismatch");
    require(EnhancedInGameMenu::hit_test_car_select_click(160, 0, 960, 720, 900.0f, 520.0f) ==
                EnhancedInputProxy::kScanRight,
            "car select right circle hit_test mismatch");
    require(EnhancedInGameMenu::hit_test_car_select_click(160, 0, 960, 720, 640.0f, 100.0f) == 0,
            "car select outside click must return 0");

    // Page 21: Best Times (2 cyclers + 5x3 table_rows)
    ctx.menu.active_page = 21;
    ctx.menu.selected_item = 0;
    ctx.menu.values[21] = {0, 0, 0, 0, 0, 0, 0, 0};
    require(igm.sync(ctx), "sync page 21 failed");
    require(igm.controller().current_page()->items.size() == 2u &&
                igm.controller().current_page()->table_rows.size() == 5u &&
                igm.controller().current_page()->uses_two_columns(),
            "page 21 best times layout mismatch");

    // Page 14: Multiplayer Lobby (waiting bottom_banner vs host-ready clickable item)
    ctx.menu.active_page = 14;
    ctx.menu.session = {};
    ctx.menu.session.mode = 4;
    ctx.menu.session.stage = 0;
    require(igm.sync(ctx) && igm.is_lobby_page() &&
                !igm.controller().current_page()->show_logo &&
                !igm.controller().current_page()->top_banner.empty() &&
                !igm.controller().current_page()->header_label.empty() &&
                !igm.controller().current_page()->header_value.empty() &&
                igm.controller().current_page()->items.empty() &&
                !igm.controller().current_page()->bottom_banner.empty(),
            "page 14 lobby waiting sync mismatch");
    ctx.menu.session.mode = 3;
    ctx.menu.session.peers = 1;
    require(igm.sync(ctx) && igm.controller().current_page()->items.size() == 1u &&
                igm.controller().current_page()->bottom_banner.empty() &&
                igm.click_action_scancode(0, false) == EnhancedInputProxy::kScanEnter,
            "page 14 host-ready lobby must expose clickable start action");

    std::cout << "  [OK] EnhancedInGameMenu (Phase 1+2 pages 0..23, sync, conflict, car select hit-test, click scancodes)\n";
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

    // Paused skip_software_race_render: skips software 3D, pause.backdrop copy, and present_primary_surface,
    // while drawing un-blended pause overlay pixels onto a zero-cleared primary_surface.
    {
        std::error_code ec;
        if (std::filesystem::is_directory("build/port-assets/data", ec)) {
            rd::enhanced::EnhancedClock clock;
            rd::enhanced::EnhancedVideoProxy video;
            int present_count = 0;
            video.set_on_present([&](const rd::enhanced::CapturedFrame&) { ++present_count; });
            rd::headless::HeadlessInputSource raw_input;
            rd::enhanced::EnhancedInputProxy input(raw_input);
            rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
            rd::EngineContext ctx;
            ctx.services.clock = &clock;
            ctx.services.video = &video;
            ctx.services.input = &input;
            ctx.services.vfs = &vfs;
            ctx.services.skip_software_race_render = true;
            rd::Engine engine(ctx);
            require(engine.init(), "paused skip init failed");
            ctx.intro.requested = false;
            for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "paused skip menu init failed: " + ctx.world.load_error);
            }
            ctx.menu.selections[23] = 0;
            ctx.menu.selections[18] = 2; // time trial
            ctx.menu.selections[15] = 0; // CANADA
            ctx.menu.values[10][0] = 0;
            ctx.menu.values[10][1] = 3;
            ctx.menu.pending_callback = 2;
            ctx.menu.transition_timers[1] = 28.8;
            for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
                clock.advance_realtime_ns(16'000'000ull);
                require(engine.tick(), "paused skip race load failed: " + ctx.world.load_error);
            }
            require(ctx.game.in_race != 0, "paused skip did not enter race");
            for (int i = 0; i < 300 && (!ctx.world.timing.active || ctx.world.timing.countdown >= 0.0); ++i) {
                clock.advance_one_race_step();
                require(engine.tick(), "paused skip countdown failed: " + ctx.world.load_error);
            }
            require(ctx.world.timing.active && ctx.world.timing.countdown < 0.0,
                    "paused skip race did not become active");

            ctx.lisa.draw_commands.clear();
            raw_input.push_key({25, true}); // P -> Pause
            clock.advance_one_race_step();
            require(engine.tick(), "paused skip press P failed: " + ctx.world.load_error);
            raw_input.push_key({25, false});
            clock.advance_one_race_step();
            require(engine.tick(), "paused skip release P failed: " + ctx.world.load_error);
            require(ctx.platform.race_paused == 1, "expected race_paused == 1 after P");
            require(ctx.lisa.draw_commands.empty(), "paused skip invoked software lisa3d");
            require(ctx.world.pause.backdrop.empty(), "paused skip copied pause.backdrop");

            const int presents_when_paused = present_count;
            for (int i = 0; i < 5; ++i) {
                clock.advance_one_race_step();
                require(engine.tick(), "paused skip steady tick failed: " + ctx.world.load_error);
            }
            require(present_count == presents_when_paused,
                    "paused skip called present_primary_surface while paused");
            require(ctx.lisa.draw_commands.empty(), "paused skip steady tick invoked software lisa3d");
            require(ctx.world.pause.backdrop.empty(), "paused skip steady tick populated pause.backdrop");

            std::size_t zero_px = 0, nonzero_px = 0;
            for (rd::u8 px : ctx.primary_surface.pixels) {
                if (px == 0u) ++zero_px;
                else ++nonzero_px;
            }
            require(zero_px > 30000u, "paused skip did not zero-clear background");
            require(nonzero_px > 0u, "paused skip did not draw pause overlay pixels");
            engine.shutdown();
        }
    }

    std::cout << "  [OK] skip_software_race_render (HUD state parity, pursuit notice, projection mode, results, pause)\n";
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

    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [OK] skip_software_menu_3d defaults and MenuBackdrop accessors (retail assets skipped)\n";
        return;
    }

    // 1. MenuBackdrop::advance(..., skip_raster=true) packet parity & zero software rasterization.
    {
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
        rd::gfx::MenuBackdrop bd_ref, bd_skip;
        require(bd_ref.load(vfs), "bd_ref.load failed");
        require(bd_skip.load(vfs), "bd_skip.load failed");
        require(!bd_skip.textures().sheets.empty(), "backdrop textures sheets empty");
        require(bd_skip.shade().size() == 65536u, "backdrop shade size mismatch");
        require(!bd_skip.transparent().empty(), "backdrop transparent empty");

        std::vector<rd::u8> lut(65536u);
        for (rd::u32 s = 0; s < 256u; ++s) {
            for (rd::u32 d = 0; d < 256u; ++d) {
                lut[(s << 8) | d] = static_cast<rd::u8>(s ? s : d);
            }
        }

        int nonempty_steps = 0;
        for (int step = 0; step < 10; ++step) {
            require(bd_ref.advance(1.0, lut, nullptr, false), "bd_ref.advance failed");
            require(bd_skip.advance(1.0, lut, nullptr, true), "bd_skip.advance failed");
            const auto rp = bd_ref.packets();
            const auto sp = bd_skip.packets();
            require(sp.size() == rp.size(), "backdrop packet count mismatch");
            if (!rp.empty()) ++nonempty_steps;
            for (std::size_t i = 0; i < rp.size(); ++i) {
                const auto& a = rp[i];
                const auto& b = sp[i];
                require(b.opcode == a.opcode, "packet opcode mismatch");
                require(b.payload == a.payload, "packet payload mismatch");
                require(b.shading_word == a.shading_word, "packet shading_word mismatch");
                require(b.sheet == a.sheet, "packet sheet mismatch");
                require(b.page_offset == a.page_offset, "packet page_offset mismatch");
                require(b.mip == a.mip, "packet mip mismatch");
                require(b.expanded_slot == a.expanded_slot, "packet expanded_slot mismatch");
                require(b.lookup == a.lookup, "packet lookup mismatch");
                require(b.bucket == a.bucket, "packet bucket mismatch");
                require(b.uv == a.uv, "packet uv mismatch");
                for (int v = 0; v < 3; ++v) {
                    require(b.vertices[v].x == a.vertices[v].x &&
                                b.vertices[v].y == a.vertices[v].y &&
                                b.vertices[v].depth == a.vertices[v].depth,
                            "packet vertex mismatch");
                }
            }
        }
        require(nonempty_steps >= 3, "expected at least 3 non-empty backdrop packet steps");
        for (rd::u8 px : bd_skip.pixels()) {
            require(px == 0u, "skip_raster backdrop modified pixels");
        }
        bool ref_has_nonzero = false;
        for (rd::u8 px : bd_ref.pixels()) {
            if (px != 0u) {
                ref_has_nonzero = true;
                break;
            }
        }
        require(ref_has_nonzero, "reference backdrop produced no nonzero pixels");
    }

    // 2. Full Engine lockstep parity (skip_software_menu_3d = false vs true).
    struct MenuHarness {
        rd::enhanced::EnhancedClock clock;
        rd::enhanced::EnhancedVideoProxy video;
        rd::headless::HeadlessInputSource raw_input;
        rd::enhanced::EnhancedInputProxy input{raw_input};
        rd::headless::PosixCaseInsensitiveVfs vfs{"build/port-assets/data"};
        rd::EngineContext ctx;
        rd::Engine engine{ctx};
        int present_count = 0;

        explicit MenuHarness(bool skip_3d) {
            video.set_on_present([this](const rd::enhanced::CapturedFrame&) { ++present_count; });
            ctx.services.clock = &clock;
            ctx.services.video = &video;
            ctx.services.input = &input;
            ctx.services.vfs = &vfs;
            ctx.services.skip_software_menu_3d = skip_3d;
            require(engine.init(), "MenuHarness engine.init failed");
            ctx.intro.requested = false;
        }
    };

    MenuHarness ref(false);
    MenuHarness skip(true);

    auto step_both = [&] {
        ref.clock.advance_realtime_ns(16'000'000ull);
        skip.clock.advance_realtime_ns(16'000'000ull);
        require(ref.engine.tick(), "ref engine.tick failed: " + ref.ctx.world.load_error);
        require(skip.engine.tick(), "skip engine.tick failed: " + skip.ctx.world.load_error);
    };
    auto tap_both = [&](rd::u8 scan) {
        ref.raw_input.push_key({scan, true});
        skip.raw_input.push_key({scan, true});
        step_both();
        ref.raw_input.push_key({scan, false});
        skip.raw_input.push_key({scan, false});
        step_both();
        for (int i = 0; i < 60 && (ref.ctx.menu.control_delay || skip.ctx.menu.control_delay); ++i) {
            step_both();
        }
    };

    // Language page (page 24, RD_MENU_BLACK): keeps normal presentation active.
    for (int i = 0; i < 30 && (ref.ctx.game.menu_state != 1 || ref.ctx.menu.active_page != 24 ||
                               skip.ctx.game.menu_state != 1 || skip.ctx.menu.active_page != 24);
         ++i) {
        step_both();
    }
    require(ref.ctx.game.menu_state == 1 && ref.ctx.menu.active_page == 24,
            "ref failed to reach language page 24");
    require(skip.ctx.game.menu_state == 1 && skip.ctx.menu.active_page == 24,
            "skip failed to reach language page 24");
    require(!skip.ctx.menu_graphics.gpu_menu_active, "gpu_menu_active must be false on RD_MENU_BLACK page");
    require(skip.present_count > 0, "RD_MENU_BLACK page should still present normally");

    // Main menu (page 23): gpu_menu_active, panel_rect, suppressed flip_menu, identity overlay lookup.
    tap_both(28); // Enter -> Main menu (23)
    require(ref.ctx.menu.active_page == 23 && skip.ctx.menu.active_page == 23,
            "expected main menu page 23 after Enter");
    const int skip_presents_at_main = skip.present_count;
    const int ref_presents_at_main = ref.present_count;

    for (int i = 0; i < 10; ++i) step_both();
    require(skip.ctx.menu_graphics.gpu_menu_active, "gpu_menu_active must be true during opening wave");
    require(skip.present_count == skip_presents_at_main, "flip_menu must be suppressed during opening wave");

    for (int i = 0; i < 80 && (ref.ctx.menu.opening_timer || skip.ctx.menu.opening_timer); ++i) {
        step_both();
    }
    require(skip.ctx.menu_graphics.gpu_menu_active, "gpu_menu_active must be true on main menu");
    require(skip.ctx.menu_graphics.panel_rect == ref.ctx.menu_graphics.panel_rect,
            "panel_rect mismatch on main menu");
    require(skip.ctx.menu_graphics.panel_rect[3] > skip.ctx.menu_graphics.panel_rect[1],
            "expected non-empty panel_rect on main menu");
    require(skip.present_count == skip_presents_at_main, "skip flip_menu must remain suppressed on main menu");
    require(ref.present_count > ref_presents_at_main, "ref flip_menu must continue presenting on main menu");
    require(std::memcmp(skip.ctx.primary_surface.palette.data(),
                        ref.ctx.primary_surface.palette.data(),
                        sizeof(rd::hal::Palette256)) == 0,
            "primary surface palette mismatch on main menu");

    std::size_t zero_pixels = 0;
    std::size_t nonzero_pixels = 0;
    bool proved_identity_lookup = false;
    const auto& shade = skip.ctx.menu_graphics.shade;
    for (rd::u8 px : skip.ctx.primary_surface.pixels) {
        if (px == 0u) {
            ++zero_pixels;
        } else {
            ++nonzero_pixels;
            if (shade.size() == 65536u && shade[(std::size_t(px) << 8) | 0u] != px) {
                proved_identity_lookup = true;
            }
        }
    }
    require(zero_pixels > 30000u, "expected zero-cleared background on skip main menu");
    require(nonzero_pixels > 0u, "expected direct overlay pixels on skip main menu");
    require(proved_identity_lookup,
            "expected at least one direct overlay pixel proving identity_menu_lookup");

    // Car selection page (page 17): draw_menu_models pose parity + skipped software car raster.
    tap_both(28); // Main (23) -> Race Mode (18)
    tap_both(28); // Race Mode (18) -> Car Select (17)
    require(ref.ctx.menu.active_page == 17 && skip.ctx.menu.active_page == 17,
            "expected car selection page 17");
    for (int i = 0; i < 5; ++i) step_both();

    require(ref.ctx.menu_graphics.models != nullptr && skip.ctx.menu_graphics.models != nullptr,
            "menu_graphics.models must be populated on page 17");
    const auto& ref_m = *ref.ctx.menu_graphics.models;
    const auto& skip_m = *skip.ctx.menu_graphics.models;
    require(skip_m.pass_count == ref_m.pass_count && skip_m.pass_count >= 1,
            "menu model pass_count mismatch");
    for (int i = 0; i < skip_m.pass_count; ++i) {
        require(skip_m.pass_offsets[i] == ref_m.pass_offsets[i], "pass_offsets mismatch");
        require(skip_m.pass_cam_pos[i] == ref_m.pass_cam_pos[i], "pass_cam_pos mismatch");
        require(skip_m.pass_cam_rot[i] == ref_m.pass_cam_rot[i], "pass_cam_rot mismatch");
        require(skip_m.pass_car_angle[i] == ref_m.pass_car_angle[i], "pass_car_angle mismatch");
    }
    require(skip_m.scene.draw_commands.empty(), "skip draw_menu_models must not emit software draw commands");
    require(!ref_m.scene.draw_commands.empty(), "ref draw_menu_models must emit software draw commands");
    require(skip.present_count == skip_presents_at_main, "skip flip_menu must remain suppressed on page 17");

    // An actual runner must keep the initial texture-sampling passes. Check
    // the transition once all of them have run, then switch back to Classic.
    MenuHarness live(false);
    auto live_step = [&] {
        auto& c = live.ctx;
        c.services.skip_software_menu_3d =
            c.menu_graphics.models && c.menu_graphics.models->scene.textures.touch_iteration == 0;
        live.clock.advance_realtime_ns(16'000'000ull);
        require(live.engine.tick(), "live menu tick failed");
    };
    for (int i = 0; i < 12; ++i) live_step();
    for (int i = 0; i < 3; ++i) {
        live.input.inject_key_tap(28);
        live_step();
        live_step();
    }
    for (int i = 0; i < 110; ++i) live_step();
    require(live.ctx.menu.active_page == 17 && live.ctx.menu_graphics.gpu_menu_active,
            "menu software pass still active after texture sampling");
    const int before_classic = live.present_count;
    live.ctx.services.skip_software_menu_3d = false;
    live.clock.advance_realtime_ns(16'000'000ull);
    require(live.engine.tick() && !live.ctx.menu_graphics.gpu_menu_active &&
                live.present_count > before_classic, "Classic menu buffer did not refresh");
    live.engine.shutdown();

    ref.engine.shutdown();
    skip.engine.shutdown();
    std::cout << "  [OK] skip_software_menu_3d (backdrop parity, identity overlay, model poses, flip suppression)\n";
}

void test_locked_graphics_mask() {
    const rd::MenuState empty_menu{};
    require(empty_menu.locked_graphics_mask == 0u, "locked_graphics_mask defaults to 0");
    require(empty_menu.locked_rows(10) == 0u && empty_menu.locked_rows(20) == 0u &&
            empty_menu.locked_rows(22) == 0u,
            "locked_rows_mask defaults to 0");

    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [OK] MenuState::locked_graphics_mask default (retail assets skipped)\n";
        return;
    }

    struct MaskHarness {
        rd::enhanced::EnhancedClock clock;
        rd::enhanced::EnhancedVideoProxy video;
        rd::headless::HeadlessInputSource raw_input;
        rd::enhanced::EnhancedInputProxy input{raw_input};
        rd::headless::PosixCaseInsensitiveVfs vfs{"build/port-assets/data"};
        rd::EngineContext ctx;
        rd::Engine engine{ctx};

        explicit MaskHarness(rd::u32 mask) {
            ctx.services.clock = &clock;
            ctx.services.video = &video;
            ctx.services.input = &input;
            ctx.services.vfs = &vfs;
            require(engine.init(), "MaskHarness init failed");
            ctx.menu.locked_graphics_mask = mask;
            ctx.intro.requested = false;
        }
        void step() {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "MaskHarness tick failed: " + ctx.world.load_error);
        }
        void tap(rd::u8 scan) {
            raw_input.push_key({scan, true});
            step();
            raw_input.push_key({scan, false});
            step();
            for (int i = 0; i < 60 && ctx.menu.control_delay; ++i) step();
        }
        void goto_graphics_page() {
            for (int i = 0; i < 30 && (ctx.game.menu_state != 1 || ctx.menu.active_page != 24); ++i) step();
            require(ctx.game.menu_state == 1 && ctx.menu.active_page == 24, "failed to reach language page");
            tap(28); // Language (24) -> Main (23)
            require(ctx.menu.active_page == 23, "failed to reach main menu");
            bool in_options = false;
            for (int attempt = 0; attempt < 6 && !in_options; ++attempt) {
                tap(208); // Down
                const int prev = ctx.menu.active_page;
                tap(28); // Enter
                if (ctx.menu.active_page == 22) {
                    in_options = true;
                    break;
                }
                if (ctx.menu.active_page != prev) tap(1);
            }
            require(in_options, "failed to reach Options page 22");
            // On Options (22), find Graphics (page 10)
            bool in_graphics = false;
            for (int attempt = 0; attempt < 7 && !in_graphics; ++attempt) {
                const int prev = ctx.menu.active_page;
                tap(28); // Enter
                if (ctx.menu.active_page == 10) {
                    in_graphics = true;
                    break;
                }
                if (ctx.menu.active_page != prev) tap(1);
                tap(208); // Down
            }
            require(in_graphics, "failed to reach Graphics page 10");
        }
    };

    MaskHarness unlocked(0u);
    MaskHarness locked((1u << 0) | (1u << 1));
    unlocked.goto_graphics_page();
    locked.goto_graphics_page();

    require(unlocked.ctx.menu.selected_item == 0, "unlocked page 10 must start on row 0");
    require(locked.ctx.menu.selected_item == 2, "locked page 10 must auto-skip rows 0 and 1 to row 2");

    for (int i = 0; i < 8; ++i) {
        locked.tap(208); // Down
        require(locked.ctx.menu.selected_item >= 2 && locked.ctx.menu.selected_item <= 5,
                "Down landed on locked row");
    }
    for (int i = 0; i < 8; ++i) {
        locked.tap(200); // Up
        require(locked.ctx.menu.selected_item >= 2 && locked.ctx.menu.selected_item <= 5,
                "Up landed on locked row");
    }

    // Move back to row 2 and verify Right toggles unlocked row 2.
    while (locked.ctx.menu.selected_item != 2) locked.tap(208);
    const rd::i32 mip_before = locked.ctx.menu.values[10][2];
    locked.tap(205); // Right
    require(locked.ctx.menu.values[10][2] != mip_before, "unlocked row 2 should still adjust");
    locked.tap(203); // Left back to original value
    require(locked.ctx.menu.values[10][2] == mip_before, "unlocked row 2 should restore");

    // Force selection onto locked row 0 and verify Left/Right adjustment is blocked.
    locked.ctx.menu.selected_item = 0;
    locked.ctx.menu.selections[10] = 0;
    const rd::i32 res_before = locked.ctx.menu.values[10][0];
    locked.tap(205); // Right
    locked.tap(203); // Left
    require(locked.ctx.menu.values[10][0] == res_before, "locked row 0 must ignore Left/Right");

    // Align both harnesses on page 10, row 2, identical values, and confirm panel_layer differs (greyed fonts).
    locked.ctx.menu.selected_item = 2;
    locked.ctx.menu.selections[10] = 2;
    locked.ctx.menu.motion.redraw = 1;
    locked.step();
    unlocked.tap(208); // row 1
    unlocked.tap(208); // row 2
    require(unlocked.ctx.menu.selected_item == 2, "unlocked alignment to row 2 failed");
    unlocked.ctx.menu.motion.redraw = 1;
    unlocked.step();
    require(locked.ctx.menu.values[10] == unlocked.ctx.menu.values[10], "page 10 values mismatch");
    require(locked.ctx.menu_graphics.panel_layer != unlocked.ctx.menu_graphics.panel_layer,
            "locked rows should render with greyed-out fonts in panel_layer");

    unlocked.engine.shutdown();
    locked.engine.shutdown();
    std::cout << "  [OK] MenuState::locked_graphics_mask (auto-skip, nav skip, adjust block, greyed panel)\n";
}

void test_incremental_interpolation_parity() {
    auto verify_poses_eq = [](const rd::EngineContext& ctx,
                              const rd::enhanced::InterpolationState& inc,
                              const rd::enhanced::InterpolationState& full,
                              std::size_t count,
                              const std::string& label) {
        require(inc.ready() == full.ready(), label + ": ready mismatch");
        for (rd::f64 alpha : {0.5, 1.0}) {
            for (std::size_t i = 0; i < count; ++i) {
                const auto a = inc.interpolated_object(static_cast<rd::u32>(i), alpha);
                const auto b = full.interpolated_object(static_cast<rd::u32>(i), alpha);
                if (a.has_rotation != b.has_rotation ||
                    a.position != b.position ||
                    a.angles_tenths != b.angles_tenths) {
                    const bool linked = i < ctx.lisa.spatial_objects.size() &&
                                        ctx.lisa.spatial_objects[i].linked;
                    require(false,
                            label + ": object " + std::to_string(i) +
                                " mismatch at alpha=" + std::to_string(alpha) +
                                " linked=" + std::to_string(linked) +
                                " inc=(" + std::to_string(a.position[0]) + "," +
                                std::to_string(a.position[1]) + "," +
                                std::to_string(a.position[2]) + ") full=(" +
                                std::to_string(b.position[0]) + "," +
                                std::to_string(b.position[1]) + "," +
                                std::to_string(b.position[2]) + ")");
                }
            }
        }
    };

    // 1. Synthetic edge-case tests: skid_cursor wraparound, particle spawn/age/despawn, and reset().
    {
        rd::EngineContext ctx;
        ctx.world.track.index = 0;
        ctx.world.racers.resize(1);
        ctx.world.cameras.resize(1);
        ctx.lisa.spatial_objects.resize(16);
        for (std::size_t i = 0; i < 16; ++i) {
            ctx.lisa.spatial_objects[i].position = {rd::i32(i * 10), 0, rd::i32(i * 20)};
            ctx.lisa.spatial_objects[i].linked = (i < 4);
        }
        ctx.world.scene.skids.resize(4);
        for (std::size_t s = 0; s < 4; ++s) {
            ctx.world.scene.skids[s].object.value = rd::u32(4 + s);
            ctx.world.scene.skids[s].runtime_state = 1;
        }
        ctx.world.scene.skid_cursor = 2;
        ctx.world.scene.scenery_particles.resize(2);
        ctx.world.scene.scenery_particles[0].object.value = 8;
        ctx.world.scene.scenery_particles[0].runtime_state = 0;
        ctx.world.scene.arrows.resize(1);
        ctx.world.scene.arrows[0].object.value = 9;
        ctx.world.scene.arrows[0].runtime_state = 1;

        rd::enhanced::InterpolationState interp_inc;
        // Initial capture
        interp_inc.capture_after_tick(ctx);
        {
            rd::enhanced::InterpolationState interp_full;
            interp_full.capture_after_tick(ctx);
            verify_poses_eq(ctx, interp_inc, interp_full, 16, "synth init");
        }

        auto check_step = [&](auto&& mutate, const std::string& tag) {
            rd::enhanced::InterpolationState interp_full;
            interp_full.capture_before_tick(ctx);
            interp_inc.capture_before_tick(ctx);
            mutate();
            interp_inc.capture_after_tick(ctx);
            interp_full.capture_after_tick(ctx);
            verify_poses_eq(ctx, interp_inc, interp_full, 16, tag);
        };

        // Skid wraparound: write slots 2, 3 -> cursor wraps to 0; then write slots 0, 1 -> cursor = 2.
        check_step([&] {
            ctx.lisa.spatial_objects[6].position = {600, 1, 600};
            ctx.lisa.spatial_objects[6].linked = true;
            ctx.lisa.spatial_objects[7].position = {700, 1, 700};
            ctx.lisa.spatial_objects[7].linked = true;
            ctx.world.scene.skid_cursor = 0;
        }, "synth skid wrap 2->0");

        check_step([&] {
            ctx.lisa.spatial_objects[4].position = {400, 2, 400};
            ctx.lisa.spatial_objects[4].linked = true;
            ctx.lisa.spatial_objects[5].position = {500, 2, 500};
            ctx.lisa.spatial_objects[5].linked = true;
            ctx.world.scene.skid_cursor = 2;
        }, "synth skid wrap 0->2");

        // Particle spawn -> age -> unlink on handle 8.
        check_step([&] {
            ctx.world.scene.scenery_particles[0].runtime_state = 1;
            ctx.world.scene.particle_pool[0].age = 0;
            ctx.lisa.spatial_objects[8].position = {810, 5, 820};
            ctx.lisa.spatial_objects[8].linked = true;
        }, "synth particle spawn");

        check_step([&] {
            ctx.world.scene.particle_pool[0].age = 1;
            ctx.lisa.spatial_objects[8].position = {820, 15, 830};
        }, "synth particle age 1");
        // Verify smooth midpoint interpolation on aged particle.
        {
            const auto mid = interp_inc.interpolated_object(8, 0.5);
            require(mid.position[0] == 815.0 && mid.position[1] == 10.0 && mid.position[2] == 825.0,
                    "aged particle did not interpolate smoothly");
        }

        check_step([&] {
            ctx.world.scene.scenery_particles[0].runtime_state = 0;
            ctx.lisa.spatial_objects[8].position = {900, 90, 900};
            ctx.lisa.spatial_objects[8].linked = false;
        }, "synth particle despawn");
        // Verify despawned particle snaps (does not interpolate) back to current unlinked position.
        {
            const auto mid = interp_inc.interpolated_object(8, 0.5);
            require(mid.position[0] == 900.0 && mid.position[1] == 90.0 && mid.position[2] == 900.0,
                    "despawned particle handle must snap cleanly");
        }

        // Reset clears ready() and forces clean full rebuild.
        interp_inc.reset();
        require(!interp_inc.ready(), "reset must clear ready()");
        ctx.lisa.spatial_objects[1].position = {999, 888, 777};
        interp_inc.capture_after_tick(ctx);
        {
            rd::enhanced::InterpolationState interp_full;
            interp_full.capture_after_tick(ctx);
            verify_poses_eq(ctx, interp_inc, interp_full, 16, "synth post-reset");
        }
    }

    // 2. Live 150-tick retail race bit-exact parity against full rebuild every tick.
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [OK] InterpolationState incremental snapshot parity (synthetic only; retail skipped)\n";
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
    require(engine.init(), "interp parity init failed");
    ctx.intro.requested = false;
    for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "interp parity menu init failed: " + ctx.world.load_error);
    }
    ctx.menu.selections[23] = 0; // single player
    ctx.menu.selections[18] = 1; // single race (multi-car AI + skids + particles)
    ctx.menu.selections[15] = 0; // CANADA
    ctx.menu.values[10][0] = 0;
    ctx.menu.values[10][1] = 3;
    ctx.menu.pending_callback = 2;
    ctx.menu.transition_timers[1] = 28.8;
    for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
        clock.advance_realtime_ns(16'000'000ull);
        require(engine.tick(), "interp parity race load failed: " + ctx.world.load_error);
    }
    require(ctx.game.in_race != 0, "interp parity did not enter race");

    rd::enhanced::InterpolationState interp_inc;
    for (int i = 0; i < 300 && (!ctx.world.timing.active || ctx.world.timing.countdown >= 0.0); ++i) {
        clock.advance_one_race_step();
        if (ctx.world.timing.active) interp_inc.capture_before_tick(ctx);
        require(engine.tick(), "interp parity countdown failed: " + ctx.world.load_error);
        if (ctx.world.timing.active) interp_inc.capture_after_tick(ctx);
    }
    require(ctx.world.timing.active && ctx.world.timing.countdown < 0.0,
            "interp parity countdown did not finish");

    bool saw_skid_advance = false;
    bool saw_particle = false;
    const std::size_t initial_skid_cursor = ctx.world.scene.skid_cursor;
    bool accel_held = false;
    bool brake_held = false;
    int held_steer = 0;

    for (int step = 0; step < 150; ++step) {
        const bool want_brake = (step >= 90 && step < 105);
        const bool want_accel = !want_brake;
        if (want_accel != accel_held) {
            raw_input.push_key({200, want_accel});
            accel_held = want_accel;
        }
        if (want_brake != brake_held) {
            raw_input.push_key({208, want_brake});
            brake_held = want_brake;
        }
        const int want_steer = (step >= 25 && step < 65) ? 1 : (step >= 75 && step < 120 ? -1 : 0);
        if (want_steer != held_steer) {
            if (held_steer != 0) raw_input.push_key({static_cast<rd::u8>(held_steer > 0 ? 205 : 203), false});
            if (want_steer != 0) raw_input.push_key({static_cast<rd::u8>(want_steer > 0 ? 205 : 203), true});
            held_steer = want_steer;
        }

        clock.advance_one_race_step();
        rd::enhanced::InterpolationState interp_full;
        interp_full.capture_before_tick(ctx);
        interp_inc.capture_before_tick(ctx);
        require(engine.tick(), "interp parity tick failed: " + ctx.world.load_error);
        interp_inc.capture_after_tick(ctx);
        interp_full.capture_after_tick(ctx);

        verify_poses_eq(ctx, interp_inc, interp_full, ctx.lisa.spatial_objects.size(),
                        "live tick " + std::to_string(step));

        if (ctx.world.scene.skid_cursor != initial_skid_cursor) saw_skid_advance = true;
        for (const auto& d : ctx.world.scene.scenery_particles) {
            if (d.runtime_state != 0) {
                saw_particle = true;
                break;
            }
        }
    }
    require(saw_skid_advance || saw_particle, "expected live race to exercise skids or particles");
    engine.shutdown();
    std::cout << "  [OK] InterpolationState incremental snapshot parity (synthetic + 150-tick live race)\n";
}

void test_skip_render_only_grid_links() {
    rd::gfx::LisaSystem lisa;
    require(lisa.init_spatial_grid(4096, 4096, 16), "init_spatial_grid failed");
    lisa.set_skip_render_only_grid_links(true);
    require(lisa.skip_render_only_grid_links(), "flag should be enabled");

    // Minimal valid mesh: 0 vertices, 0 faces.
    const std::array<rd::u8, 8> empty_mesh{};
    auto make_obj = [&](rd::u16 kind, rd::i32 x, rd::i32 z) {
        rd::gfx::LisaObjectDescriptor d{};
        d.position = {x, 0, z};
        require(lisa.create_dynamic_object(d, {empty_mesh, 0, kind, 0, 10}), "create failed");
        require(lisa.move_dynamic_object(d), "move failed");
        return d;
    };

    auto track = make_obj(0, 512, 512);
    auto trigger = make_obj(301, 512, 512);
    auto particle = make_obj(200, 512, 512);
    auto car = make_obj(100, 512, 512);

    // linked & runtime_state remain true for GPU renderers, while in_grid skips render-only kinds.
    require(particle.runtime_state == 1 && lisa.spatial_objects[particle.object.value].linked,
            "particle should remain linked");
    require(!lisa.spatial_objects[particle.object.value].in_grid,
            "particle should not be in grid");
    require(!lisa.spatial_objects[car.object.value].in_grid, "car should not be in grid");
    require(lisa.spatial_objects[track.object.value].in_grid, "track must be in grid");
    require(lisa.spatial_objects[trigger.object.value].in_grid, "trigger must be in grid");

    auto visible_contains = [&](const rd::gfx::LisaObjectDescriptor& d) {
        for (auto h : lisa.visible_objects) {
            if (h == d.object) return true;
        }
        return false;
    };
    lisa.camera.position = {512, 500, 512};
    lisa.camera.rotation = {850, 0, 0};
    lisa.collect_orthographic_visible_objects();
    require(visible_contains(track) && visible_contains(trigger), "track/trigger must be visible");
    require(!visible_contains(particle) && !visible_contains(car),
            "render-only objects must be skipped in grid");

    // Moving a skipped particle across cells succeeds without touching cells_.
    particle.position = {1024, 0, 1024};
    require(lisa.update_object_spatial_grid(particle), "update skipped particle failed");
    require(!lisa.spatial_objects[particle.object.value].in_grid, "particle stayed out of grid");

    // Changing option_a 200 -> 301 links into grid; 301 -> 200 unlinks.
    require(lisa.set_dynamic_object_mesh(particle, {empty_mesh, 0, 301, 0, 10}), "bind 301 failed");
    require(lisa.spatial_objects[particle.object.value].in_grid, "301 should link into grid");
    require(lisa.set_dynamic_object_mesh(particle, {empty_mesh, 0, 200, 0, 10}), "bind 200 failed");
    require(!lisa.spatial_objects[particle.object.value].in_grid, "200 should unlink from grid");

    // Toggling off restores all live render-only objects back into cells_.
    particle.position = {512, 0, 512};
    require(lisa.update_object_spatial_grid(particle), "move particle back failed");
    lisa.set_skip_render_only_grid_links(false);
    require(lisa.spatial_objects[particle.object.value].in_grid, "particle restored");
    require(lisa.spatial_objects[car.object.value].in_grid, "car restored");
    lisa.collect_orthographic_visible_objects();
    require(visible_contains(particle) && visible_contains(car),
            "restored objects must be visible again");

    // Clean removal works in both modes.
    lisa.set_skip_render_only_grid_links(true);
    require(lisa.remove_object_from_cell(particle) && particle.runtime_state == 0,
            "remove skipped particle failed");
    require(lisa.remove_object_from_cell(track) && track.runtime_state == 0,
            "remove track failed");

    std::cout << "  [OK] skip_render_only_grid_links (linked parity, kind transitions, toggle restore)\n";
}

void test_track_overlay_vfs_and_config(const std::filesystem::path& tmp_dir) {
    struct StubVfs final : rd::hal::IFileSystem {
        bool exists(std::string_view p) const override {
            return p == "LEVELS/CANADA/CANADA.PLC" || p == "LEVELS/CANADA/CANADA.COL";
        }
        bool read_file(std::string_view p, std::vector<rd::u8>& out) const override {
            if (p == "LEVELS/CANADA/CANADA.PLC") { out = {1, 2, 3}; return true; }
            if (p == "LEVELS/CANADA/CANADA.COL") { out = {9, 9}; return true; }
            return false;
        }
        bool write_user_file(std::string_view, std::span<const rd::u8>) override { return false; }
        std::vector<std::string> list_dir(std::string_view) const override { return {}; }
    } base;

    rd::enhanced::TrackOverlayVfs ov(base);
    std::vector<rd::u8> buf;
    require(ov.read_file("LEVELS/CANADA/CANADA.PLC", buf) && buf == std::vector<rd::u8>({1, 2, 3}));

    // In-memory override wins case-insensitively and passes .COL through
    ov.set_memory_override("levels\\canada\\canada.plc", {7, 8, 9});
    require(ov.read_file("LEVELS/CANADA/CANADA.PLC", buf) && buf == std::vector<rd::u8>({7, 8, 9}));
    require(ov.read_file("LEVELS/CANADA/CANADA.COL", buf) && buf == std::vector<rd::u8>({9, 9}));

    // Disabling bypasses all overrides (for Original / LAN / ghost trials)
    ov.set_enabled(false);
    require(ov.read_file("LEVELS/CANADA/CANADA.PLC", buf) && buf == std::vector<rd::u8>({1, 2, 3}));
    ov.set_enabled(true);

    // On-disk override
    ov.clear_memory_overrides();
    const auto ov_dir = tmp_dir / "track_ov";
    std::filesystem::create_directories(ov_dir);
    {
        std::ofstream f(ov_dir / "CANADA.PLC", std::ios::binary);
        const char bytes[2] = {42, 43};
        f.write(bytes, 2);
    }
    require(ov.set_track_dir_override(0, ov_dir));
    require(ov.read_file("LEVELS/CANADA/CANADA.PLC", buf) && buf == std::vector<rd::u8>({42, 43}));

    // Security: validate override IDs, symlink rejection, case-insensitive lookup, and config sanitize.
    require(rd::enhanced::is_valid_track_override_id("my_canada-01"));
    require(!rd::enhanced::is_valid_track_override_id(""));
    require(!rd::enhanced::is_valid_track_override_id(".."));
    require(!rd::enhanced::is_valid_track_override_id("."));
    require(!rd::enhanced::is_valid_track_override_id("a/b"));
    require(!rd::enhanced::is_valid_track_override_id("a\\b"));
    require(!rd::enhanced::is_valid_track_override_id("bad id"));
    require(!rd::enhanced::is_valid_track_override_id(std::string(97, 'a')));

    // Case-insensitive lookup inside disk overlay directory
    {
        std::ofstream f(ov_dir / "canada.msh", std::ios::binary);
        const char bytes[2] = {55, 56};
        f.write(bytes, 2);
    }
    require(ov.is_overlay_active_for_track(0));
    require(!ov.is_overlay_active_for_track(1));
    require(ov.read_file("LEVELS/CANADA/CANADA.MSH", buf) && buf == std::vector<rd::u8>({55, 56}));

    // Symlinked directory and symlinked file must be rejected
    const auto real_secret = tmp_dir / "secret.plc";
    {
        std::ofstream f(real_secret, std::ios::binary);
        f.put(99);
    }
    std::error_code sym_ec;
    std::filesystem::remove(ov_dir / "CANADA.TRI", sym_ec);
    std::filesystem::create_symlink(real_secret, ov_dir / "CANADA.TRI", sym_ec);
    if (!sym_ec) {
        require(!ov.read_file("LEVELS/CANADA/CANADA.TRI", buf),
                "symlinked overlay file must be rejected");
    }
    const auto sym_dir = tmp_dir / "track_ov_sym";
    std::filesystem::remove(sym_dir, sym_ec);
    std::filesystem::create_directory_symlink(ov_dir, sym_dir, sym_ec);
    if (!sym_ec) {
        require(!ov.set_track_dir_override(1, sym_dir),
                "symlinked overlay directory must be rejected");
    }
    ov.set_enabled(false);
    require(!ov.is_overlay_active_for_track(0));
    ov.set_enabled(true);

    // EnhancedConfig::sanitize clears invalid track_overrides entries while keeping valid ones
    rd::enhanced::EnhancedConfig dirty_cfg{};
    dirty_cfg.track_overrides[0] = "good_track-1";
    dirty_cfg.track_overrides[1] = "../evil";
    dirty_cfg.track_overrides[2] = "bad/id";
    rd::enhanced::sanitize(dirty_cfg);
    require(dirty_cfg.track_overrides[0] == "good_track-1");
    require(dirty_cfg.track_overrides[1].empty() && dirty_cfg.track_overrides[2].empty());

    // EnhancedConfig track_overrides round-trip
    rd::enhanced::EnhancedConfig cfg{};
    cfg.track_overrides[0] = "my_canada";
    const auto cfg_path = tmp_dir / "enhanced_ov.json";
    require(rd::enhanced::save_enhanced_config(cfg_path, cfg));
    rd::enhanced::EnhancedConfig loaded{};
    require(rd::enhanced::load_enhanced_config(cfg_path, loaded));
    require(loaded.track_overrides[0] == "my_canada");

    // SettingsMenu CUSTOM TRACKS subpage + APPLY FIXED STANDARD + RESET ALL TO RETAIL
    rd::enhanced::EnhancedSettingsMenu menu;
    menu.open(loaded, false, false, {},
              {{"my_canada", "My Canada", 0, false},
               {"canada_fixed", "CANADA (Fixed)", 0, true}});
    require(menu.enter_page("custom_tracks"));
    require(menu.current_page_id() == "custom_tracks");
    menu.select_row(7); // APPLY FIXED STANDARD
    const auto applied_fixed = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(applied_fixed.track_overrides_changed && applied_fixed.save_requested,
            "APPLY FIXED STANDARD should activate fixed track overrides");
    require(menu.working_config().track_overrides[0] == "canada_fixed",
            "APPLY FIXED STANDARD must select canada_fixed for slot 0");
    menu.select_row(8); // RESET ALL TO RETAIL
    const auto arm = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(!arm.track_overrides_changed && menu.controller().in_confirm_prompt(),
            "first activate should arm confirmation prompt");
    menu.handle_input(rd::enhanced::MenuInput::left); // select YES
    const auto confirmed = menu.handle_input(rd::enhanced::MenuInput::confirm);
    require(confirmed.track_overrides_changed && confirmed.save_requested,
            "confirming YES should reset all track overrides");
    require(menu.working_config().track_overrides[0].empty(),
            "RESET ALL TO RETAIL must clear all track overrides");
    std::cout << "  [OK] TrackOverlayVfs, EnhancedConfig track_overrides & CUSTOM TRACKS settings page\n";
}

void write_test_wav(const std::filesystem::path& file, int sample_rate, int frames, double freq_hz,
                    int channels = 1) {
    std::filesystem::create_directories(file.parent_path());
    SF_INFO info{};
    info.samplerate = sample_rate;
    info.channels = channels;
    info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;
    SNDFILE* sf = sf_open(file.c_str(), SFM_WRITE, &info);
    require(sf != nullptr, "cannot write test WAV " + file.string());
    std::vector<short> pcm(static_cast<std::size_t>(frames) * static_cast<std::size_t>(channels));
    for (int i = 0; i < frames; ++i) {
        const double v = std::sin(2.0 * 3.14159265358979323846 * freq_hz * i / sample_rate);
        const short s = static_cast<short>(v * 18000.0);
        for (int c = 0; c < channels; ++c) {
            pcm[static_cast<std::size_t>(i) * static_cast<std::size_t>(channels) + c] = s;
        }
    }
    const sf_count_t wrote = sf_writef_short(sf, pcm.data(), frames);
    sf_close(sf);
    require(wrote == frames, "short WAV write");
}

void test_phase5_audio_and_music(const std::filesystem::path& tmp_root) {
    // 1. TocCdAudio single-source soundtrack override + corrupt fallback + duration agreement + restore.
    const auto music_dir = tmp_root / "p5_music";
    const auto ov_dir = tmp_root / "p5_music_ov";
    write_test_wav(music_dir / "track02.wav", 44100, 44100, 220.0, 2); // 1.0 s = 75 frames
    write_test_wav(music_dir / "track03.wav", 44100, 44100, 330.0, 2); // 1.0 s = 75 frames
    write_test_wav(ov_dir / "track02_ov.wav", 44100, 88200, 880.0, 2); // 2.0 s = 150 frames
    std::filesystem::create_directories(ov_dir);
    {
        std::ofstream bad(ov_dir / "track03_bad.wav", std::ios::binary);
        bad << "corrupt";
    }

    rd::headless::TocCdAudio cd = rd::headless::TocCdAudio::from_music_dir(music_dir);
    require(cd.probe_media(), "base music_dir probe failed");
    rd::hal::CdTrackInfo base_t2{}, base_t3{};
    require(cd.query_track(2, base_t2) && cd.query_track(3, base_t3), "base track query failed");
    require(base_t2.length_frames == 75 && base_t3.length_frames == 75, "unexpected base track length");

    auto mix_samples = [&](rd::i32 track) {
        rd::hal::CdTrackInfo info{};
        require(cd.query_track(track, info), "query_track failed");
        require(cd.play_range(info.start_frame, info.start_frame + 5), "play_range failed");
        std::vector<rd::i16> buf(2048 * 2, 0);
        cd.mix_into(buf, 44100);
        cd.stop();
        return buf;
    };
    const auto base_pcm2 = mix_samples(2);
    const auto base_pcm3 = mix_samples(3);

    cd.set_track_override(2, ov_dir / "track02_ov.wav");
    cd.set_track_override(3, ov_dir / "track03_bad.wav");
    require(cd.probe_media(), "override probe failed");
    rd::hal::CdTrackInfo ov_t2{}, ov_t3{};
    require(cd.query_track(2, ov_t2) && cd.query_track(3, ov_t3), "override track query failed");
    require(ov_t2.length_frames == 150 && ov_t3.length_frames == 75,
            "override track 2 duration must update while corrupt track 3 falls back to base");
    const auto ov_pcm2 = mix_samples(2);
    const auto ov_pcm3 = mix_samples(3);
    require(ov_pcm2 != base_pcm2, "overridden track 2 PCM must differ from base");
    require(ov_pcm3 == base_pcm3, "corrupt track 3 override must play exact base PCM");

    cd.clear_track_overrides();
    require(cd.probe_media(), "restore probe failed");
    rd::hal::CdTrackInfo rest_t2{};
    require(cd.query_track(2, rest_t2) && rest_t2.length_frames == 75 &&
                mix_samples(2) == base_pcm2,
            "clearing overrides must restore exact base duration and PCM");

    // Swapping an override's parent directory to a symlink must be rejected by TocCdAudio.
    const auto sym_pack = tmp_root / "p5_music_sym_pack";
    const auto sym_audio = sym_pack / "audio";
    const auto real_audio = tmp_root / "p5_music_real_audio";
    std::filesystem::create_directories(real_audio);
    std::filesystem::create_directories(sym_pack);
    std::filesystem::copy_file(ov_dir / "track02_ov.wav", real_audio / "track02_ov.wav",
                               std::filesystem::copy_options::overwrite_existing);
    std::filesystem::create_directory_symlink(real_audio, sym_audio);
    cd.set_track_override(2, sym_pack, "audio/track02_ov.wav");
    require(cd.probe_media(), "symlink override probe should fall back to base");
    rd::hal::CdTrackInfo sym_t2{};
    require(cd.query_track(2, sym_t2) && sym_t2.length_frames == 75 &&
                mix_samples(2) == base_pcm2,
            "TocCdAudio must reject symlinked music override directory and fall back to base");
    cd.clear_track_overrides();

    // 2. AudioOverrideVfs + SampleBanks + AudioEngine::mix on retail .WAV, .PAT, and .XI files.
    const auto sfx_dir = tmp_root / "p5_sfx_data";
    std::filesystem::create_directories(sfx_dir / "GENERAL" / "SOUND" / "SKID");
    // Write a minimal 8-bit raw mono WAV in retail dir for slot 00_S_ASF.WAV / 01_S_GRA.PAT / etc.
    write_test_wav(sfx_dir / "GENERAL" / "SOUND" / "SKID" / "00_S_ASF.WAV", 22050, 2000, 150.0, 1);
    const auto ov_wav_path = tmp_root / "p5_sfx_ov" / "alt.wav";
    // Build canonical 8-bit mono RIFF WAV matching AssetRegistry's synthesizer.
    std::vector<rd::u8> ov_wav;
    {
        const std::uint32_t data_len = 2000;
        const std::uint32_t riff_sz = 36u + data_len;
        auto push32 = [&](std::uint32_t v) {
            for (int k = 0; k < 4; ++k) ov_wav.push_back(static_cast<rd::u8>((v >> (8 * k)) & 0xFF));
        };
        auto push16 = [&](std::uint16_t v) {
            ov_wav.push_back(static_cast<rd::u8>(v & 0xFF));
            ov_wav.push_back(static_cast<rd::u8>((v >> 8) & 0xFF));
        };
        ov_wav.insert(ov_wav.end(), {'R', 'I', 'F', 'F'});
        push32(riff_sz);
        ov_wav.insert(ov_wav.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
        push32(16u);
        push16(1u);
        push16(1u);
        push32(22050u);
        push32(22050u);
        push16(1u);
        push16(8u);
        ov_wav.insert(ov_wav.end(), {'d', 'a', 't', 'a'});
        push32(data_len);
        for (std::uint32_t i = 0; i < data_len; ++i) {
            ov_wav.push_back((i / 10u) % 2u ? 240u : 16u); // distinct square wave
        }
    }
    (void)ov_wav_path;

    rd::headless::PosixCaseInsensitiveVfs base_vfs(sfx_dir);
    rd::enhanced::AudioOverrideVfs audio_vfs(base_vfs);

    // Override a retail .PAT name via AudioOverrideVfs on real retail assets.
    std::error_code retail_ec;
    if (!std::filesystem::is_directory("build/port-assets/data", retail_ec)) {
        (void)audio_vfs;
        std::cout << "  [OK] Phase 5 TocCdAudio soundtrack verified (retail SFX skipped)\n";
        return;
    }
    rd::headless::PosixCaseInsensitiveVfs retail_vfs("build/port-assets/data");
    rd::enhanced::AudioOverrideVfs retail_audio_vfs(retail_vfs);
    auto mix_group_slot = [&](rd::hal::IFileSystem& fs, std::string_view dir, int slot) {
        rd::audio::SampleBanks banks;
        require(banks.load_group(fs, dir, 0, 0), "load_group failed for " + std::string(dir));
        auto sample = banks.get(0, 0, slot);
        require(sample != nullptr && sample->length > 0, "missing sample slot");
        rd::audio::AudioEngine eng;
        require(eng.configure(22050, 4, true, 10) && eng.set_master_volume(65500),
                "AudioEngine configure failed");
        require(eng.play(sample, {65536, 22050, 0}) != 0, "AudioEngine::play failed");
        std::vector<rd::i16> pcm(1024 * 2, 0);
        eng.mix_frames(pcm);
        return pcm;
    };

    const auto retail_menu_pcm = mix_group_slot(retail_audio_vfs, "BALTAZAR/DATA/SOUND/0_GRP0", 0);
    const auto retail_pat_pcm = mix_group_slot(retail_audio_vfs, "CARS/COP/SOUND", 0);
    const auto retail_xi_pcm = mix_group_slot(retail_audio_vfs, "GENERAL/SOUND/ROLL", 0);

    const auto base_entries = retail_vfs.list_dir_entries("CARS/COP/SOUND");
    retail_audio_vfs.set_override("BALTAZAR/DATA/SOUND/0_GRP0", "0_SEL.WAV", ov_wav);
    retail_audio_vfs.set_override("CARS/COP/SOUND", "00_A.PAT", ov_wav);
    retail_audio_vfs.set_override("GENERAL/SOUND/ROLL", "00_R_ASF.XI", ov_wav);
    const auto ov_entries = retail_audio_vfs.list_dir_entries("CARS/COP/SOUND");
    require(ov_entries.size() == base_entries.size(),
            "AudioOverrideVfs must preserve retail directory entry count");

    const auto ov_menu_pcm = mix_group_slot(retail_audio_vfs, "BALTAZAR/DATA/SOUND/0_GRP0", 0);
    const auto ov_pat_pcm = mix_group_slot(retail_audio_vfs, "CARS/COP/SOUND", 0);
    const auto ov_xi_pcm = mix_group_slot(retail_audio_vfs, "GENERAL/SOUND/ROLL", 0);

    auto nonzero = [](const std::vector<rd::i16>& v) {
        for (rd::i16 s : v) if (s != 0) return true;
        return false;
    };
    require(nonzero(ov_menu_pcm) && ov_menu_pcm != retail_menu_pcm, "WAV SFX override did not mix");
    require(nonzero(ov_pat_pcm) && ov_pat_pcm != retail_pat_pcm, "PAT SFX override did not mix");
    require(nonzero(ov_xi_pcm) && ov_xi_pcm != retail_xi_pcm, "XI SFX override did not mix");

    retail_audio_vfs.clear_overrides();
    require(mix_group_slot(retail_audio_vfs, "CARS/COP/SOUND", 0) == retail_pat_pcm,
            "clearing AudioOverrideVfs must restore exact retail PAT audio");
    (void)audio_vfs;
    std::cout << "  [OK] Phase 5 TocCdAudio soundtrack & AudioOverrideVfs SFX playback verified\n";
}

void test_phase6_config(const std::filesystem::path& tmp_root) {
    // EnhancedConfig::hd_textures default and JSON persistence.
    rd::enhanced::EnhancedConfig cfg{};
    require(cfg.hd_textures, "hd_textures must default to true");
    cfg.hd_textures = false;
    const auto cfg_path = tmp_root / "p6_enhanced.json";
    std::string err;
    require(rd::enhanced::save_enhanced_config(cfg_path, cfg, &err), err);
    rd::enhanced::EnhancedConfig loaded{};
    require(rd::enhanced::load_enhanced_config(cfg_path, loaded, &err), err);
    require(!loaded.hd_textures, "hd_textures=false must round-trip via JSON");
    std::cout << "  [OK] Phase 6 hd_textures config persistence verified\n";
}

std::vector<rd::u8> read_exact_file_bytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    require(in.good(), "cannot open " + p.string());
    return std::vector<rd::u8>((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
}

void test_phase7_custom_sessions(const std::filesystem::path& tmp_root) {
    // 1. EnhancedConfig::car_overrides JSON round-trip + @retail sentinel + SettingsMenu CUSTOM CARS.
    {
        rd::enhanced::EnhancedConfig cfg{};
        cfg.track_overrides[0] = "@retail";
        cfg.car_overrides[0] = "car_pack:turbo_cooper";
        cfg.car_overrides[1] = "@retail";
        cfg.car_overrides[2] = "../evil";
        rd::enhanced::sanitize(cfg);
        require(cfg.track_overrides[0] == "@retail" &&
                    cfg.car_overrides[0] == "car_pack:turbo_cooper" &&
                    cfg.car_overrides[1] == "@retail" && cfg.car_overrides[2].empty(),
                "sanitize car_overrides / @retail mismatch");

        const auto cfg_path = tmp_root / "p7_enhanced.json";
        std::string err;
        require(rd::enhanced::save_enhanced_config(cfg_path, cfg, &err), err);
        rd::enhanced::EnhancedConfig loaded{};
        require(rd::enhanced::load_enhanced_config(cfg_path, loaded, &err), err);
        require(loaded.track_overrides[0] == "@retail" &&
                    loaded.car_overrides[0] == "car_pack:turbo_cooper" &&
                    loaded.car_overrides[1] == "@retail",
                "car_overrides JSON round-trip mismatch");

        rd::enhanced::EnhancedSettingsMenu menu;
        menu.open(loaded, false, false, {}, {},
                  {{"car_pack:turbo_cooper", "Turbo Cooper", 0, true},
                   {"car_pack:mega_monster", "Mega Monster", 1, true}});
        require(menu.row_count() == 8, "Settings hub must stay 8 rows");
        require(menu.enter_page("custom_tracks"), "cannot enter custom_tracks");
        require(menu.row_label(9) == "CUSTOM CARS", "row 9 of custom_tracks must be CUSTOM CARS");
        menu.select_row(9);
        const auto nav = menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(nav.page_changed && menu.current_page_id() == "custom_cars",
                "activating CUSTOM CARS must open custom_cars page");
        require(menu.row_count() == 13, "custom_cars must have 11 car slots + reset + back");
        require(menu.row_value(0) == "car_pack:turbo_cooper", "slot 0 car selector mismatch");
        require(menu.row_value(1) == "RETAIL", "slot 1 @retail must display RETAIL");
        menu.select_row(11); // RESET ALL CARS TO RETAIL
        const auto arm = menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(!arm.car_overrides_changed && menu.controller().in_confirm_prompt(),
                "reset cars must arm confirm prompt");
        menu.handle_input(rd::enhanced::MenuInput::left); // YES
        const auto res = menu.handle_input(rd::enhanced::MenuInput::confirm);
        require(res.car_overrides_changed && res.save_requested,
                "confirming YES must reset all cars");
        require(menu.working_config().car_overrides[0] == "@retail" &&
                    menu.working_config().car_overrides[1] == "@retail" &&
                    menu.working_config().car_overrides[2].empty(),
                "reset cars must write @retail only for auto-mounted slots");
    }

    std::error_code retail_ec;
    if (!std::filesystem::is_directory("build/port-assets/data", retail_ec)) {
        std::cout << "  [OK] Phase 7 config & CUSTOM CARS menu verified (retail VFS skipped)\n";
        return;
    }

    rd::headless::PosixCaseInsensitiveVfs retail_vfs("build/port-assets/data");

    // 2. Car bank assembly: override slot 0 (Cooper) while verifying slots 1..10 & MENUCAR 1..10 verbatim.
    std::vector<rd::u8> retail_cplc_bytes, retail_cmsh_bytes, retail_mplc_bytes, retail_mmsh_bytes;
    require(retail_vfs.read_file("CARS/CARS.PLC", retail_cplc_bytes) &&
                retail_vfs.read_file("CARS/CARS.MSH", retail_cmsh_bytes) &&
                retail_vfs.read_file("BALTAZAR/DATA/MENUCAR.PLC", retail_mplc_bytes) &&
                retail_vfs.read_file("BALTAZAR/DATA/MENUCAR.MSH", retail_mmsh_bytes),
            "cannot read retail car banks");
    rd::formats::PlcFile retail_cplc{}, retail_mplc{};
    require(rd::formats::load_plc_file(retail_cplc_bytes, retail_cplc) &&
                retail_cplc.objects.size() == 55u &&
                rd::formats::load_plc_file(retail_mplc_bytes, retail_mplc) &&
                retail_mplc.objects.size() == 11u,
            "unexpected retail car PLC counts");

    // Extract slot 0 (Cooper) into a standalone 5-part PLC/MSH and tweak pos_y by +7.
    std::vector<rd::u8> custom_car_plc(4u + 5u * 20u, 0u);
    std::vector<rd::u8> custom_car_msh;
    {
        rd::BinaryWriter w(custom_car_plc);
        w.write_u32_le(5u);
        for (const auto& o : retail_cplc.objects) {
            if (o.model_type / 10 != 0) continue;
            rd::formats::MshSubmesh sub{};
            require(rd::formats::parse_msh_submesh(retail_cmsh_bytes,
                                                   static_cast<rd::u32>(o.submesh_offset), sub),
                    "parse Cooper submesh");
            const std::size_t boff = static_cast<std::size_t>(o.submesh_offset) * 4u;
            const std::size_t sz = 8u + sub.vertices.size() * 12u + sub.polygons.size() * 44u;
            const rd::i32 new_off = static_cast<rd::i32>(custom_car_msh.size() / 4u);
            custom_car_msh.insert(custom_car_msh.end(), retail_cmsh_bytes.begin() + boff,
                                  retail_cmsh_bytes.begin() + boff + sz);
            w.write_i32_le(new_off);
            w.write_i32_le(o.model_type % 10);
            w.write_i32_le(o.pos_x);
            w.write_i32_le(o.pos_y + 7);
            w.write_i32_le(o.pos_z);
        }
    }
    std::vector<rd::u8> custom_menu_plc(4u + 20u, 0u);
    std::vector<rd::u8> custom_menu_msh;
    {
        for (const auto& o : retail_mplc.objects) {
            if (o.model_type != 0) continue;
            rd::formats::MshSubmesh sub{};
            require(rd::formats::parse_msh_submesh(retail_mmsh_bytes,
                                                   static_cast<rd::u32>(o.submesh_offset), sub),
                    "parse Cooper menucar submesh");
            const std::size_t boff = static_cast<std::size_t>(o.submesh_offset) * 4u;
            const std::size_t sz = 8u + sub.vertices.size() * 12u + sub.polygons.size() * 44u;
            custom_menu_msh.assign(retail_mmsh_bytes.begin() + boff,
                                   retail_mmsh_bytes.begin() + boff + sz);
            rd::BinaryWriter mw(custom_menu_plc);
            mw.write_u32_le(1u);
            mw.write_i32_le(0);
            mw.write_i32_le(0);
            mw.write_i32_le(o.pos_x);
            mw.write_i32_le(o.pos_y + 3);
            mw.write_i32_le(o.pos_z);
            break;
        }
    }

    rd::enhanced::MountedCarInput car_in{};
    car_in.pack_id = "pack_a";
    car_in.content_id = "cooper_plus";
    car_in.version = "1.0.0";
    car_in.slot = 0;
    car_in.plc_bytes = custom_car_plc;
    car_in.msh_bytes = custom_car_msh;
    car_in.menucar_plc_bytes = custom_menu_plc;
    car_in.menucar_msh_bytes = custom_menu_msh;
    std::array<const rd::enhanced::MountedCarInput*, 11> slot_ov{};
    slot_ov[0] = &car_in;

    std::vector<rd::u8> asm_cplc, asm_cmsh, asm_mplc, asm_mmsh;
    std::string asm_err;
    require(rd::enhanced::assemble_custom_car_banks(retail_vfs, slot_ov, asm_cplc, asm_cmsh,
                                                    asm_mplc, asm_mmsh, &asm_err),
            "assemble_custom_car_banks failed: " + asm_err);

    rd::formats::PlcFile parsed_asm_cplc{}, parsed_asm_mplc{};
    require(rd::formats::load_plc_file(asm_cplc, parsed_asm_cplc) &&
                parsed_asm_cplc.objects.size() == 55u &&
                rd::formats::load_plc_file(asm_mplc, parsed_asm_mplc) &&
                parsed_asm_mplc.objects.size() == 11u,
            "assembled car PLC object count mismatch");
    for (std::size_t i = 0; i < 55u; ++i) {
        const auto& r = retail_cplc.objects[i];
        const auto& a = parsed_asm_cplc.objects[i];
        require(a.model_type == r.model_type, "assembled car model_type order changed");
        rd::formats::MshSubmesh rsub{}, asub{};
        require(rd::formats::parse_msh_submesh(retail_cmsh_bytes, static_cast<rd::u32>(r.submesh_offset), rsub) &&
                    rd::formats::parse_msh_submesh(asm_cmsh, static_cast<rd::u32>(a.submesh_offset), asub),
                "cannot parse assembled car submesh");
        if (r.model_type / 10 == 0) {
            require(a.pos_y == r.pos_y + 7, "slot 0 custom car pos_y override missing");
        } else {
            require(a.pos_x == r.pos_x && a.pos_y == r.pos_y && a.pos_z == r.pos_z &&
                        asub.vertices.size() == rsub.vertices.size() &&
                        asub.polygons.size() == rsub.polygons.size(),
                    "unaffected retail car slot altered by car bank assembly");
        }
    }
    for (std::size_t i = 0; i < 11u; ++i) {
        const auto& r = retail_mplc.objects[i];
        const auto& a = parsed_asm_mplc.objects[i];
        require(a.model_type == r.model_type, "assembled menucar model_type changed");
        if (r.model_type == 0) {
            require(a.pos_y == r.pos_y + 3, "slot 0 custom menucar pos_y override missing");
        } else {
            require(a.pos_x == r.pos_x && a.pos_y == r.pos_y && a.pos_z == r.pos_z,
                    "unaffected retail menucar altered");
        }
    }

    // 3. Full Retail <-> Pack A <-> Pack B (same slot 0) <-> Pack A <-> Retail isolation lifecycle.
    const auto prof_dir = tmp_root / "p7_profile";
    std::filesystem::create_directories(prof_dir);
    rd::enhanced::TrackOverlayVfs overlay_vfs(retail_vfs);
    rd::enhanced::EnhancedClock clk;
    rd::enhanced::EnhancedVideoProxy vid;
    rd::headless::HeadlessInputSource inp;
    rd::EngineContext ctx;
    ctx.services.clock = &clk;
    ctx.services.video = &vid;
    ctx.services.input = &inp;
    ctx.services.vfs = &overlay_vfs;
    rd::Engine engine(ctx);
    require(engine.init(), "Phase 7 engine.init failed");
    ctx.intro.requested = false;

    rd::sdl::Profile profile(prof_dir);
    // Seed a retail profile with IGN_WIN.BTZ and a retail Time Trial ghost GHOSTS/TRACK0.GST.
    profile.store(engine);
    rd::formats::GstGhost retail_ghost{};
    retail_ghost.car = 0;
    retail_ghost.track = 0;
    retail_ghost.centiseconds = 4200;
    retail_ghost.name = {'R', 'T', 'L', 0};
    retail_ghost.records.resize(rd::formats::kGstRecordCount);
    profile.save_trial(retail_ghost);

    const auto btz_path = prof_dir / "IGN_WIN.BTZ";
    const auto retail_gst_path = prof_dir / "GHOSTS" / rd_ghost_filename(0);
    const auto btz_snapshot = read_exact_file_bytes(btz_path);
    const auto gst_snapshot = read_exact_file_bytes(retail_gst_path);
    require(btz_snapshot.size() == rd::formats::kBtzFileSize &&
                gst_snapshot.size() == rd::formats::kGstFileSize,
            "seeded retail save files have unexpected size");

    rd::enhanced::EnhancedProfileExtension enh_profile(prof_dir);
    std::string perr;
    require(enh_profile.load(&perr), perr);

    rd::enhanced::CustomSessionManager csm;
    csm.set_retail_baseline(ctx.menu.export_settings());
    auto retail_load_fn = [&](rd::Engine& e) {
        profile.load(e);
        csm.set_retail_baseline(ctx.menu.export_settings());
    };

    std::vector<rd::u8> c_plc, c_msh, c_srf, c_tri, c_pos;
    require(retail_vfs.read_file("LEVELS/CANADA/CANADA.PLC", c_plc) &&
                retail_vfs.read_file("LEVELS/CANADA/CANADA.MSH", c_msh) &&
                retail_vfs.read_file("LEVELS/CANADA/CANADA.SRF", c_srf) &&
                retail_vfs.read_file("LEVELS/CANADA/CANADA.TRI", c_tri) &&
                retail_vfs.read_file("LEVELS/CANADA/CANADA.POS", c_pos),
            "cannot read retail CANADA for session test");

    rd::enhanced::MountedTrackInput trk_a{"pack_a", "canada_a", "1.0.0", 0, {},
                                          c_plc, c_msh, c_srf, c_tri, c_pos};
    rd::enhanced::MountedTrackInput trk_b{"pack_b", "canada_b", "1.0.0", 0, {},
                                          c_plc, c_msh, c_srf, c_tri, c_pos};

    // Enter Pack A (slot 0 track + slot 0 car).
    rd::enhanced::CustomSessionRequest req_a{};
    req_a.tracks[0] = &trk_a;
    req_a.cars[0] = &car_in;
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_a,
                                   retail_load_fn, nullptr, &perr),
            "transition to Pack A failed: " + perr);
    require(csm.active() && csm.has_track_override(0) && csm.has_car_override(0),
            "Pack A session should be active");

    // Record Pack A unlock (player_count=3) and custom Time Trial ghost.
    {
        auto s = ctx.menu.saved_settings();
        s.menu_setting_player_count = 3;
        s.difficulty_tier = 2;
        s.track_records[0][0].times[0] = 31.25;
        s.track_records[0][0].names[0] = {'P', 'K', 'A', 0};
        ctx.menu.sync_unlocks(s);
        ctx.menu.sync_records(s);
        require(csm.save_session_state(ctx.menu, enh_profile, 0, 0, &perr), perr);

        rd::formats::GstGhost ghost_a = retail_ghost;
        ghost_a.centiseconds = 3125;
        ghost_a.name = {'P', 'K', 'A', 0};
        require(csm.save_custom_trial(ghost_a, enh_profile, &perr), perr);
    }

    // Switch to Pack B on the SAME slot 0: must start with clean unlocks & records, no Pack A bleed.
    rd::enhanced::CustomSessionRequest req_b{};
    req_b.tracks[0] = &trk_b;
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_b,
                                   retail_load_fn, nullptr, &perr),
            "transition to Pack B failed: " + perr);
    require(ctx.menu.saved_settings().menu_setting_player_count == 1 &&
                ctx.menu.saved_settings().difficulty_tier == 0 &&
                ctx.menu.saved_settings().track_records[0][0].names[0][0] != 'P',
            "Pack B must not inherit Pack A unlocks or best times");

    // Trigger Reset Records & Ghosts (callback == 5) inside Pack B: must not touch Pack A or Retail.
    require(csm.handle_menu_reset(true, ctx.menu, enh_profile, &perr), perr);

    // Return to Pack A: Pack A unlocks, records, and ghost must all restore intact!
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_a,
                                   retail_load_fn, nullptr, &perr),
            "return to Pack A failed: " + perr);
    require(ctx.menu.saved_settings().menu_setting_player_count == 3 &&
                ctx.menu.saved_settings().difficulty_tier == 2 &&
                ctx.menu.saved_settings().track_records[0][0].names[0][0] == 'P',
            "Pack A unlocks and best times must restore after switching away and back");

    // Verify dead cc["records"] is not written by save_session_state.
    require(!enh_profile.save_data().custom_content().contains("records"),
            "save_session_state must not emit redundant custom_content.records");

    // Return to Retail: overlay_vfs disabled, retail files byte-identical!
    rd::enhanced::CustomSessionRequest req_retail{};
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_retail,
                                   retail_load_fn, nullptr, &perr),
            "return to Retail failed: " + perr);
    require(!csm.active() && !overlay_vfs.enabled(), "Retail transition must disable overlays");
    require(read_exact_file_bytes(btz_path) == btz_snapshot,
            "IGN_WIN.BTZ was mutated during custom session lifecycle!");
    require(read_exact_file_bytes(retail_gst_path) == gst_snapshot,
            "GHOSTS/TRACK0.GST was mutated during custom session lifecycle!");

    // Preserve ctx.intro.requested when transitioning outside menu (!was_in_menu).
    ctx.game.menu_state = 0;
    ctx.intro.requested = true;
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_a,
                                   retail_load_fn, nullptr, &perr),
            "transition to Pack A (!was_in_menu) failed: " + perr);
    require(ctx.intro.requested, "transition_session must preserve intro.requested before menu");

    // Initialize menu pool & samples when transitioning inside menu (was_in_menu).
    struct StubAudio final : rd::hal::IAudioOutput {
        rd::u32 sample_rate() const noexcept override { return 22050u; }
        void submit_pcm_s16(std::span<const rd::i16>) override {}
    } stub_audio;
    ctx.services.audio = &stub_audio;
    ctx.game.menu_state = 1;
    ctx.menu_samples.clear();
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_b,
                                   retail_load_fn, nullptr, &perr),
            "transition to Pack B (was_in_menu) failed: " + perr);
    require(ctx.game.main_state == 0 && ctx.game.menu_state == 1 &&
                ctx.menu_samples.get(0, 0, 0) != nullptr,
            "transition_session (was_in_menu) must re-init menu state and load menu audio bank 0");
    ctx.services.audio = nullptr;

    // Preserve active LAN INetworkTransport across Custom -> Retail transition.
    struct StubNet final : rd::hal::INetworkTransport {
        int close_calls = 0;
        void close_session() override { ++close_calls; }
        Setup setup_session() override { return Setup::host; }
        void poll_players() override {}
        bool active() const noexcept override { return true; }
        bool send(rd::u32, std::span<const rd::u8>) override { return false; }
        std::size_t receive(rd::u32&, std::span<rd::u8>) override { return 0; }
    } stub_net;
    ctx.services.network = &stub_net;
    ctx.menu.active_page = 14;
    require(csm.transition_session(engine, retail_vfs, overlay_vfs, enh_profile, req_retail,
                                   retail_load_fn, nullptr, &perr),
            "Custom -> Retail LAN transition failed: " + perr);
    require(stub_net.close_calls == 0 && ctx.services.network == &stub_net &&
                ctx.menu.active_page == 14,
            "transition_session must preserve active LAN session and page 14");
    ctx.services.network = nullptr;

    engine.shutdown();
    std::cout << "  [OK] Phase 7 car bank assembly, strict save/ghost isolation & CUSTOM CARS menu verified\n";
}

void test_classic_3dfx_config_preset() {
    using namespace rd::enhanced;
    const EnhancedConfig cfg = make_classic_3dfx_config();
    require(cfg.display_mode == DisplayMode::windowed, "Classic 3Dfx must default to windowed");
    require(cfg.resolution_mode == ResolutionMode::custom && cfg.custom_width == 640 &&
                cfg.custom_height == 480,
            "Classic 3Dfx must lock custom 640x480");
    require(cfg.aspect_mode == AspectMode::aspect_4_3, "Classic 3Dfx must lock 4:3");
    require(cfg.hud_scale == HudScale::x1, "Classic 3Dfx must lock 1x HUD scale");
    require(cfg.fps_limit == FpsLimit::fps_36 && !cfg.interpolation,
            "Classic 3Dfx must lock 36 Hz uninterpolated clock");
    require(cfg.menu_filter == MenuFilter::nearest &&
                cfg.menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3,
            "Classic 3Dfx must lock nearest 4:3 menu presentation");
    require(!cfg.procedural_chrome && cfg.hd_fonts == HdFonts::lft && !cfg.hd_textures &&
                !cfg.use_hd_fonts(),
            "Classic 3Dfx must disable HD chrome, fonts, and textures");
    require(cfg.tfx_effects == TfxEffectsMode::on &&
                cfg.texture_filter_3d == TextureFilter3D::bilinear,
            "Classic 3Dfx must lock tfx_effects=on and texture_filter_3d=bilinear");
    require(cfg.classic_resolution == ClassicResolution::res_640x480 && !cfg.repair_track_seams &&
                !cfg.perf_overlay,
            "Classic 3Dfx must lock 640x480 resolution and disable seam stitch/perf overlay");
    require(cfg.enabled_packs.empty(), "Classic 3Dfx must not enable asset packs");
    for (const auto& s : cfg.track_overrides) require(s.empty(), "track_overrides must be empty");
    for (const auto& s : cfg.car_overrides) require(s.empty(), "car_overrides must be empty");

    const auto solo = compute_viewport_layout(1280, 720, cfg, false);
    require(solo.render_w == 640 && solo.render_h == 480 && solo.uses_fbo &&
                solo.canvas.x == 0 && solo.canvas.y == 0 && solo.canvas.w == 640 &&
                solo.canvas.h == 480 && solo.view_count == 1,
            "Classic 3Dfx solo layout mismatch");
    const auto split = compute_viewport_layout(1280, 720, cfg, true);
    require(split.render_w == 640 && split.render_h == 480 && split.view_count == 2 &&
                split.views[0].h == 480 && split.views[1].h == 480 &&
                split.views[0].w < 640 && split.views[1].w < 640,
            "Classic 3Dfx split layout mismatch");
    require(compute_hud_scale(480, cfg.hud_scale) == 1,
            "Classic 3Dfx HUD scale at 480p must be 1");
    std::cout << "  [OK] Classic 3Dfx preset config & 640x480 4:3 layout verified\n";
}

void test_step4_3dfx_config_and_resolution(const std::filesystem::path& tmp) {
    using namespace rd::enhanced;
    // 1. Full truth table for use_3dfx_effects and use_3d_bilinear.
    constexpr TfxEffectsMode kModes[3] = {
        TfxEffectsMode::auto_select, TfxEffectsMode::on, TfxEffectsMode::off};
    constexpr TextureFilter3D kFilters[3] = {
        TextureFilter3D::auto_select, TextureFilter3D::nearest, TextureFilter3D::bilinear};
    for (bool avail : {false, true}) {
        for (auto mode : kModes) {
            for (auto flt : kFilters) {
                EnhancedConfig c{};
                c.tfx_effects = mode;
                c.texture_filter_3d = flt;
                const bool expect_fx = avail && (mode != TfxEffectsMode::off);
                const bool expect_bilin = (flt == TextureFilter3D::bilinear) ||
                                          (flt == TextureFilter3D::auto_select && expect_fx);
                require(c.use_3dfx_effects(avail) == expect_fx,
                        "use_3dfx_effects truth table mismatch");
                require(c.use_3d_bilinear(avail) == expect_bilin,
                        "use_3d_bilinear truth table mismatch");
            }
        }
    }

    // 2. JSON round-trip for every enum combination.
    const auto cfg_path = tmp / "step4_enhanced.json";
    for (auto mode : kModes) {
        for (auto flt : kFilters) {
            EnhancedConfig saved{};
            saved.tfx_effects = mode;
            saved.texture_filter_3d = flt;
            std::string err;
            require(save_enhanced_config(cfg_path, saved, &err),
                    "save_enhanced_config failed: " + err);
            EnhancedConfig loaded{};
            require(load_enhanced_config(cfg_path, loaded, &err),
                    "load_enhanced_config failed: " + err);
            require(loaded.tfx_effects == mode && loaded.texture_filter_3d == flt,
                    "3Dfx config JSON round-trip mismatch");
        }
    }

    // 3. Backwards-compatible load when keys are omitted -> defaults to auto_select.
    const auto legacy_path = tmp / "step4_legacy.json";
    {
        std::ofstream out(legacy_path);
        out << R"({"schema_version":1,"hd_textures":false})" << '\n';
    }
    EnhancedConfig legacy{};
    std::string err;
    require(load_enhanced_config(legacy_path, legacy, &err),
            "load_enhanced_config legacy failed: " + err);
    require(!legacy.hd_textures && legacy.tfx_effects == TfxEffectsMode::auto_select &&
                legacy.texture_filter_3d == TextureFilter3D::auto_select,
            "legacy enhanced.json without 3Dfx keys must default both to auto");
    std::cout << "  [OK] Step 4 3Dfx config truth table, JSON round-trip & legacy defaults verified\n";
}

void test_batch_b_angle_and_particle_interp() {
    using namespace rd::enhanced;

    // Fast wrap_angle_tenths / lerp_angle_tenths edge cases
    require(wrap_angle_tenths(0.0) == 0.0, "wrap 0");
    require(wrap_angle_tenths(1234.5) == 1234.5, "wrap in-range");
    require(std::abs(wrap_angle_tenths(-10.0) - 3590.0) < 1e-9, "wrap -10");
    require(std::abs(wrap_angle_tenths(-3600.0) - 0.0) < 1e-9, "wrap -3600");
    require(std::abs(wrap_angle_tenths(3600.0) - 0.0) < 1e-9, "wrap 3600");
    require(std::abs(wrap_angle_tenths(3610.0) - 10.0) < 1e-9, "wrap 3610");
    require(std::abs(wrap_angle_tenths(7215.0) - 15.0) < 1e-9, "wrap 7215");
    require(std::abs(wrap_angle_tenths(-7215.0) - 3585.0) < 1e-9, "wrap -7215");
    require(wrap_angle_tenths(std::numeric_limits<double>::quiet_NaN()) == 0.0, "wrap NaN");
    require(wrap_angle_tenths(std::numeric_limits<double>::infinity()) == 0.0, "wrap Inf");
    require(std::abs(lerp_angle_tenths(-10.0, 3610.0, 0.5) - 0.0) < 1e-9, "lerp -10->3610");
    require(std::abs(lerp_angle_tenths(7190.0, -7190.0, 0.5) - 0.0) < 1e-9, "lerp 7190->-7190");

    // set_interpolate_particles(false) suppresses particle & weather interpolation
    rd::EngineContext ctx;
    ctx.world.track.index = 0;
    ctx.world.racers.resize(1);
    ctx.world.cameras.resize(1);
    ctx.lisa.spatial_objects.resize(2);
    ctx.lisa.spatial_objects[0].linked = true;
    ctx.lisa.spatial_objects[0].position = {10, 0, 0};
    ctx.lisa.spatial_objects[1].linked = true;
    ctx.lisa.spatial_objects[1].position = {20, 0, 0};

    ctx.world.scene.scenery_particles.resize(1);
    ctx.world.scene.scenery_particles[0].object = {0};
    ctx.world.scene.scenery_particles[0].runtime_state = 1;
    ctx.world.scene.particle_pool[0].kind = rd::RaceParticle::Kind::smoke;
    ctx.world.scene.particle_pool[0].age = 1;
    ctx.world.scene.particle_pool[0].lifetime = 10;

    ctx.world.scene.weather.objects.resize(1);
    ctx.world.scene.weather.objects[0].object = {1};
    ctx.world.scene.weather.objects[0].runtime_state = 1;

    InterpolationState interp;
    require(interp.interpolate_particles(), "default interpolate_particles must be true");
    interp.capture_before_tick(ctx);
    ctx.lisa.spatial_objects[0].position = {50, 0, 0};
    ctx.world.scene.particle_pool[0].age = 2;
    ctx.lisa.spatial_objects[1].position = {60, 0, 0};
    interp.capture_after_tick(ctx);
    require(std::abs(interp.interpolated_object(0, 0.5).position[0] - 30.0) < 1e-9,
            "particle should interpolate when enabled");
    require(std::abs(interp.interpolated_object(1, 0.5).position[0] - 40.0) < 1e-9,
            "weather should interpolate when enabled");

    // Disable mid-stream: previously tagged handles revert and snap to curr position
    interp.set_interpolate_particles(false);
    require(!interp.interpolate_particles(), "interpolate_particles should be false");
    interp.capture_before_tick(ctx);
    ctx.lisa.spatial_objects[0].position = {90, 0, 0};
    ctx.world.scene.particle_pool[0].age = 3;
    ctx.lisa.spatial_objects[1].position = {100, 0, 0};
    interp.capture_after_tick(ctx);
    require(std::abs(interp.interpolated_object(0, 0.5).position[0] - 90.0) < 1e-9,
            "particle should snap when disabled");
    require(std::abs(interp.interpolated_object(1, 0.5).position[0] - 100.0) < 1e-9,
            "weather should snap when disabled");

    // MenuGraphics generation counter defaults & invalidation
    require(ctx.menu_graphics.panel_generation == 0u, "panel_generation defaults 0");
    require(ctx.menu_graphics.overlay_generation == 0u, "overlay_generation defaults 0");
    require(!ctx.menu_graphics.overlay_cache_valid, "overlay_cache_valid defaults false");
    ctx.menu_graphics.overlay_cache_valid = true;
    ctx.menu_graphics.invalidate_overlay_cache();
    require(!ctx.menu_graphics.overlay_cache_valid && ctx.menu_graphics.overlay_generation == 1u,
            "invalidate_overlay_cache must clear valid flag and bump generation");

    std::cout << "  [OK] Batch B angle fast path, particle interp toggle & overlay generation\n";
}

} // namespace

int main() {
    try {
        ScopedTempDir tmp("suite");
        test_shared_display_preferences();
        test_enhanced_clock();
        test_video_proxy();
        test_input_proxy();
        test_free_camera_controller();
        test_settings_menu_and_btz_safety(tmp.path);
        test_network_dialog_state();
        test_delayed_car_click();
        test_menu_wipe();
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
        test_locked_graphics_mask();
        test_incremental_interpolation_parity();
        test_skip_render_only_grid_links();
        test_track_overlay_vfs_and_config(tmp.path);
        test_phase5_audio_and_music(tmp.path);
        test_phase6_config(tmp.path);
        test_phase7_custom_sessions(tmp.path);
        test_classic_3dfx_config_preset();
        test_step4_3dfx_config_and_resolution(tmp.path);
        test_batch_b_angle_and_particle_interp();
        std::cout << "rd_enhanced_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_enhanced_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
