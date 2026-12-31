#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/mod_tools/asset_pack_inspector_tool.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/editor_camera.hpp>
#include <rd/mod_tools/editor_help.hpp>
#include <rd/mod_tools/editor_overlay_renderer.hpp>
#include <rd/mod_tools/imgui_host.hpp>
#include <rd/mod_tools/mod_tool.hpp>
#include <rd/mod_tools/offscreen_viewport.hpp>
#include <rd/mod_tools/prop_preview_cache.hpp>
#include <rd/mod_tools/texture_palette_cache.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/track_inspector_tool.hpp>
#include <rd/mod_tools/viewport_picking.hpp>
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
                    pack_inspector_ptr->active_music_count() == 0 &&
                    pack_inspector_ptr->active_sfx_count() == 0 &&
                    pack_inspector_ptr->active_video_count() == 0 &&
                    pack_inspector_ptr->active_texture_count() == 0 &&
                    pack_inspector_ptr->active_custom_track_count() == 0 &&
                    pack_inspector_ptr->active_custom_car_count() == 0 &&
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

        // Exercise EditorOverlayRenderer, TexturePaletteCache, EditorCamera, ViewportPicker
        {
            rd::mod_tools::EditorOverlayRenderer overlays;
            require(overlays.init(gl, &err), "EditorOverlayRenderer::init failed: " + err);
            rd::mod_tools::TexturePaletteCache tcache;
            tcache.init(gl);
            tcache.rebuild_from_context(ctx);
            require(tcache.page_count() > 0 && tcache.texture_for_page(0) != 0,
                    "TexturePaletteCache expected decoded .TEX pages");

            rd::mod_tools::EditorCamera ecam;
            ecam.sync_from_camera(cam.to_lisa_camera());
            ecam.set_mode(rd::mod_tools::EditorCameraMode::orbit);
            ecam.set_mode(rd::mod_tools::EditorCameraMode::top_down);
            ecam.set_mode(rd::mod_tools::EditorCameraMode::free_fly);
            const auto lcam = ecam.to_lisa_camera();
            const auto basis = rd::enhanced::build_camera_basis(lcam, viewport.width(),
                                                               viewport.height(), 550.0, 550.0,
                                                               10.0);
            const auto ray = rd::mod_tools::screen_to_world_ray(basis, viewport.width() * 0.5f,
                                                                viewport.height() * 0.5f);
            (void)rd::mod_tools::pick_track_geometry(ctx.world.track, ray);

            // Verify PickFilter (props_only vs road_only) on a real prop in CANADA
            for (std::size_t pi = 0; pi < ctx.world.track.placements.objects.size(); ++pi) {
                const auto& po = ctx.world.track.placements.objects[pi];
                if ((po.model_type & 0x0FFF) == 200) {
                    const std::array<rd::f64, 3> ppos{po.pos_x + 25600.0,
                                                      static_cast<rd::f64>(po.pos_y),
                                                      po.pos_z + 25600.0};
                    const rd::mod_tools::WorldRay pray{
                        {ppos[0], ppos[1] + 500.0, ppos[2]}, {0.0, -1.0, 0.0}};
                    const auto prop_hit = rd::mod_tools::pick_track_geometry(
                        ctx.world.track, pray, true, nullptr, rd::mod_tools::PickFilter::props_only,
                        &ctx.world.scene.placements, true);
                    require(prop_hit.hit &&
                                (ctx.world.track.placements
                                     .objects[static_cast<std::size_t>(prop_hit.placement_index)]
                                     .model_type &
                                 0x0FFF) >= 150,
                            "PickFilter::props_only must hit a prop placement");
                    const auto road_hit = rd::mod_tools::pick_track_geometry(
                        ctx.world.track, pray, true, nullptr, rd::mod_tools::PickFilter::road_only,
                        &ctx.world.scene.placements, false);
                    require(!road_hit.hit ||
                                (ctx.world.track.placements
                                     .objects[static_cast<std::size_t>(road_hit.placement_index)]
                                     .model_type &
                                 0x0FFF) < 150,
                            "PickFilter::road_only must never return a prop");
                    break;
                }
            }

            // Verify 3-plane + 3-axis translate gizmo picking
            const std::array<rd::f64, 3> gorig{1000.0, 200.0, 3000.0};
            const rd::f64 glen = 200.0;
            const rd::f64 pmid = glen * 0.34;
            // XY plane (id 3, normal Z)
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0] + pmid, gorig[1] + pmid, gorig[2] + 300.0}, {0.0, 0.0, -1.0}},
                        gorig, glen) == 3,
                    "Expected XY plane (3) gizmo hit");
            // XZ plane (id 4, normal Y)
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0] + pmid, gorig[1] + 300.0, gorig[2] + pmid}, {0.0, -1.0, 0.0}},
                        gorig, glen) == 4,
                    "Expected XZ plane (4) gizmo hit");
            // YZ plane (id 5, normal X)
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0] + 300.0, gorig[1] + pmid, gorig[2] + pmid}, {-1.0, 0.0, 0.0}},
                        gorig, glen) == 5,
                    "Expected YZ plane (5) gizmo hit");
            // Single axes X=0, Y=1, Z=2
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0] + glen * 0.75, gorig[1], gorig[2] + 300.0}, {0.0, 0.0, -1.0}},
                        gorig, glen) == 0,
                    "Expected X axis (0) gizmo hit");
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0], gorig[1] + glen * 0.75, gorig[2] + 300.0}, {0.0, 0.0, -1.0}},
                        gorig, glen) == 1,
                    "Expected Y axis (1) gizmo hit");
            require(rd::mod_tools::pick_translate_gizmo(
                        {{gorig[0] + 300.0, gorig[1], gorig[2] + glen * 0.75}, {-1.0, 0.0, 0.0}},
                        gorig, glen) == 2,
                    "Expected Z axis (2) gizmo hit");

            const auto walls = rd::mod_tools::compute_open_wall_edges(ctx, false);
            rd::mod_tools::OverlaySettings oopts{};
            oopts.show_road_sequence = true;
            oopts.show_ai_splines = true;
            oopts.show_open_walls = true;
            oopts.show_srf_grid = true;
            oopts.show_plc_markers = true;
            oopts.show_selectable_highlight = true;
            rd::mod_tools::GizmoState gizmo{};
            gizmo.visible = true;
            gizmo.hovered_axis = 4;
            gizmo.origin = {ecam.position[0], ecam.position[1] - 200.0, ecam.position[2] + 500.0};
            overlays.begin(basis);
            overlays.draw_track_overlays(ctx, oopts, walls, 0, 0, 0, gizmo, 1,
                                         rd::mod_tools::PickFilter::props_only);
            overlays.draw_cursor_3d({ecam.position[0], ecam.position[1] - 200.0, ecam.position[2] + 400.0},
                                    90.0);
            overlays.flush(viewport.fbo(), viewport.width(), viewport.height());
            require(overlays.line_vertex_count() > 0 && overlays.tri_vertex_count() > 0,
                    "Expected non-empty overlay lines and full-geometry highlight triangles");

            // Verify PropPreviewCache deduplicates CANADA props and uploads valid GL textures
            rd::mod_tools::EditableTrackDocument theme_doc;
            require(theme_doc.load_from_vfs(vfs, 0, &err), "load_from_vfs CANADA failed: " + err);
            rd::mod_tools::PropPreviewCache prop_cache;
            prop_cache.init(gl);
            prop_cache.rebuild(theme_doc, ctx);
            require(!prop_cache.items().empty(), "PropPreviewCache expected deduplicated props");
            require(prop_cache.items()[0].texture != 0, "PropPreviewCache expected valid GL texture");
            prop_cache.shutdown();

            // Render actual track via GlRaceRenderer + EditorCamera and verify non-blank colorful pixels
            rd::gfx::LisaCamera race_cam = ctx.lisa.camera;
            ctx.world.set_race_view(race_cam, 0);
            ecam.sync_from_camera(race_cam);
            const auto synced_cam = ecam.to_lisa_camera();
            rd::enhanced::RaceRenderTarget rtarget{};
            rtarget.target_fbo = viewport.fbo();
            rtarget.draw_hud = false;
            rtarget.camera_override = &synced_cam;
            race_renderer.render_race(ctx, viewport.width(), viewport.height(), enh_cfg, nullptr,
                                      1.0, rtarget);
            std::vector<std::uint8_t> vp_rgba(
                static_cast<std::size_t>(viewport.width()) * viewport.height() * 4u, 0u);
            gl.BindFramebuffer(GL_FRAMEBUFFER, viewport.fbo());
            gl.ReadPixels(0, 0, viewport.width(), viewport.height(), GL_RGBA, GL_UNSIGNED_BYTE,
                          vp_rgba.data());
            gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
            require(count_distinct_colors(vp_rgba) > 32,
                    "EditorCamera + GlRaceRenderer viewport must render visible track geometry");
            check_gl_hygiene("EditorOverlayRenderer + EditorCamera flush");

            // Verify Tool Guide panel and Track Editor Manual render cleanly inside ImGuiHost
            require(rd::mod_tools::editor_manual_chapter_count() == 11,
                    "Expected 11 manual chapters");
            for (int ti = 0; ti < static_cast<int>(rd::mod_tools::HelpTopic::count); ++ti) {
                const char* nm = rd::mod_tools::help_topic_name(
                    static_cast<rd::mod_tools::HelpTopic>(ti));
                require(nm && nm[0] != '\0', "help_topic_name must be non-empty");
            }
            rd::mod_tools::EditorHelpState help_state{};
            help_state.inspect(rd::mod_tools::HelpTopic::pos_anim);
            help_state.open_manual_chapter(4);
            host.begin_frame();
            rd::mod_tools::draw_tool_guide_panel(help_state, 0);
            rd::mod_tools::draw_editor_manual_window(help_state);
            host.end_frame();
            check_gl_hygiene("EditorHelp Tool Guide + Manual frame");

            tcache.shutdown();
            overlays.shutdown();

            // Verify project_world_to_screen, pick_submesh_vertex_handle & snap_screen_to_mesh_vertex
            {
                rd::mod_tools::EditableTrackDocument snap_doc;
                rd::formats::MshSubmesh near_sm;
                near_sm.vertices.push_back({0, 0, 0});
                rd::formats::MshSubmesh far_sm;
                far_sm.vertices.push_back({0, 0, 0});
                rd::mod_tools::EditablePlacement p_near{};
                p_near.submesh_index = 0;
                p_near.archetype_id = 2;
                p_near.pos_x = 0;
                p_near.pos_y = 0;
                p_near.pos_z = 600;
                rd::mod_tools::EditablePlacement p_far{};
                p_far.submesh_index = 1;
                p_far.archetype_id = 2;
                p_far.pos_x = 0;
                p_far.pos_y = 0;
                p_far.pos_z = 4000;
                snap_doc.submeshes.push_back(near_sm);
                snap_doc.submeshes.push_back(far_sm);
                snap_doc.placements.push_back(p_near);
                snap_doc.placements.push_back(p_far);

                rd::gfx::LisaCamera sc{};
                sc.position = {25600.0, 0.0, 25600.0};
                sc.rotation = {0.0, 0.0, 0.0};
                const auto sb = rd::enhanced::build_camera_basis(sc, 800, 600, 550.0, 550.0, 10.0);
                rd::f64 sx = 0.0, sy = 0.0, cz = 0.0;
                require(rd::mod_tools::project_world_to_screen(sb, {25600.0, 0.0, 26200.0}, sx, sy,
                                                               cz),
                        "project_world_to_screen failed for front vertex");
                require(std::abs(sx - 400.0) < 1.0 && std::abs(sy - 300.0) < 1.0 && cz > 500.0,
                        "project_world_to_screen center mismatch");
                const auto pick_vi = rd::mod_tools::pick_submesh_vertex_handle(
                    sb, static_cast<float>(sx + 5.0), static_cast<float>(sy - 4.0), snap_doc, 0,
                    18.0);
                require(pick_vi == 0, "pick_submesh_vertex_handle failed to pick near handle");
                const auto snap_hit = rd::mod_tools::snap_screen_to_mesh_vertex(
                    sb, static_cast<float>(sx + 3.0), static_cast<float>(sy + 2.0), snap_doc, -1,
                    26.0, rd::mod_tools::PickFilter::all);
                require(snap_hit.hit && snap_hit.placement_index == 0 &&
                            snap_hit.world_unshifted == (std::array<rd::i32, 3>{0, 0, 600}),
                        "snap_screen_to_mesh_vertex must prefer foreground vertex over distant vertex");

                // Verify Rotate & Scale gizmo picking + overlay rendering
                const std::array<rd::f64, 3> go{25600.0, 0.0, 26600.0};
                const rd::f64 gL = 200.0;
                const rd::f64 gR45 = gL * 0.85 * 0.7071067811865475;
                // Ray aimed at 45 deg on Y-ring (XZ plane) from above
                rd::mod_tools::WorldRay ray_y{{go[0] + gR45, 500.0, go[2] + gR45},
                                              {0.0, -1.0, 0.0}};
                require(rd::mod_tools::pick_rotate_gizmo(ray_y, go, gL) == 1,
                        "pick_rotate_gizmo failed to pick Y ring");
                // Ray aimed at 45 deg on Z-ring (XY plane) from -Z
                rd::mod_tools::WorldRay ray_z{{go[0] + gR45, go[1] + gR45, go[2] - 500.0},
                                              {0.0, 0.0, 1.0}};
                require(rd::mod_tools::pick_rotate_gizmo(ray_z, go, gL) == 2,
                        "pick_rotate_gizmo failed to pick Z ring");
                // Ray aimed at 45 deg on X-ring (YZ plane) from -X
                rd::mod_tools::WorldRay ray_x{{go[0] - 500.0, go[1] + gR45, go[2] + gR45},
                                              {1.0, 0.0, 0.0}};
                require(rd::mod_tools::pick_rotate_gizmo(ray_x, go, gL) == 0,
                        "pick_rotate_gizmo failed to pick X ring");
                // Scale gizmo center uniform cube (6)
                rd::mod_tools::WorldRay ray_center{{go[0], go[1], go[2] - 500.0}, {0.0, 0.0, 1.0}};
                require(rd::mod_tools::pick_scale_gizmo(ray_center, go, gL) == 6,
                        "pick_scale_gizmo failed to pick uniform center cube");
            }
        }

        // Verify broken 3D texture entry + disabled pack reload and multi-frame draw_ui run cleanly.
        {
            const auto broken_root = ini_dir / "broken_packs";
            const auto broken_pack = broken_root / "broken_tex";
            std::filesystem::create_directories(broken_pack / "textures");
            {
                std::ofstream bad_png(broken_pack / "textures" / "bad.png", std::ios::binary);
                bad_png << "not a valid png at all";
            }
            {
                std::ofstream mf(broken_pack / "pack.json", std::ios::binary);
                mf << R"({"schema_version":1,"id":"broken_tex","name":"Broken Tex","textures":{"tex.cars.page.0":"textures/bad.png"}})";
            }
            rd::mod_tools::AssetPackInspectorTool inspect_tool;
            rd::assets::PackOptions bopts;
            bopts.profile_packs = broken_root;
            bopts.enabled_packs = {}; // starts disabled
            inspect_tool.init(gl, bopts);
            require(inspect_tool.reload(false) && inspect_tool.discovered_packs().size() == 1 &&
                        inspect_tool.active_texture_count() == 0,
                    "disabled pack discovery mismatch");
            bopts.enabled_packs = {"broken_tex"};
            inspect_tool.set_pack_options(bopts);
            require(inspect_tool.reload(false) && inspect_tool.active_texture_count() == 0 &&
                        !inspect_tool.diagnostics().empty(),
                    "corrupt 3D texture must be rejected with diagnostic");
            host.begin_frame();
            rd::mod_tools::ModToolContext bctx{};
            bctx.engine_ctx = &ctx;
            bctx.stats = &stats;
            bctx.camera = &cam;
            bctx.config = &enh_cfg;
            bctx.render_stats = &race_renderer.last_stats();
            bctx.viewport = &viewport;
            bctx.classic_preview = &classic_preview;
            bctx.show_hud = &show_hud;
            bctx.sim_paused = &sim_paused;
            bctx.step_one_tick = &step_one;
            bctx.requested_track = &req_track;
            inspect_tool.draw_ui(bctx);
            host.end_frame();
            inspect_tool.shutdown();
            check_gl_hygiene("AssetPackInspectorTool corrupt tex + disabled pack");
        }

        engine.shutdown();
        viewport.shutdown();
        frame_blitter.shutdown();
        race_renderer.shutdown();
        std::cout << "  [OK] ImGuiHost, OffscreenViewport, EditorOverlayRenderer, TexturePaletteCache, TrackSceneInspectorTool and AssetPackInspectorTool verified\n";
        std::cout << "rd_mod_tools_gl_tests: ALL PASSED (OpenGL " << gl.major_version << "."
                  << gl.minor_version << ")\n";
    } catch (const std::exception& e) {
        std::cerr << "rd_mod_tools_gl_tests FAILED: " << e.what() << '\n';
        rc = 1;
    }

    host.close();

    // Verify ImGuiHost::attach()/detach() non-owning lifecycle on an existing SDL window + GL ctx
    if (rc == 0) {
        SDL_Window* ext_win = SDL_CreateWindow("attach_test", 320, 240,
                                               SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        SDL_GLContext ext_ctx = ext_win ? SDL_GL_CreateContext(ext_win) : nullptr;
        if (ext_win && ext_ctx) {
            SDL_GL_MakeCurrent(ext_win, ext_ctx);
            rd::ui::GlApi ext_gl{};
            if (rd::ui::load_gl_api(ext_gl, &err)) {
                rd::mod_tools::ImGuiHost attached;
                if (!attached.attach(ext_win, ext_ctx, ext_gl, {}, &err) ||
                    attached.owns_window()) {
                    std::cerr << "ImGuiHost::attach failed: " << err << '\n';
                    rc = 1;
                } else {
                    attached.begin_frame();
                    attached.end_frame();
                    attached.detach();
                    GLint fbo = 0, vao = 0, active = 0;
                    ext_gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
                    ext_gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
                    ext_gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active);
                    if (fbo != 0 || vao != 0 || active != GL_TEXTURE0 ||
                        ext_gl.GetError() != GL_NO_ERROR) {
                        std::cerr << "ImGuiHost::detach GL hygiene check failed\n";
                        rc = 1;
                    }
                }
            }
        }
        if (ext_ctx) SDL_GL_DestroyContext(ext_ctx);
        if (ext_win) SDL_DestroyWindow(ext_win);
    }

    std::filesystem::remove_all(ini_dir, ec);
    return rc;
}
