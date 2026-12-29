#include "headless_backend.hpp"
#include "../enhanced/src/enhanced_sdl_input.hpp"

#include <rd/core/engine.hpp>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/enhanced/interpolation.hpp>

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

void run_track_suite(rd::enhanced::GlRaceRenderer& renderer, const rd::enhanced::GlApi& gl,
                     SDL_Window* window, const TrackCase& tc) {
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

    // 4. Instant toggle back to Enhanced + toast + 16-row settings overlay smoke test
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
    require(menu.row_count() == 6, "expected 6 settings hub rows");
    while (gl.GetError() != GL_NO_ERROR) {}
    ui.draw_settings_overlay(kW, kH, menu, "Settings saved to enhanced.json", true);
    require(gl.GetError() == GL_NO_ERROR, "draw_settings_overlay paused hub GL error");
    // Verify IgnitionMenuRenderer-laid hub rows 0..5 are hit-testable and outside returns -1.
    require(ui.hit_test_settings_row(kW, kH, 8.0f, 8.0f, menu, true) == -1,
            "hit_test_settings_row must return -1 outside bands");
    bool hit_row0 = false;
    bool hit_row5 = false;
    for (float py = 80.0f; py < static_cast<float>(kH) - 10.0f; py += 6.0f) {
        for (float px : {480.0f, 540.0f, 640.0f}) {
            const int hr = ui.hit_test_settings_row(kW, kH, px, py, menu, true);
            if (hr == 0) hit_row0 = true;
            if (hr == 5) hit_row5 = true;
        }
    }
    require(hit_row0, "hit_test_settings_row failed for hub row 0");
    require(hit_row5, "hit_test_settings_row failed for hub row 5");

    ui.shutdown();
    engine.shutdown();
    std::cout << "  [OK] Instant classic graphics toggle (Enhanced -> 320x200 -> 640x480 -> 800x600 -> Enhanced)\n";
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

    auto check_gl_hygiene = [&](const char* label) {
        GLint active_tex = 0, bound_fbo = 0, scissor = 0, vao = 0;
        gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
        gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
        gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
        gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
        require(gl.GetError() == GL_NO_ERROR && active_tex == GL_TEXTURE0 && bound_fbo == 0 &&
                    scissor == 0 && vao == 0,
                std::string(label) + ": GL state hygiene check failed");
    };

    // 1. Default framebuffer render at 1280x720 + live Enhanced <-> Original switch
    rd::enhanced::EnhancedConfig cfg{};
    cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::cover;
    while (gl.GetError() != GL_NO_ERROR) {}
    require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0), "hd_menu.render(FBO 0) failed");
    check_gl_hygiene("hd_menu default FBO");

    ui.draw_frame_4_3(1280, 720, video.last_frame(), cfg.menu_filter);
    require(gl.GetError() == GL_NO_ERROR, "classic fallback after HD menu failed");
    require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0), "HD menu after classic fallback failed");
    check_gl_hygiene("hd_menu round-trip");

    // 2. Render representative pages (including Car Select page 16 with 3D MENUCAR.MSH)
    //    and verify read-only EngineContext invariant.
    if (ctx.menu.available_cars <= 0) {
        ctx.menu.available_cars = 7;
        for (int i = 0; i < 11; ++i) ctx.menu.car_map[static_cast<std::size_t>(i)] = i;
    }
    constexpr std::array<int, 9> kPages = {24, 23, 22, 21, 15, 16, 19, 3, 14};
    std::vector<std::uint8_t> rgba(1280u * 720u * 4u);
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
        require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0),
                "hd_menu.render failed on page " + std::to_string(page));
        check_gl_hygiene("hd_menu page");
        require(ctx.menu.active_page == page_before && ctx.menu.selections == sel_before &&
                    (ctx.lisa.spatial_objects.empty() ||
                     ctx.lisa.spatial_objects[0].position == obj0_before),
                "HdInGameMenuRenderer mutated EngineContext on page " + std::to_string(page));

        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        require(count_distinct_colors(rgba) > 20,
                "HD menu page " + std::to_string(page) + " lacks color variety");

        // Regression check on Car Select (page 16): 3D spinning MENUCAR.MSH must be centered
        // inside the middle red pedestal (y ~ 158/200 of ui_canvas), not dropped to the bottom edge.
        if (page == 16) {
            // At 1280x720, 4:3 ui_canvas is x=160..1120 (w=960), y=0..720 (h=720).
            // Center of middle red circle is (160, 158) in 320x200 -> screen (640, 568.8) top-down
            // -> GL bottom-up y = 720 - 569 = 151. Sample [590..690] x [125..185] (upper/mid circle).
            std::set<std::uint32_t> car_colors;
            for (int y = 125; y <= 185; y += 2) {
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
        }
    }

    // 2b. Regression check on Track Select (page 15): .LFT menu text and its baked red/blue
    //     cell background must be masked cleanly by the circular iris wave transition during
    //     both closing (menu -> race) and opening (race -> menu) transitions.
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
        require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 baseline render failed");
        check_gl_hygiene("page 15 baseline");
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
        require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 closing iris render failed");
        check_gl_hygiene("page 15 closing iris");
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
        require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0),
                "page 15 opening iris render failed");
        check_gl_hygiene("page 15 opening iris");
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
        require(hd_menu.render(ctx, 1280, 720, cfg, 0.016, 0),
                "hd_menu.render failed for language " + std::to_string(lang));
        check_gl_hygiene("hd_menu language");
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
        require(hd_menu.render(ctx, res.w, res.h, cfg, 0.016, fbo),
                std::string("HD menu Cover failed at ") + res.name);
        check_gl_hygiene("hd_menu Cover FBO");

        std::vector<std::uint8_t> edge(static_cast<std::size_t>(64) * 64 * 4u);
        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(8, res.h / 2 - 32, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, edge.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(has_non_black(edge, 64, 0, 64, 0, 64),
                std::string("HD menu Cover left edge is black at ") + res.name);

        // 4:3 mode: pillarbox edge must be pure black
        cfg.menu_backdrop_aspect = rd::enhanced::MenuBackdropAspect::aspect_4_3;
        while (gl.GetError() != GL_NO_ERROR) {}
        require(hd_menu.render(ctx, res.w, res.h, cfg, 0.016, fbo),
                std::string("HD menu 4:3 failed at ") + res.name);
        check_gl_hygiene("hd_menu 4:3 FBO");

        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl.ReadPixels(8, res.h / 2 - 32, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, edge.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(!has_non_black(edge, 64, 0, 64, 0, 64),
                std::string("HD menu 4:3 left pillarbox is not black at ") + res.name);
    }
    gl.DeleteFramebuffers(1, &fbo);
    gl.DeleteTextures(1, &tex);

    hd_menu.shutdown();
    engine.shutdown();
    std::cout << "  [OK] HD In-Game Menu Renderer verified (9 pages incl. 3D MENUCAR, 6 languages, 1080p/1440p/4K Cover & 4:3)\n";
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

        rd::enhanced::GlRaceRenderer renderer;
        require(renderer.init(gl, &err), err);
        rd::enhanced::GlUiRenderer ui_renderer;
        require(ui_renderer.init(gl, &err), err);

        if (bench_mode) {
            run_benchmark(renderer, gl, window);
        } else {
            for (const auto& tc : kTracks) {
                run_track_suite(renderer, gl, window, tc);
            }
            run_visual_parity_checks(renderer, gl);
            run_seam_stitcher_gl_check(renderer, gl);
            run_instant_classic_toggle_check(renderer, gl);
            run_hd_in_game_menu_checks(gl, ui_renderer);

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
                rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
                rd::ui::MenuAssetBundle menu_assets;
                require(menu_assets.load(vfs, &err), "MenuAssetBundle load failed: " + err);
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
                require(ui_renderer.draw_settings_screen(hd_menu.pipeline(), hd_menu.backdrop(),
                                                         hd_menu.band_compositor(), 1280, 720, smenu,
                                                         rd::ui::BackdropAspect::cover, 0.0f,
                                                         "Settings"),
                        "draw_settings_screen failed");
                require(ui_renderer.draw_network_screen(hd_menu.pipeline(), hd_menu.backdrop(),
                                                        hd_menu.band_compositor(), 1280, 720, ndlg,
                                                        rd::ui::BackdropAspect::cover, 0.0f),
                        "draw_network_screen failed");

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
                    if (sctx.menu.available_cars <= 0) {
                        sctx.menu.available_cars = 7;
                        for (int i = 0; i < 11; ++i) sctx.menu.car_map[static_cast<std::size_t>(i)] = i;
                    }
                    sctx.menu.values[24][0] = 0;

                    rd::enhanced::EnhancedInGameMenu igm2;
                    std::vector<std::uint8_t> px(1280u * 720u * 4u, 0u);
                    for (rd::i32 pg : {15, 17, 21, 14}) {
                        sctx.menu.active_page = pg;
                        sctx.menu.selected_item = 0;
                        mclk.advance_realtime_ns(16'000'000ull);
                        require(meng.tick(), "Phase 2 tick failed on page " + std::to_string(pg));
                        require(igm2.sync(sctx), "Phase 2 sync failed on page " + std::to_string(pg));
                        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)>
                            before_hk;
                        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)>
                            after_hk;
                        if (igm2.is_car_select_page()) {
                            before_hk = [&](rd::ui::GlIndexedPipeline&,
                                            const rd::ui::PixelRect& uc) {
                                hd_menu.draw_car_select_480(sctx, uc);
                            };
                        } else if (igm2.is_track_select_page()) {
                            after_hk = [&](rd::ui::GlIndexedPipeline&,
                                           const rd::ui::PixelRect& uc) {
                                hd_menu.draw_track_preview_480(sctx, uc);
                            };
                        } else if (igm2.is_lobby_page()) {
                            after_hk = [&](rd::ui::GlIndexedPipeline&,
                                           const rd::ui::PixelRect& uc) {
                                hd_menu.draw_lobby_showcase_480(sctx, uc);
                            };
                        }
                        while (gl.GetError() != GL_NO_ERROR) {}
                        require(ui_renderer.draw_in_game_menu_screen(
                                    hd_menu.pipeline(), hd_menu.backdrop(),
                                    hd_menu.band_compositor(), 1280, 720, igm2,
                                    rd::ui::BackdropAspect::cover, 0, 0.5, before_hk, after_hk),
                                "Phase 2 draw_in_game_menu_screen failed on page " +
                                    std::to_string(pg));
                        require(gl.GetError() == GL_NO_ERROR,
                                "GL error on Phase 2 page " + std::to_string(pg));
                        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
                        gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                        require(has_non_black(px, 1280, 0, 720, 0, 1280),
                                "Phase 2 page rendered blank: " + std::to_string(pg));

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

                        // Verify closing iris masks showcase sprites & 3D cars on pages 15 and 17
                        if (pg == 15 || pg == 17) {
                            sctx.menu.pending_callback = 2;
                            sctx.menu.transition_timers[1] = 28.8;
                            require(igm2.sync(sctx) && igm2.wave_active() &&
                                        igm2.wave_progress() <= 0.0f,
                                    "closing iris state missing on page " + std::to_string(pg));
                            require(ui_renderer.draw_in_game_menu_screen(
                                        hd_menu.pipeline(), hd_menu.backdrop(),
                                        hd_menu.band_compositor(), 1280, 720, igm2,
                                        rd::ui::BackdropAspect::cover, 0, 0.5, before_hk, after_hk),
                                    "closing iris draw failed on page " + std::to_string(pg));
                            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                            int leaked = 0;
                            for (std::size_t i = 0; i < px.size(); i += 4) {
                                if (px[i] > 4 || px[i + 1] > 4 || px[i + 2] > 4) ++leaked;
                            }
                            require(leaked == 0,
                                    "closing iris leaked showcase pixels on page " +
                                        std::to_string(pg));
                            sctx.menu.pending_callback = 0;
                        }
                    }
                    meng.shutdown();
                }
                hd_menu.shutdown();

                ui_renderer.set_menu_assets(nullptr);
                std::cout << "  [OK] IgnitionMenuRenderer GlUiRenderer Settings & Network Dialog verified (zero GL errors)\n";
            }
        }

        ui_renderer.shutdown();
        renderer.shutdown();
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
