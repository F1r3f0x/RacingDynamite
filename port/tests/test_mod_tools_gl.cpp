#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/mod_tools/asset_pack_inspector_tool.hpp>
#include <rd/mod_tools/imgui_host.hpp>
#include <rd/mod_tools/mod_tool.hpp>
#include <rd/mod_tools/offscreen_viewport.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/track_inspector_tool.hpp>
#include <rd/ui/gl_frame_blitter.hpp>

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
}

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

} // namespace

int main() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "rd_mod_tools_gl_tests: SKIP (build/port-assets/data not found)\n";
        return 77;
    }

    const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
    const std::filesystem::path ini_dir =
        (scratch && scratch[0]) ? (std::filesystem::path(scratch) / "rd_mod_tools_gl_test")
                                : (std::filesystem::temp_directory_path() / "rd_mod_tools_gl_test");
    const std::filesystem::path ini_path = ini_dir / "mod_tools_imgui.ini";

    rd::mod_tools::ImGuiHost host;
    rd::mod_tools::ImGuiHostConfig hcfg{};
    hcfg.title = "rd_mod_tools_gl_tests";
    hcfg.width = 1280;
    hcfg.height = 720;
    hcfg.hidden = true;
    hcfg.vsync = false;
    hcfg.ini_path = ini_path;

    std::string err;
    if (!host.open(hcfg, &err)) {
        std::cout << "rd_mod_tools_gl_tests: SKIP (" << err << ")\n";
        return 77;
    }

    int rc = 0;
    try {
        const auto& gl = host.gl();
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

        rd::enhanced::GlRaceRenderer race_renderer;
        require(race_renderer.init(gl, &err), "GlRaceRenderer::init failed: " + err);
        rd::ui::GlFrameBlitter frame_blitter;
        require(frame_blitter.init(gl, &err), "GlFrameBlitter::init failed: " + err);
        rd::mod_tools::OffscreenViewport viewport;
        require(viewport.init(gl), "OffscreenViewport::init failed");
        require(viewport.ensure_size(640, 360), "OffscreenViewport 640x360 failed");
        require(viewport.ensure_size(960, 540), "OffscreenViewport resize 960x540 failed");

        // Load CANADA track into EngineContext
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
        require(engine.init(), "engine.init failed");
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "menu init tick failed");
        }
        ctx.menu.selections[23] = 0;
        ctx.menu.selections[18] = 1;
        ctx.menu.selections[15] = 0;
        ctx.menu.values[10][0] = 0;
        ctx.menu.values[10][1] = 3;
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            require(engine.tick(), "track load tick failed");
        }
        clock.enter_race_mode();
        for (int i = 0; i < 200 && (i < 6 || (ctx.world.timing.countdown >= 0.0 &&
                                              ctx.world.timing.countdown < 100.0));
             ++i) {
            clock.advance_one_race_step();
            require(engine.tick(), "countdown tick failed");
        }

        const auto stats = rd::mod_tools::analyze_track(ctx);
        rd::mod_tools::FreeFlyCamera cam;
        rd::gfx::LisaCamera race_cam = ctx.lisa.camera;
        ctx.world.set_race_view(race_cam, 0);
        cam.sync_from_camera(race_cam);
        cam.enabled = true;

        rd::enhanced::EnhancedConfig enh_cfg{};
        enh_cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
        enh_cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;

        // 1. Offscreen Enhanced render with FreeFlyCamera override & draw_hud=false
        while (gl.GetError() != GL_NO_ERROR) {}
        const auto override_cam = cam.to_lisa_camera();
        rd::enhanced::RaceRenderTarget target{};
        target.target_fbo = viewport.fbo();
        target.draw_hud = false;
        target.camera_override = &override_cam;
        race_renderer.render_race(ctx, viewport.width(), viewport.height(), enh_cfg, nullptr, 1.0,
                                  target);
        check_gl_hygiene("offscreen enhanced race render");

        std::vector<std::uint8_t> rgba(
            static_cast<std::size_t>(viewport.width()) * viewport.height() * 4u);
        gl.BindFramebuffer(GL_FRAMEBUFFER, viewport.fbo());
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(0, 0, viewport.width(), viewport.height(), GL_RGBA, GL_UNSIGNED_BYTE,
                      rgba.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(count_distinct_colors(rgba) > 20, "offscreen enhanced viewport lacks color variety");

        // 2. Offscreen Classic 320x200 preview into viewport.fbo() via GlFrameBlitter
        while (gl.GetError() != GL_NO_ERROR) {}
        frame_blitter.draw_indexed_4_3(viewport.width(), viewport.height(), 320, 200,
                                       ctx.primary_surface.pixels, ctx.primary_surface.palette,
                                       (1ull << 62) | 1ull, rd::ui::BlitFilter::nearest,
                                       viewport.fbo());
        check_gl_hygiene("offscreen classic blitter");
        gl.BindFramebuffer(GL_FRAMEBUFFER, viewport.fbo());
        gl.ReadPixels(0, 0, viewport.width(), viewport.height(), GL_RGBA, GL_UNSIGNED_BYTE,
                      rgba.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
        require(count_distinct_colors(rgba) > 16, "offscreen classic viewport lacks color variety");
        // Verify left 4:3 pillarbox in 960x540 (16:9) is pure black
        for (int y = 60; y < 480; y += 8) {
            for (int x = 0; x < 100; x += 8) {
                const std::size_t off = (static_cast<std::size_t>(y) * viewport.width() + x) * 4u;
                require(rgba[off] == 0 && rgba[off + 1] == 0 && rgba[off + 2] == 0,
                        "offscreen classic preview left pillarbox not pure black");
            }
        }

        // 3. Full Dear ImGui dockspace + TrackSceneInspectorTool + AssetPackInspectorTool frames
        const auto packs_root = ini_dir / "packs";
        const auto pack_a = packs_root / "pack_a";
        const auto pack_b = packs_root / "pack_b";
        auto write_1x1_png = [](const std::filesystem::path& path, rd::u8 r, rd::u8 g, rd::u8 b) {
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
            require(out.good(), "failed to write test PNG");
        };
        write_1x1_png(pack_a / "ui" / "logo.png", 255, 0, 255);
        write_1x1_png(pack_b / "ui" / "logo.png", 0, 255, 192);
        {
            std::ofstream m1(pack_a / "pack.json", std::ios::binary);
            m1 << R"({"schema_version":1,"id":"pack_a","name":"Pack A","overrides":{"ui.logo":{"path":"ui/logo.png"}}})";
            std::ofstream m2(pack_b / "pack.json", std::ios::binary);
            m2 << R"({"schema_version":1,"id":"pack_b","name":"Pack B","overrides":{"ui.logo":{"path":"ui/logo.png"}}})";
        }

        rd::assets::PackOptions popts;
        popts.profile_packs = packs_root;
        popts.enabled_packs = {"pack_a", "pack_b"};

        rd::mod_tools::ModToolRegistry registry;
        registry.add(std::make_unique<rd::mod_tools::TrackSceneInspectorTool>());
        auto pack_inspector = std::make_unique<rd::mod_tools::AssetPackInspectorTool>();
        auto* pack_inspector_ptr = pack_inspector.get();
        pack_inspector_ptr->init(gl, popts);
        require(pack_inspector_ptr->reload(false), "AssetPackInspectorTool initial reload failed");
        require(pack_inspector_ptr->discovered_packs().size() == 2 &&
                    pack_inspector_ptr->active_image_count() == 1 &&
                    pack_inspector_ptr->preview_texture("ui.logo") != 0,
                "AssetPackInspectorTool initial state mismatch");
        const auto* logo_origin = pack_inspector_ptr->registry().find_origin("ui.logo");
        require(logo_origin && logo_origin->pack_id == "pack_b",
                "AssetPackInspectorTool expected pack_b to win ui.logo");
        // Corrupt pack_b manifest and verify reload(true) keeps previous valid texture & origin.
        {
            std::ofstream bad(pack_b / "pack.json", std::ios::binary | std::ios::trunc);
            bad << "{ invalid json";
        }
        require(!pack_inspector_ptr->reload(true) && !pack_inspector_ptr->last_reload_ok() &&
                    !pack_inspector_ptr->diagnostics().empty(),
                "AssetPackInspectorTool must fail reload on corrupt manifest");
        require(pack_inspector_ptr->preview_texture("ui.logo") != 0 &&
                    pack_inspector_ptr->registry().find_origin("ui.logo") != nullptr &&
                    pack_inspector_ptr->registry().find_origin("ui.logo")->pack_id == "pack_b",
                "AssetPackInspectorTool must preserve previous valid state on failed reload");
        registry.add(std::move(pack_inspector));
        registry.notify_track_loaded(ctx, stats);

        bool classic_preview = false, show_hud = false, sim_paused = true, step_one = false;
        bool vp_hovered = false, vp_focused = false;
        rd::i32 req_track = 0, sel_plc = 0, want_w = 960, want_h = 540;
        for (int f = 0; f < 2; ++f) {
            while (gl.GetError() != GL_NO_ERROR) {}
            host.begin_frame();
            rd::mod_tools::ModToolContext tctx{};
            tctx.engine_ctx = &ctx;
            tctx.stats = &stats;
            tctx.camera = &cam;
            tctx.config = &enh_cfg;
            tctx.render_stats = &race_renderer.last_stats();
            tctx.viewport = &viewport;
            tctx.classic_preview = &classic_preview;
            tctx.show_hud = &show_hud;
            tctx.sim_paused = &sim_paused;
            tctx.step_one_tick = &step_one;
            tctx.requested_track = &req_track;
            tctx.selected_placement = &sel_plc;
            tctx.viewport_hovered = &vp_hovered;
            tctx.viewport_focused = &vp_focused;
            tctx.desired_vp_w = &want_w;
            tctx.desired_vp_h = &want_h;
            registry.draw_all(tctx);
            host.end_frame();
            check_gl_hygiene("ImGuiHost end_frame");
        }

        pack_inspector_ptr->shutdown();
        engine.shutdown();
        viewport.shutdown();
        frame_blitter.shutdown();
        race_renderer.shutdown();
        std::cout << "  [OK] ImGuiHost, OffscreenViewport (Enhanced + Classic), TrackSceneInspectorTool and AssetPackInspectorTool verified\n";
        std::cout << "rd_mod_tools_gl_tests: ALL PASSED (OpenGL " << gl.major_version << "."
                  << gl.minor_version << ")\n";
    } catch (const std::exception& e) {
        std::cerr << "rd_mod_tools_gl_tests FAILED: " << e.what() << '\n';
        rc = 1;
    }

    host.close();
    std::filesystem::remove_all(ini_dir, ec);
    return rc;
}
