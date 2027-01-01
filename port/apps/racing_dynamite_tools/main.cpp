#include "headless_backend.hpp"

#include <rd/assets/asset_exporter.hpp>
#include <rd/assets/asset_registry.hpp>
#include <rd/assets/intro_clip_source.hpp>
#include <rd/assets/tfx_patch.hpp>
#include <rd/core/engine.hpp>
#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/formats/fonts.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_in_game_menu.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_texture_page_store.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/enhanced/pack_reloader.hpp>
#include <rd/mod_tools/asset_pack_inspector_tool.hpp>
#include <rd/mod_tools/imgui_host.hpp>
#include <rd/mod_tools/mod_tool.hpp>
#include <rd/mod_tools/offscreen_viewport.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/track_inspector_tool.hpp>
#include <rd/ui/beveled_font.hpp>
#include <rd/ui/gl_frame_blitter.hpp>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <png.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unistd.h>

namespace {

std::filesystem::path default_profile_dir() {
    auto* path = SDL_GetPrefPath("RacingDynamite", "RacingDynamite");
    if (!path) return {};
    std::filesystem::path result(path);
    SDL_free(path);
    return result;
}

struct TrackSession {
    rd::enhanced::EnhancedClock clock;
    rd::enhanced::EnhancedVideoProxy video;
    rd::headless::HeadlessInputSource raw_input;
    rd::enhanced::EnhancedInputProxy input{raw_input};
    rd::headless::PosixCaseInsensitiveVfs vfs;
    rd::EngineContext ctx;
    rd::Engine engine;
    rd::u64 surface_gen = 1;

    explicit TrackSession(const std::filesystem::path& data_dir) : vfs(data_dir), engine(ctx) {
        video.set_suppress_race_present(false);
        ctx.services.clock = &clock;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.vfs = &vfs;
    }

    ~TrackSession() { engine.shutdown(); }

    bool load_track(rd::i32 track_index, std::string* error) {
        if (!engine.init()) {
            if (error) *error = "Engine::init failed";
            return false;
        }
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            if (!engine.tick()) {
                if (error) *error = "Menu init tick failed: " + ctx.world.load_error;
                return false;
            }
        }
        if (ctx.game.menu_state != 1) {
            if (error) *error = "Failed to enter menu state";
            return false;
        }
        ctx.menu.selections[23] = 0; // Single player
        ctx.menu.selections[18] = 1; // Single race
        ctx.menu.selections[15] = std::clamp<rd::i32>(track_index, 0, 6);
        ctx.menu.values[10][0] = 0; // 320x200 core surface for classic preview
        ctx.menu.values[10][1] = 3; // Full viewport
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            if (!engine.tick()) {
                if (error) *error = "Track load tick failed: " + ctx.world.load_error;
                return false;
            }
        }
        if (!ctx.game.in_race) {
            if (error) *error = "Did not enter race for track " + std::to_string(track_index);
            return false;
        }
        clock.enter_race_mode();
        // Advance past countdown iris wave so track geometry fills viewport immediately
        for (int i = 0; i < 200 && (i < 6 || (ctx.world.timing.countdown >= 0.0 &&
                                              ctx.world.timing.countdown < 100.0));
             ++i) {
            clock.advance_one_race_step();
            if (!engine.tick()) {
                if (error) *error = "Countdown tick failed: " + ctx.world.load_error;
                return false;
            }
            ++surface_gen;
        }
        return true;
    }

    bool step_race_tick() {
        clock.advance_one_race_step();
        if (!engine.tick()) return false;
        if (++surface_gen == 0) surface_gen = 1;
        return true;
    }
};

bool write_rgba_png(const std::filesystem::path& output, int width, int height,
                    const std::vector<rd::u8>& rgba, std::string& error) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = static_cast<png_uint_32>(width);
    image.height = static_cast<png_uint_32>(height);
    image.format = PNG_FORMAT_RGBA;
    if (!png_image_write_to_file(&image, output.c_str(), 0, rgba.data(), width * 4, nullptr)) {
        error = std::string("failed to write PNG ") + output.string() + ": " + image.message;
        png_image_free(&image);
        return false;
    }
    return true;
}

std::string codepoint_hex(rd::u32 cp) {
    std::ostringstream oss;
    oss << "U+" << std::uppercase << std::hex << std::setw(4) << std::setfill('0') << cp;
    return oss.str();
}

