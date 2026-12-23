#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>

#include <SDL3/SDL.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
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

constexpr std::array<TrackCase, 4> kTracks = {{
    {0, "CANADA", false},
    {2, "CARIB", false},
    {4, "AUSTRIA", false},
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

    int fb_w = 0, fb_h = 0;
    SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
    if (fb_w <= 0 || fb_h <= 0) {
        fb_w = 1280;
        fb_h = 720;
    }

    // Smoke-check the GPU countdown wave transition shader while countdown is in [0, 100)
    for (int i = 0; i < 6; ++i) {
        clock.advance_one_race_step();
        require(engine.tick(), "race tick failed: " + ctx.world.load_error);
    }
    video.set_in_race(true);
    if (ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0) {
        while (gl.GetError() != GL_NO_ERROR) {}
        rd::enhanced::EnhancedConfig wave_cfg;
        wave_cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
        renderer.render_race(ctx, fb_w, fb_h, wave_cfg);
        require(gl.GetError() == GL_NO_ERROR,
                std::string(tc.name) + " countdown wave GL error");
    }

    // Advance until countdown iris wave has fully opened so the 3D scene fills the viewport
    for (int i = 0; i < 200 && ctx.world.timing.countdown >= 0.0 && ctx.world.timing.countdown < 100.0;
         ++i) {
        clock.advance_one_race_step();
        require(engine.tick(), "countdown tick failed: " + ctx.world.load_error);
    }
    require(ctx.world.timing.countdown < 0.0 || ctx.world.timing.countdown >= 100.0,
            std::string(tc.name) + " countdown wave did not finish opening");

    // Check read-only invariant against ai_random and racer state
    const rd::u32 seed_before = ctx.world.ai_random;
    const auto r_before = ctx.world.racers[0];
    const auto fh_before = ctx.world.finish_hud;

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

        renderer.render_race(ctx, fb_w, fb_h, cfg);
        const GLenum err = gl.GetError();
        require(err == GL_NO_ERROR,
                std::string(tc.name) + " @ " + res.name + " GL error: " + std::to_string(err));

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
            renderer.render_race(ctx, fb_w, fb_h, cfg);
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
                ctx.world.finish_hud.age[0] == fh_before.age[0] &&
                ctx.world.finish_hud.frames[0] == fh_before.frames[0],
            "GlRaceRenderer must not mutate racers[0] or finish_hud");

    // Pause menu overlay smoke check
    ctx.platform.race_paused = 1;
    ctx.world.pause.scratch.assign(0x25800 + 320 * 100, 0);
    std::memset(ctx.world.pause.scratch.data() + 0x25800 + 20 * 320, 40, 320 * 40);
    rd::enhanced::EnhancedConfig cfg;
    cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
    renderer.render_race(ctx, 1280, 720, cfg);
    require(gl.GetError() == GL_NO_ERROR, "pause overlay GL error");

    engine.shutdown();
    std::cout << "  [OK] " << tc.name << " rendered across all 6 resolutions (Hor+, 4:3, Pause, read-only)\n";
}

} // namespace

int main() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "rd_enhanced_gl_tests: SKIP (build/port-assets/data not found)\n";
        return 0;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_Init video failed: " << SDL_GetError()
                  << ")\n";
        return 0;
    }
    const char* driver = SDL_GetCurrentVideoDriver();
    if (driver && std::strcmp(driver, "dummy") == 0) {
        SDL_Quit();
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_VIDEO_DRIVER=dummy has no OpenGL 3.3 context)\n";
        return 0;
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
        return 0;
    }
    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    if (!gl_ctx) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        std::cout << "rd_enhanced_gl_tests: SKIP (SDL_GL_CreateContext failed: " << SDL_GetError()
                  << ")\n";
        return 0;
    }

    int rc = 0;
    try {
        rd::enhanced::GlApi gl;
        std::string err;
        require(rd::enhanced::load_gl_api(gl, &err), err);

        rd::enhanced::GlRaceRenderer renderer;
        require(renderer.init(gl, &err), err);

        for (const auto& tc : kTracks) {
            run_track_suite(renderer, gl, window, tc);
        }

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