bool export_font_sheet_dir(rd::hal::IFileSystem& files, const std::filesystem::path& target,
                           const std::string& font_ttf, int font_scale, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto target_status = fs::symlink_status(target, ec);
    if ((!ec && target_status.type() != fs::file_type::not_found) ||
        (ec && ec != std::errc::no_such_file_or_directory)) {
        error = "export requires a new directory: " + target.string();
        return false;
    }
    ec.clear();
    rd::formats::LftFont lft{};
    const rd::formats::LftFont* lft_ptr = nullptr;
    std::vector<rd::u8> lft_bytes;
    if (files.read_file("BALTAZAR/DATA/RED_LITE.LFT", lft_bytes) &&
        rd::formats::load_lft_font(lft_bytes, lft)) {
        lft_ptr = &lft;
    }
    rd::ui::BeveledFontExport exported{};
    if (!rd::ui::export_beveled_font_glyphs(lft_ptr, font_ttf, font_scale, exported, &error)) {
        return false;
    }

    const fs::path parent = target.has_parent_path() ? target.parent_path() : fs::current_path();
    if (!fs::is_directory(parent, ec)) {
        error = "parent directory does not exist: " + parent.string();
        return false;
    }
    std::string tmpl = (parent / ".font-export-tmp-XXXXXX").string();
    if (!mkdtemp(tmpl.data())) {
        error = "cannot create staging directory: " + std::string(std::strerror(errno));
        return false;
    }
    const fs::path staging = tmpl;
    auto cleanup_staging = [&] { fs::remove_all(staging, ec); };
    if (!fs::create_directory(staging / "glyphs", ec)) {
        cleanup_staging();
        error = "cannot create glyphs directory: " + ec.message();
        return false;
    }

    for (const auto& style : exported.styles) {
        const fs::path style_dir = staging / "glyphs" / style.name;
        if (!fs::create_directory(style_dir, ec)) {
            cleanup_staging();
            error = "cannot create style directory: " + ec.message();
            return false;
        }
        int max_w = 1;
        for (const auto& g : style.glyphs) max_w = std::max(max_w, g.width);
        constexpr int kCols = 16;
        constexpr int kPad = 8;
        const int cell_w = max_w + 2 * kPad;
        const int cell_h = exported.cell_height + 2 * kPad;
        const int rows = std::max(1, (static_cast<int>(style.glyphs.size()) + kCols - 1) / kCols);
        const int sheet_w = kCols * cell_w;
        const int sheet_h = rows * cell_h;
        std::vector<rd::u8> sheet(static_cast<std::size_t>(sheet_w) * sheet_h * 4u, 0u);

        for (std::size_t idx = 0; idx < style.glyphs.size(); ++idx) {
            const auto& g = style.glyphs[idx];
            if (!write_rgba_png(style_dir / (codepoint_hex(g.codepoint) + ".png"), g.width,
                                g.height, g.rgba, error)) {
                cleanup_staging();
                return false;
            }
            const int col = static_cast<int>(idx) % kCols;
            const int row = static_cast<int>(idx) / kCols;
            const int ox = col * cell_w + (cell_w - g.width) / 2;
            const int oy = row * cell_h + kPad;
            for (int y = 0; y < g.height; ++y) {
                std::memcpy(sheet.data() +
                                (static_cast<std::size_t>(oy + y) * sheet_w + ox) * 4u,
                            g.rgba.data() + static_cast<std::size_t>(y) * g.width * 4u,
                            static_cast<std::size_t>(g.width) * 4u);
            }
        }
        if (!write_rgba_png(staging / ("beveled_" + style.name + "_sheet.png"), sheet_w, sheet_h,
                            sheet, error)) {
            cleanup_staging();
            return false;
        }
    }

    nlohmann::ordered_json metrics;
    metrics["source_ttf"] = exported.source_ttf;
    metrics["scale"] = exported.scale;
    metrics["cell_height"] = exported.cell_height;
    metrics["cap_height"] = exported.cap_height;
    metrics["baseline"] = exported.baseline;
    metrics["reference_width"] = exported.reference_width;
    metrics["space_advance"] = exported.space_advance;
    auto& styles_json = metrics["styles"] = nlohmann::ordered_json::array();
    for (const auto& s : exported.styles) styles_json.push_back(s.name);
    auto& glyphs_json = metrics["glyphs"] = nlohmann::ordered_json::array();
    for (const auto& g : exported.styles[0].glyphs) {
        glyphs_json.push_back({
            {"codepoint", g.codepoint},
            {"hex", codepoint_hex(g.codepoint)},
            {"width", g.width},
            {"height", g.height},
            {"advance", g.advance},
            {"sx", g.sx},
            {"sy", g.sy},
            {"left", g.left},
            {"top", g.top},
            {"source_xmin", g.source_xmin},
            {"source_ymax", g.source_ymax},
        });
    }
    {
        std::ofstream out(staging / "metrics.json", std::ios::binary);
        out << metrics.dump(2) << '\n';
        if (!out) {
            cleanup_staging();
            error = "failed to write metrics.json";
            return false;
        }
    }

    if (::renameat2(AT_FDCWD, staging.c_str(), AT_FDCWD, target.c_str(), RENAME_NOREPLACE) != 0) {
        const int err = errno;
        cleanup_staging();
        error = "cannot publish font export directory: " + std::string(std::strerror(err));
        return false;
    }
    return true;
}

double image_diff_pct(const std::vector<rd::u8>& a, const std::vector<rd::u8>& b) {
    if (a.size() != b.size() || a.empty()) return 0.0;
    std::size_t diff_px = 0;
    const std::size_t total_px = a.size() / 4u;
    for (std::size_t i = 0; i + 3 < a.size(); i += 4) {
        if (a[i] != b[i] || a[i + 1] != b[i + 1] || a[i + 2] != b[i + 2]) ++diff_px;
    }
    return (100.0 * static_cast<double>(diff_px)) / static_cast<double>(total_px);
}

bool check_capture_valid(const std::vector<rd::u8>& rgba, std::string& error,
                         std::string_view label) {
    bool any_lit = false;
    std::set<rd::u32> colors;
    for (std::size_t i = 0; i + 3 < rgba.size(); i += 16) {
        const rd::u8 r = rgba[i];
        const rd::u8 g = rgba[i + 1];
        const rd::u8 b = rgba[i + 2];
        if (r > 4 || g > 4 || b > 4) any_lit = true;
        colors.insert((static_cast<rd::u32>(r) << 16) | (static_cast<rd::u32>(g) << 8) | b);
        if (any_lit && colors.size() >= 16) return true;
    }
    error = "capture " + std::string(label) + " looks blank or flat (distinct=" +
            std::to_string(colors.size()) + ")";
    return false;
}

bool capture_fbo_rgba_top_down(const rd::ui::GlApi& gl, GLuint fbo, int width, int height,
                               std::vector<rd::u8>& out, std::string& error,
                               std::string_view label) {
    const GLenum gl_err = gl.GetError();
    if (gl_err != GL_NO_ERROR) {
        error = "OpenGL error before readback on " + std::string(label) + ": " +
                std::to_string(gl_err);
        return false;
    }
    std::vector<rd::u8> flipped(static_cast<std::size_t>(width) * height * 4u);
    gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    const GLenum read_err = gl.GetError();
    if (read_err != GL_NO_ERROR) {
        error = "OpenGL error during ReadPixels on " + std::string(label) + ": " +
                std::to_string(read_err);
        return false;
    }
    out.resize(flipped.size());
    const std::size_t row_bytes = static_cast<std::size_t>(width) * 4u;
    for (int y = 0; y < height; ++y) {
        std::memcpy(out.data() + static_cast<std::size_t>(y) * row_bytes,
                    flipped.data() + static_cast<std::size_t>(height - 1 - y) * row_bytes,
                    row_bytes);
    }
    return check_capture_valid(out, error, label);
}

int render_pack_qa(const std::filesystem::path& assets, const std::filesystem::path& data_dir,
                   const std::vector<std::filesystem::path>& cli_packs,
                   const std::filesystem::path& out_dir) {
    namespace fs = std::filesystem;
    if (cli_packs.empty()) {
        std::cerr << "--render-pack-qa requires at least one --pack DIR\n";
        return 2;
    }
    constexpr int kW = 1280;
    constexpr int kH = 720;
    std::error_code ec;
    const fs::path frames_dir = out_dir / "frames";
    fs::create_directories(frames_dir, ec);
    if (ec) {
        std::cerr << "Cannot create QA output directory: " << ec.message() << '\n';
        return 1;
    }

    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    rd::mod_tools::ImGuiHost host;
    rd::mod_tools::ImGuiHostConfig hcfg{};
    hcfg.title = "Racing Dynamite — Pack QA";
    hcfg.width = kW;
    hcfg.height = kH;
    hcfg.hidden = true;
    hcfg.vsync = false;
    std::string host_err;
    if (!host.open(hcfg, &host_err)) {
        std::cout << "SKIP: OpenGL 3.3 unavailable for --render-pack-qa: " << host_err << '\n';
        return 77;
    }

    const auto& gl = host.gl();
    rd::enhanced::GlRaceRenderer race_renderer;
    rd::enhanced::GlUiRenderer ui_renderer;
    rd::enhanced::HdInGameMenuRenderer hd_menu;
    rd::enhanced::GlArtworkStore artwork_store;
    rd::enhanced::GlTexturePageStore texture_store;
    rd::assets::PngSequenceIntroSource intro_source;
    rd::mod_tools::OffscreenViewport viewport;
    rd::headless::PosixCaseInsensitiveVfs vfs(data_dir);

    auto cleanup = [&] {
        race_renderer.set_texture_store(nullptr);
        race_renderer.set_artwork_store(nullptr);
        race_renderer.set_tfx_patch(nullptr);
        hd_menu.set_texture_store(nullptr);
        hd_menu.set_artwork_store(nullptr);
        ui_renderer.set_menu_assets(nullptr);
        intro_source.clear();
        texture_store.shutdown();
        artwork_store.shutdown();
        viewport.shutdown();
        hd_menu.shutdown();
        ui_renderer.shutdown();
        race_renderer.shutdown();
        host.close();
    };

    std::string err;
    artwork_store.init(gl);
    texture_store.init(gl);
    if (!race_renderer.init(gl, &err) || !ui_renderer.init(gl, &err) ||
        !hd_menu.init(gl, &err) || !hd_menu.load_assets(vfs, &err) || !viewport.init(gl) ||
        !viewport.ensure_size(kW, kH)) {
        if (err.empty()) err = "OffscreenViewport initialization failed";
        std::cerr << "render-pack-qa init failed: " << err << '\n';
        cleanup();
        return 1;
    }
    ui_renderer.set_menu_assets(&hd_menu.menu_assets());

    // Optional 3Dfx patch discovery for coexistence captures.
    rd::assets::TfxPatchBundle tfx_bundle;
    const fs::path tfx_root = rd::assets::discover_tfx_root({}, assets);
    if (!tfx_root.empty()) {
        std::string tfx_err;
        if (!tfx_bundle.load_from_dir(tfx_root, &tfx_err)) {
            std::cerr << "Warning: skipping 3Dfx patch (" << tfx_root << "): " << tfx_err << '\n';
            tfx_bundle.clear();
        }
    }

    rd::assets::PackOptions pack_opts;
    pack_opts.cli_packs = cli_packs;
    rd::enhanced::PackMediaTargets media_targets{};
    media_targets.intro_source = &intro_source;
    const auto reload = rd::enhanced::reload_enhanced_packs(
        gl, pack_opts, artwork_store, hd_menu, race_renderer, ui_renderer, true, &media_targets,
        &texture_store);
    if (!reload.applied || reload.had_warnings) {
        std::cerr << "Pack reload failed or had warnings:\n";
        for (const auto& d : reload.diagnostics) std::cerr << "  " << d << '\n';
        cleanup();
        return 1;
    }

    nlohmann::ordered_json report;
    report["width"] = kW;
    report["height"] = kH;
    report["pack_images"] = reload.image_count;
    report["pack_textures"] = reload.texture_count;
    report["pack_video_clips"] = reload.video_count;
    report["tfx_available"] = tfx_bundle.loaded;
    if (tfx_bundle.loaded) report["tfx_root"] = tfx_root.string();

    constexpr std::array<const char*, 7> kTrackNames = {
        "canada", "usa", "carib", "brazil", "austria", "iceland", "japan"};

    std::vector<rd::u8> px_retail, px_hd, px_tfx;
    auto clear_gl_errors = [&] {
        while (gl.GetError() != GL_NO_ERROR) {}
    };

    // 1. All 7 tracks: Retail Enhanced vs 4x HD Pack vs 4x HD Pack + 3Dfx.
    auto& tracks_json = report["tracks"] = nlohmann::ordered_json::array();
    std::size_t peak_gpu_bytes = 0;
    for (int trk = 0; trk < 7; ++trk) {
        TrackSession session(data_dir);
        if (!session.load_track(trk, &err)) {
            std::cerr << "Track " << trk << " load failed: " << err << '\n';
            cleanup();
            return 1;
        }
        for (int t = 0; t < 12; ++t) {
            if (!session.step_race_tick()) {
                std::cerr << "Track " << trk << " tick failed\n";
                cleanup();
                return 1;
            }
        }

        const std::string base = "track_" + std::to_string(trk) + "_" + kTrackNames[trk];
        const std::string f_retail = base + "_retail.png";
        const std::string f_hd = base + "_hd.png";
        const std::string f_tfx = base + "_hd_3dfx.png";

        rd::enhanced::EnhancedConfig cfg{};
        cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
        cfg.custom_width = kW;
        cfg.custom_height = kH;
        cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
        cfg.procedural_chrome = true;
        cfg.hd_fonts = rd::enhanced::HdFonts::beveled_ttf;

        // Retail Enhanced
        race_renderer.set_artwork_enabled(false);
        race_renderer.set_tfx_patch(nullptr);
        cfg.hd_textures = false;
        cfg.tfx_effects = rd::enhanced::TfxEffectsMode::off;
        clear_gl_errors();
        race_renderer.render_race(session.ctx, kW, kH, cfg, nullptr, 1.0,
                                  {viewport.fbo(), true, nullptr, {false, false}});
        if (!capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_retail, err, f_retail) ||
            !write_rgba_png(frames_dir / f_retail, kW, kH, px_retail, err)) {
            std::cerr << err << '\n';
            cleanup();
            return 1;
        }

        // 4x HD Pack
        race_renderer.set_artwork_enabled(true);
        race_renderer.set_tfx_patch(nullptr);
        cfg.hd_textures = true;
        cfg.tfx_effects = rd::enhanced::TfxEffectsMode::off;
        clear_gl_errors();
        race_renderer.render_race(session.ctx, kW, kH, cfg, nullptr, 1.0,
                                  {viewport.fbo(), true, nullptr, {false, false}});
        const bool hd_scene_active = race_renderer.last_frame_hd_scene();
        if (!capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_hd, err, f_hd) ||
            !write_rgba_png(frames_dir / f_hd, kW, kH, px_hd, err)) {
            std::cerr << err << '\n';
            cleanup();
            return 1;
        }
        if (reload.texture_count > 0 && !hd_scene_active) {
            std::cerr << "Track " << trk << ": expected hd_scene_active with HD textures loaded\n";
            cleanup();
            return 1;
        }
        peak_gpu_bytes = std::max(peak_gpu_bytes, texture_store.cached_gpu_bytes());

        nlohmann::ordered_json item;
        item["index"] = trk;
        item["name"] = kTrackNames[trk];
        item["retail"] = f_retail;
        item["hd"] = f_hd;
        item["hd_scene_active"] = hd_scene_active;
        item["hd_diff_pct"] = image_diff_pct(px_retail, px_hd);
        item["gpu_cache_bytes"] = texture_store.cached_gpu_bytes();

        if (tfx_bundle.loaded) {
            race_renderer.set_artwork_enabled(true);
            race_renderer.set_tfx_patch(&tfx_bundle);
            cfg.hd_textures = true;
            cfg.tfx_effects = rd::enhanced::TfxEffectsMode::on;
            const rd::ui::GlideRenderOptions glide{true, cfg.use_3d_bilinear(true)};
            clear_gl_errors();
            race_renderer.render_race(session.ctx, kW, kH, cfg, nullptr, 1.0,
                                      {viewport.fbo(), true, nullptr, glide});
            const bool tfx_active = race_renderer.last_frame_3dfx();
            if (!capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_tfx, err, f_tfx) ||
                !write_rgba_png(frames_dir / f_tfx, kW, kH, px_tfx, err)) {
                std::cerr << err << '\n';
                cleanup();
                return 1;
            }
            if (!tfx_active) {
                std::cerr << "Track " << trk << ": expected last_frame_3dfx() == true\n";
                cleanup();
                return 1;
            }
            item["hd_3dfx"] = f_tfx;
            item["tfx_diff_pct"] = image_diff_pct(px_hd, px_tfx);
        }
        tracks_json.push_back(std::move(item));
    }

    report["peak_tex_gpu_bytes"] = peak_gpu_bytes;

    // 2. Menus: Main Menu (23), Track Select (15), Car Select (16).
    auto& menus_json = report["menus"] = nlohmann::ordered_json::array();
    {
        TrackSession menu_session(data_dir);
        if (!menu_session.engine.init()) {
            std::cerr << "Menu engine.init failed\n";
            cleanup();
            return 1;
        }
        menu_session.ctx.intro.requested = false;
        for (int i = 0; i < 20 && menu_session.ctx.game.menu_state != 1; ++i) {
            menu_session.clock.advance_realtime_ns(16'000'000ull);
            if (!menu_session.engine.tick()) {
                std::cerr << "Menu init tick failed\n";
                cleanup();
                return 1;
            }
        }
        auto& ctx = menu_session.ctx;
        ctx.menu.available_cars = 11;
        for (int i = 0; i < 11; ++i) ctx.menu.car_map[static_cast<std::size_t>(i)] = i;
        ctx.menu.selections[15] = 0;
        ctx.menu.values[16][0] = 0;
        ctx.menu.motion = {};
        ctx.menu.pending_callback = 0;
        ctx.menu.transition_timers = {};
        ctx.menu.idle_time = 0.0;

        rd::enhanced::EnhancedInGameMenu ig_menu;
        struct MenuCase {
            int page;
            const char* slug;
            const char* label;
        };
        constexpr std::array<MenuCase, 3> kMenuCases = {{
            {23, "menu_main", "Main Menu (page 23)"},
            {15, "menu_track_select", "Track Select (page 15)"},
            {16, "menu_car_select", "Car Select (page 16)"},
        }};

        for (const auto& mc : kMenuCases) {
            ctx.menu.active_page = mc.page;
            menu_session.clock.advance_realtime_ns(16'000'000ull);
            if (!menu_session.engine.tick()) {
                std::cerr << "Menu tick failed for " << mc.slug << '\n';
                cleanup();
                return 1;
            }
            ctx.menu.pending_callback = 0;
            ctx.menu.transition_timers = {};
            ctx.menu.motion = {};

            rd::enhanced::EnhancedConfig cfg{};
            cfg.resolution_mode = rd::enhanced::ResolutionMode::custom;
            cfg.custom_width = kW;
            cfg.custom_height = kH;
            cfg.procedural_chrome = true;
            cfg.hd_fonts = rd::enhanced::HdFonts::beveled_ttf;

            const std::string f_retail = std::string(mc.slug) + "_retail.png";
            const std::string f_hd = std::string(mc.slug) + "_hd.png";

            hd_menu.set_artwork_enabled(false);
            cfg.hd_textures = false;
            clear_gl_errors();
            if (!hd_menu.render(ui_renderer, ig_menu, ctx, kW, kH, cfg, 0.016, viewport.fbo(),
                                0.5) ||
                !capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_retail, err, f_retail) ||
                !write_rgba_png(frames_dir / f_retail, kW, kH, px_retail, err)) {
                std::cerr << "Menu render failed (" << f_retail << "): " << err << '\n';
                cleanup();
                return 1;
            }

            hd_menu.set_artwork_enabled(true);
            cfg.hd_textures = true;
            clear_gl_errors();
            if (!hd_menu.render(ui_renderer, ig_menu, ctx, kW, kH, cfg, 0.016, viewport.fbo(),
                                0.5) ||
                !capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_hd, err, f_hd) ||
                !write_rgba_png(frames_dir / f_hd, kW, kH, px_hd, err)) {
                std::cerr << "Menu render failed (" << f_hd << "): " << err << '\n';
                cleanup();
                return 1;
            }

            menus_json.push_back({
                {"label", mc.label},
                {"page", mc.page},
                {"retail", f_retail},
                {"hd", f_hd},
                {"hd_diff_pct", image_diff_pct(px_retail, px_hd)},
            });
        }
    }

    // 3. Intro video frames (IGN1 frame 60, and IGN2 frame 45 when present).
    // Keep one persistent 320x200 indexed buffer across clips, matching Engine::update_intro().
    auto& intro_json = report["intro"] = nlohmann::ordered_json::array();
    if (intro_source.has_clip(0) || intro_source.has_clip(1)) {
        std::vector<rd::u8> indexed(320u * 200u, 0u);
        auto capture_intro_clip = [&](int clip_idx, const char* cdp_name, int target_frame,
                                      bool drain_rest, const char* slug,
                                      const char* label) -> bool {
            std::vector<rd::u8> raw;
            if (!vfs.read_file(std::string("BALTAZAR/DATA/") + cdp_name, raw)) {
                err = std::string("missing retail intro clip ") + cdp_name;
                return false;
            }
            rd::formats::CdpDecoder dec;
            if (!dec.open(raw)) {
                err = std::string("failed to open ") + cdp_name;
                return false;
            }
            const int fc = dec.frame_count();
            for (int f = 0; f <= target_frame && f < fc; ++f) {
                if (dec.decode_next_frame(indexed) < 0) {
                    err = std::string("decode error in ") + cdp_name;
                    return false;
                }
            }
            if (intro_source.has_clip(clip_idx)) {
                std::uint64_t hd_key = 0;
                const auto* hd_img = intro_source.get_frame(clip_idx, target_frame, &hd_key);
                if (!hd_img) {
                    err = std::string("HD intro frame missing for ") + slug;
                    return false;
                }
                const std::string f_retail = std::string(slug) + "_retail.png";
                const std::string f_hd = std::string(slug) + "_hd.png";

                clear_gl_errors();
                ui_renderer.draw_indexed_4_3(
                    kW, kH, 320u, 200u, indexed, dec.palette(),
                    1000ull + static_cast<rd::u64>(clip_idx * 1000 + target_frame),
                    rd::enhanced::MenuFilter::nearest, viewport.fbo());
                if (!capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_retail, err,
                                               f_retail) ||
                    !write_rgba_png(frames_dir / f_retail, kW, kH, px_retail, err)) {
                    return false;
                }

                clear_gl_errors();
                ui_renderer.draw_rgba_4_3(kW, kH, static_cast<rd::u32>(hd_img->width),
                                          static_cast<rd::u32>(hd_img->height), hd_img->pixels,
                                          hd_key, rd::enhanced::MenuFilter::linear, 0.0f, 0.0f,
                                          0.0f, 0.0f, viewport.fbo());
                if (!capture_fbo_rgba_top_down(gl, viewport.fbo(), kW, kH, px_hd, err, f_hd) ||
                    !write_rgba_png(frames_dir / f_hd, kW, kH, px_hd, err)) {
                    return false;
                }

                intro_json.push_back({
                    {"label", label},
                    {"clip_index", clip_idx},
                    {"frame", target_frame},
                    {"retail", f_retail},
                    {"hd", f_hd},
                    {"hd_diff_pct", image_diff_pct(px_retail, px_hd)},
                });
            }
            if (drain_rest) {
                for (int f = target_frame + 1; f < fc; ++f) {
                    if (dec.decode_next_frame(indexed) < 0) {
                        err = std::string("decode error draining ") + cdp_name;
                        return false;
                    }
                }
            }
            return true;
        };

        if (!capture_intro_clip(0, "IGN1.CDP", 60, intro_source.has_clip(1), "intro_ign1_f0060",
                                "Intro IGN1 [frame 60]") ||
            (intro_source.has_clip(1) &&
             !capture_intro_clip(1, "IGN2.CDP", 45, false, "intro_ign2_f0045",
                                 "Intro IGN2 [frame 45]"))) {
            std::cerr << "Intro capture failed: " << err << '\n';
            cleanup();
            return 1;
        }
    }

    {
        std::ofstream out(out_dir / "render_qa_report.json", std::ios::binary);
        out << report.dump(2) << '\n';
        if (!out) {
            std::cerr << "Failed to write render_qa_report.json\n";
            cleanup();
            return 1;
        }
    }
    cleanup();
    std::cout << "render-pack-qa OK: tracks=7 menus=" << menus_json.size()
              << " intro=" << intro_json.size() << " peak_tex_gpu_bytes=" << peak_gpu_bytes
              << " tfx=" << (tfx_bundle.loaded ? 1 : 0) << '\n';
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path assets = "build/port-assets";
    std::filesystem::path profile_path, export_dir, export_font_dir, export_media_dir,
        export_tex_dir, export_cars_dir, render_qa_dir;
    std::vector<std::filesystem::path> cli_packs;
    std::string font_ttf;
    int font_scale = 8;
    rd::i32 initial_track = 0;
    unsigned tick_limit = 0;
    bool vsync = true;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--assets" && i + 1 < argc) {
            assets = argv[++i];
        } else if (arg == "--export-assets" && i + 1 < argc && export_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            export_dir = argv[++i];
        } else if (arg == "--export-font-sheet" && i + 1 < argc && export_font_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            export_font_dir = argv[++i];
        } else if (arg == "--export-media" && i + 1 < argc && export_media_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            export_media_dir = argv[++i];
        } else if (arg == "--export-textures" && i + 1 < argc && export_tex_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            export_tex_dir = argv[++i];
        } else if (arg == "--export-cars" && i + 1 < argc && export_cars_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            export_cars_dir = argv[++i];
        } else if (arg == "--render-pack-qa" && i + 1 < argc && render_qa_dir.empty() &&
                   argv[i + 1][0] && !std::string_view(argv[i + 1]).starts_with("--")) {
            render_qa_dir = argv[++i];
        } else if (arg == "--font-ttf" && i + 1 < argc) {
            font_ttf = argv[++i];
        } else if (arg == "--font-scale" && i + 1 < argc) {
            const std::string_view val = argv[++i];
            int s = 0;
            auto res = std::from_chars(val.data(), val.data() + val.size(), s);
            if (res.ec != std::errc{} || res.ptr != val.data() + val.size() || s < 2 || s > 12) {
                std::cerr << "Expected --font-scale 2..12\n";
                return 2;
            }
            font_scale = s;
        } else if (arg == "--profile" && i + 1 < argc) {
            profile_path = argv[++i];
        } else if (arg == "--pack" && i + 1 < argc && argv[i + 1][0] &&
                   !std::string_view(argv[i + 1]).starts_with("--")) {
            cli_packs.emplace_back(argv[++i]);
        } else if (arg == "--track" && i + 1 < argc) {
            const std::string_view val = argv[++i];
            int t = 0;
            auto res = std::from_chars(val.data(), val.data() + val.size(), t);
            if (res.ec != std::errc{} || res.ptr != val.data() + val.size() || t < 0 || t > 6) {
                std::cerr << "Expected --track 0..6\n";
                return 2;
            }
            initial_track = t;
        } else if (arg == "--ticks" && i + 1 < argc) {
            const std::string_view val = argv[++i];
            auto res = std::from_chars(val.data(), val.data() + val.size(), tick_limit);
            if (res.ec != std::errc{} || res.ptr != val.data() + val.size() || !tick_limit) {
                std::cerr << "Expected --ticks N (N >= 1)\n";
                return 2;
            }
        } else if (arg == "--no-vsync") {
            vsync = false;
        } else {
            std::cerr << "Usage: racing_dynamite_tools [--assets DIR] [--profile DIR] "
                         "[--pack DIR]... [--track 0..6] [--ticks N] [--no-vsync] "
                         "[--export-assets NEW_DIR] [--export-media NEW_DIR] "
                         "[--export-textures NEW_DIR] [--export-cars NEW_DIR] "
                         "[--render-pack-qa OUT_DIR] "
                         "[--export-font-sheet NEW_DIR [--font-ttf PATH] [--font-scale 2..12]]\n";
            return 2;
        }
    }

    const int export_modes = (!export_dir.empty() ? 1 : 0) + (!export_font_dir.empty() ? 1 : 0) +
                             (!export_media_dir.empty() ? 1 : 0) +
                             (!export_tex_dir.empty() ? 1 : 0) +
                             (!export_cars_dir.empty() ? 1 : 0) +
                             (!render_qa_dir.empty() ? 1 : 0);
    if (export_modes > 1) {
        std::cerr << "Use only one of --export-assets, --export-font-sheet, --export-media, "
                     "--export-textures, --export-cars or --render-pack-qa.\n";
        return 2;
    }

    const std::filesystem::path data_dir = assets / "data";
    std::error_code ec;
    if (!std::filesystem::is_directory(data_dir, ec)) {
        std::cerr << "Assets data directory not found: " << data_dir.string() << '\n';
        return 1;
    }

    // Export uses only the read-only game data. It needs no window or player profile.
    if (!export_dir.empty()) {
        const auto absolute = std::filesystem::absolute(export_dir, ec);
        if (ec) {
            std::cerr << "Invalid export path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose an export directory outside the retail data directory.\n";
            return 1;
        }
        rd::headless::PosixCaseInsensitiveVfs files(data_dir);
        std::string error;
        if (!rd::assets::export_menu_assets(files, export_dir, error)) {
            std::cerr << "Menu export failed: " << error << '\n';
            return 1;
        }
        std::cout << "Exported 128 artwork PNGs and pack.json to " << export_dir << '\n';
        return 0;
    }

    if (!export_font_dir.empty()) {
        const auto absolute = std::filesystem::absolute(export_font_dir, ec);
        if (ec) {
            std::cerr << "Invalid export path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose an export directory outside the retail data directory.\n";
            return 1;
        }
        rd::headless::PosixCaseInsensitiveVfs files(data_dir);
        std::string error;
        if (!export_font_sheet_dir(files, export_font_dir, font_ttf, font_scale, error)) {
            std::cerr << "Font sheet export failed: " << error << '\n';
            return 1;
        }
        std::cout << "Exported beveled font sheets, glyphs and metrics.json to " << export_font_dir
                  << '\n';
        return 0;
    }

    if (!export_media_dir.empty()) {
        const auto absolute = std::filesystem::absolute(export_media_dir, ec);
        if (ec) {
            std::cerr << "Invalid export path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose an export directory outside the retail data directory.\n";
            return 1;
        }
        rd::headless::PosixCaseInsensitiveVfs files(data_dir);
        std::string error;
        rd::assets::MediaExportSummary summary{};
        if (!rd::assets::export_media_assets(files, export_media_dir, error, {}, &summary)) {
            std::cerr << "Media export failed: " << error << '\n';
            return 1;
        }
        std::cout << "Exported " << summary.sfx_count << " SFX WAVs, "
                  << summary.video_clip_count << " intro clips (" << summary.video_frame_count
                  << " PNG frames) and pack.json to " << export_media_dir << '\n';
        return 0;
    }

    if (!export_tex_dir.empty()) {
        const auto absolute = std::filesystem::absolute(export_tex_dir, ec);
        if (ec) {
            std::cerr << "Invalid export path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose an export directory outside the retail data directory.\n";
            return 1;
        }
        rd::headless::PosixCaseInsensitiveVfs files(data_dir);
        std::string error;
        std::size_t exported_pages = 0;
        if (!rd::assets::export_texture_assets(files, export_tex_dir, error, &exported_pages)) {
            std::cerr << "Texture export failed: " << error << '\n';
            return 1;
        }
        std::cout << "Exported " << exported_pages << " 3D texture page PNGs and pack.json to "
                  << export_tex_dir << '\n';
        return 0;
    }

    if (!export_cars_dir.empty()) {
        const auto absolute = std::filesystem::absolute(export_cars_dir, ec);
        if (ec) {
            std::cerr << "Invalid export path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose an export directory outside the retail data directory.\n";
            return 1;
        }
        rd::headless::PosixCaseInsensitiveVfs files(data_dir);
        std::string error;
        std::size_t exported_cars = 0;
        if (!rd::assets::export_car_assets(files, export_cars_dir, error, &exported_cars)) {
            std::cerr << "Car export failed: " << error << '\n';
            return 1;
        }
        std::cout << "Exported " << exported_cars << " retail car bundles and pack.json to "
                  << export_cars_dir << '\n';
        return 0;
    }

    if (!render_qa_dir.empty()) {
        const auto absolute = std::filesystem::absolute(render_qa_dir, ec);
        if (ec) {
            std::cerr << "Invalid render QA path: " << ec.message() << '\n';
            return 1;
        }
        const auto relative = std::filesystem::relative(absolute, data_dir, ec);
        if (ec || relative.empty() || *relative.begin() != "..") {
            std::cerr << "Choose a QA output directory outside the retail data directory.\n";
            return 1;
        }
        return render_pack_qa(assets, data_dir, cli_packs, render_qa_dir);
    }

    if (profile_path.empty() && tick_limit == 0) {
        profile_path = default_profile_dir();
    }

    rd::mod_tools::ImGuiHost host;
    rd::mod_tools::ImGuiHostConfig hcfg{};
    hcfg.title = "Racing Dynamite — Mod Tools";
    hcfg.width = 1440;
    hcfg.height = 900;
    hcfg.hidden = (tick_limit > 0);
    hcfg.vsync = vsync;
    if (!profile_path.empty()) {
        hcfg.ini_path = profile_path / "mod_tools_imgui.ini";
    }

    std::string host_err;
    const bool gl_active = host.open(hcfg, &host_err);
    if (!gl_active) {
        if (tick_limit == 0) {
            std::cerr << "Unable to open Mod Tools OpenGL 3.3 window: " << host_err << '\n';
            return 1;
        }
        // Headless dummy-driver smoke path: load track & run diagnostics without GL
        TrackSession session(data_dir);
        std::string err;
        if (!session.load_track(initial_track, &err)) {
            std::cerr << "Track load failed: " << err << '\n';
            return 1;
        }
        for (unsigned t = 0; t < tick_limit; ++t) {
            if (!session.step_race_tick()) {
                std::cerr << "Headless step failed\n";
                return 1;
            }
        }
        const auto stats = rd::mod_tools::analyze_track(session.ctx);
        std::cout << "ticks=" << tick_limit << " track=" << stats.track_index << "(" << stats.name
                  << ") plc=" << stats.plc_objects << " warnings=" << stats.warnings.size()
                  << " renderer=dummy\n";
        return 0;
    }

    rd::enhanced::GlRaceRenderer race_renderer;
    rd::ui::GlFrameBlitter frame_blitter;
    rd::mod_tools::OffscreenViewport viewport;
    std::string gl_err;
    if (!race_renderer.init(host.gl(), &gl_err) || !frame_blitter.init(host.gl(), &gl_err) ||
        !viewport.init(host.gl())) {
        if (gl_err.empty()) gl_err = "OffscreenViewport::init failed";
        std::cerr << "Mod Tools renderer init failed: " << gl_err << '\n';
        return 1;
    }

    rd::mod_tools::ModToolRegistry registry;
    registry.add(std::make_unique<rd::mod_tools::TrackSceneInspectorTool>());
    rd::assets::PackOptions pack_options;
    if (const auto* base = SDL_GetBasePath()) {
        pack_options.app_packs = std::filesystem::path(base) / "packs";
    }
    if (!profile_path.empty()) {
        pack_options.profile_packs = profile_path / "packs";
        rd::enhanced::EnhancedConfig saved_cfg{};
        if (rd::enhanced::load_enhanced_config(profile_path / "enhanced.json", saved_cfg)) {
            pack_options.enabled_packs = std::move(saved_cfg.enabled_packs);
        }
    }
    pack_options.cli_packs = cli_packs;
    auto pack_inspector = std::make_unique<rd::mod_tools::AssetPackInspectorTool>();
    auto* pack_inspector_ptr = pack_inspector.get();
    pack_inspector_ptr->init(host.gl(), pack_options);
    pack_inspector_ptr->reload(false);
    registry.add(std::move(pack_inspector));

    std::unique_ptr<TrackSession> session;
    rd::mod_tools::TrackStats stats{};
    rd::mod_tools::FreeFlyCamera camera{};
    rd::i32 active_track = -1;
    rd::i32 requested_track = initial_track;
    rd::i32 selected_placement = -1;

    auto load_track_into_session = [&](rd::i32 trk) -> bool {
        auto next = std::make_unique<TrackSession>(data_dir);
        std::string err;
        if (!next->load_track(trk, &err)) {
            std::cerr << "Failed loading track " << trk << ": " << err << '\n';
            return false;
        }
        session = std::move(next);
        active_track = trk;
        selected_placement = -1;
        stats = rd::mod_tools::analyze_track(session->ctx);
        if (!session->ctx.world.cameras.empty()) {
            rd::gfx::LisaCamera cam = session->ctx.lisa.camera;
            session->ctx.world.set_race_view(cam, 0);
            camera.sync_from_camera(cam);
        }
        registry.notify_track_loaded(session->ctx, stats);
        return true;
    };

    if (!load_track_into_session(requested_track)) {
        pack_inspector_ptr->shutdown();
    viewport.shutdown();
        frame_blitter.shutdown();
        race_renderer.shutdown();
        host.close();
        return 1;
    }

    rd::enhanced::EnhancedConfig enh_cfg{};
    enh_cfg.resolution_mode = rd::enhanced::ResolutionMode::match_window;
    enh_cfg.aspect_mode = rd::enhanced::AspectMode::hor_plus;
    enh_cfg.hud_scale = rd::enhanced::HudScale::auto_scale;

    bool classic_preview = false;
    bool show_hud = false;
    bool sim_paused = true;
    bool step_one_tick = false;
    bool viewport_hovered = false;
    bool viewport_focused = false;
    rd::i32 desired_vp_w = 960;
    rd::i32 desired_vp_h = 540;
    bool running = true;
    unsigned frames = 0;
    rd::u64 last_ns = SDL_GetTicksNS();

    while (running && (tick_limit == 0 || frames < tick_limit)) {
        const rd::u64 now_ns = SDL_GetTicksNS();
        const float dt_s =
            static_cast<float>(now_ns >= last_ns ? (now_ns - last_ns) : 0ull) * 1e-9f;
        last_ns = now_ns;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            host.process_event(e);
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                running = false;
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                if (e.key.scancode == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                    running = false;
                } else if (e.key.scancode == SDL_SCANCODE_F1 && !host.want_capture_keyboard()) {
                    classic_preview = !classic_preview;
                }
            }
        }
        if (!running) break;

        if (requested_track != active_track) {
            if (!load_track_into_session(requested_track)) {
                requested_track = active_track;
            }
        }

        if (session && (!sim_paused || step_one_tick)) {
            step_one_tick = false;
            session->step_race_tick();
        }

        if (session && viewport.ensure_size(desired_vp_w, desired_vp_h)) {
            if (classic_preview) {
                const rd::u32 sw = session->ctx.primary_surface.width > 0
                                       ? static_cast<rd::u32>(session->ctx.primary_surface.width)
                                       : 0u;
                const rd::u32 sh = session->ctx.primary_surface.height > 0
                                       ? static_cast<rd::u32>(session->ctx.primary_surface.height)
                                       : 0u;
                const rd::u64 key = (1ull << 62) | (session->surface_gen & ((1ull << 62) - 1ull));
                frame_blitter.draw_indexed_4_3(viewport.width(), viewport.height(), sw, sh,
                                               session->ctx.primary_surface.pixels,
                                               session->ctx.primary_surface.palette, key,
                                               rd::ui::BlitFilter::nearest, viewport.fbo());
            } else {
                rd::gfx::LisaCamera override_cam{};
                rd::enhanced::RaceRenderTarget target{};
                target.target_fbo = viewport.fbo();
                target.draw_hud = show_hud;
                if (camera.enabled) {
                    override_cam = camera.to_lisa_camera();
                    target.camera_override = &override_cam;
                }
                race_renderer.render_race(session->ctx, viewport.width(), viewport.height(),
                                          enh_cfg, nullptr, 1.0, target);
            }
        }

        host.begin_frame();
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Reload Track")) {
                    load_track_into_session(active_track);
                }
                if (ImGui::MenuItem("Reload Asset Packs")) {
                    pack_inspector_ptr->reload(true);
                }
                if (ImGui::MenuItem("Exit", "Alt+F4")) {
                    running = false;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                ImGui::MenuItem("Original 320x200 Preview", "F1", &classic_preview);
                ImGui::MenuItem("In-Race HUD", nullptr, &show_hud);
                ImGui::MenuItem("Free-Fly Camera", nullptr, &camera.enabled);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Tools")) {
                for (const auto& t : registry.tools()) {
                    bool vis = t->visible();
                    if (ImGui::MenuItem(std::string(t->title()).c_str(), nullptr, &vis)) {
                        t->set_visible(vis);
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        rd::mod_tools::ModToolContext tool_ctx{};
        tool_ctx.engine_ctx = session ? &session->ctx : nullptr;
        tool_ctx.stats = &stats;
        tool_ctx.camera = &camera;
        tool_ctx.config = &enh_cfg;
        tool_ctx.render_stats = &race_renderer.last_stats();
        tool_ctx.viewport = &viewport;
        tool_ctx.classic_preview = &classic_preview;
        tool_ctx.show_hud = &show_hud;
        tool_ctx.sim_paused = &sim_paused;
        tool_ctx.step_one_tick = &step_one_tick;
        tool_ctx.requested_track = &requested_track;
        tool_ctx.selected_placement = &selected_placement;
        tool_ctx.viewport_hovered = &viewport_hovered;
        tool_ctx.viewport_focused = &viewport_focused;
        tool_ctx.desired_vp_w = &desired_vp_w;
        tool_ctx.desired_vp_h = &desired_vp_h;
        tool_ctx.dt_seconds = dt_s > 0.0f ? dt_s : (1.0f / 60.0f);
        registry.draw_all(tool_ctx);

        host.end_frame();
        ++frames;
    }

    if (tick_limit > 0) {
        std::cout << "ticks=" << frames << " track=" << stats.track_index << "(" << stats.name
                  << ") plc=" << stats.plc_objects << " warnings=" << stats.warnings.size()
                  << " renderer=opengl33\n";
    }

    pack_inspector_ptr->shutdown();
    viewport.shutdown();
    frame_blitter.shutdown();
    race_renderer.shutdown();
    session.reset();
    host.close();
    return 0;
}
