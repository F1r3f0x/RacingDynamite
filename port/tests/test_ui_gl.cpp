#include "headless_backend.hpp"

#include <rd/assets/tfx_patch.hpp>
#include <rd/core/gfx/font_system.hpp>
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/ui/beveled_font.hpp>
#include <rd/ui/clay_context.hpp>
#include <rd/ui/clay_gl_renderer.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_horizontal_wipe.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/glide_materials.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/ignition_menu_renderer.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/procedural_chrome.hpp>
#include <rd/ui/ui_font_atlas.hpp>
#include <rd/ui/ui_host.hpp>
#include <rd/ui/widgets.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
}

void assert_gl_hygiene(const rd::ui::GlApi& gl, const char* label) {
    require(gl.GetError() == GL_NO_ERROR, std::string(label) + ": GL error");
    GLint active_tex = 0, bound_fbo = 0, scissor = 0;
    gl.GetIntegerv(GL_ACTIVE_TEXTURE, &active_tex);
    gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &bound_fbo);
    gl.GetIntegerv(GL_SCISSOR_TEST, &scissor);
    require(active_tex == GL_TEXTURE0 && bound_fbo == 0 && scissor == 0,
            std::string(label) + ": GL state hygiene violated");
}

void assert_chrome_gl_hygiene(const rd::ui::GlApi& gl, const char* label) {
    assert_gl_hygiene(gl, label);
    GLint blend = -1, depth = -1, vao = -1, texture = -1;
    gl.GetIntegerv(GL_BLEND, &blend);
    gl.GetIntegerv(GL_DEPTH_TEST, &depth);
    gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    require(blend == 0 && depth == 0 && vao == 0 && texture == 0,
            std::string(label) + ": leaked blend, depth, VAO or texture binding");
}

struct OffscreenTarget {
    const rd::ui::GlApi* gl = nullptr;
    GLuint fbo = 0;
    GLuint tex = 0;
    int w = 0;
    int h = 0;

    bool create(const rd::ui::GlApi& api, int width, int height) {
        destroy();
        gl = &api;
        w = width;
        h = height;
        gl->ActiveTexture(GL_TEXTURE0);
        gl->GenTextures(1, &tex);
        gl->BindTexture(GL_TEXTURE_2D, tex);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        gl->GenFramebuffers(1, &fbo);
        gl->BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        const bool ok = (gl->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        gl->BindFramebuffer(GL_FRAMEBUFFER, 0);
        gl->BindTexture(GL_TEXTURE_2D, 0);
        return ok;
    }

    void clear(float grey) const {
        gl->BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl->ClearColor(grey, grey, grey, 1.0f);
        gl->Clear(GL_COLOR_BUFFER_BIT);
        gl->BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void read_rgba(std::vector<std::uint8_t>& out) const {
        out.resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4u);
        gl->BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl->PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl->ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
        gl->BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void destroy() {
        if (!gl) return;
        if (fbo) gl->DeleteFramebuffers(1, &fbo);
        if (tex) gl->DeleteTextures(1, &tex);
        fbo = tex = 0;
        w = h = 0;
        gl = nullptr;
    }

    ~OffscreenTarget() { destroy(); }
};

// GL readback starts at the bottom left. Menu layout starts at the top left.
std::array<rd::u8, 3> pixel_at(const std::vector<rd::u8>& rgba, int w, int h, int x, int y) {
    const auto i = (static_cast<std::size_t>(h - 1 - y) * w + x) * 4u;
    return {rgba.at(i), rgba.at(i + 1), rgba.at(i + 2)};
}

bool all_black(std::span<const rd::u8> rgba) {
    for (std::size_t i = 0; i < rgba.size(); i += 4) {
        if (rgba[i] || rgba[i + 1] || rgba[i + 2]) return false;
    }
    return true;
}

std::size_t count_distinct_colors(const std::vector<std::uint8_t>& rgba, int w, int h, int x0,
                                  int y0, int x1, int y1) {
    std::set<std::uint32_t> uniq;
    const int sx = std::max(1, (x1 - x0) / 64);
    const int sy = std::max(1, (y1 - y0) / 64);
    for (int y = y0; y < y1; y += sy) {
        if (y < 0 || y >= h) continue;
        for (int x = x0; x < x1; x += sx) {
            if (x < 0 || x >= w) continue;
            const std::size_t off = (static_cast<std::size_t>(y) * w + x) * 4u;
            const std::uint32_t c = (std::uint32_t(rgba[off]) << 16) |
                                    (std::uint32_t(rgba[off + 1]) << 8) |
                                    std::uint32_t(rgba[off + 2]);
            uniq.insert(c);
            if (uniq.size() > 64) return uniq.size();
        }
    }
    return uniq.size();
}

bool has_non_black(const std::vector<std::uint8_t>& rgba, int w, int y0, int y1, int x0, int x1) {
    const int sy = std::max(1, (y1 - y0) / 32);
    const int sx = std::max(1, (x1 - x0) / 16);
    for (int y = y0; y < y1; y += sy) {
        for (int x = x0; x < x1; x += sx) {
            const std::size_t off = (static_cast<std::size_t>(y) * w + x) * 4u;
            if (rgba[off] > 4 || rgba[off + 1] > 4 || rgba[off + 2] > 4) return true;
        }
    }
    return false;
}

void test_procedural_chrome_renderer(const rd::ui::GlApi& gl) {
    using namespace rd::ui;
    ProceduralChromeRenderer chrome;
    std::string err;
    require(chrome.init(gl, &err), err);
    constexpr SdfBandCapsule rows[] = {
        {90.0f, 250.0f, 100.0f, false},
        {90.0f, 180.0f, 119.0f, true},
        {90.0f, 180.0f, 138.0f, true},
    };
    std::vector<rd::u8> rgba;
    for (int scale : {3, 4, 6}) {
        const int w = 640 * scale, h = 360 * scale;
        const PixelRect screen{0, 0, w, h};
        const PixelRect canvas{80 * scale, 0, 480 * scale, h};
        OffscreenTarget target;
        require(target.create(gl, w, h), "Failed to create chrome target");
        auto prepare = [&](float grey) {
            target.clear(grey);
            // A stale scissor must not clip the pass. Check cleanup even from a dirty state.
            gl.Enable(GL_SCISSOR_TEST);
            gl.Scissor(0, 0, 1, 1);
            gl.Enable(GL_DEPTH_TEST);
            gl.BindTexture(GL_TEXTURE_2D, target.tex);
            gl.ActiveTexture(GL_TEXTURE1);
        };
        auto sample = [&](int x, int y) { return pixel_at(rgba, w, h, x, y); };
        auto band = [&](int x, int y) {
            return sample(canvas.x + x * scale + scale / 2, y * scale);
        };

        prepare(0.0f);
        chrome.draw_band_group(w, h, canvas, 480, 360, rows, target.fbo);
        assert_chrome_gl_hygiene(gl, "SDF bands");
        target.read_rgba(rgba);
        const auto red = band(130, 100), blue = band(130, 119);
        require(red[0] > 120 && red[2] < 50 && blue[2] > 120 && blue[0] < 50,
                "Stacked capsules must have a crimson top and cobalt bottom");
        require(band(220, 100)[0] > 120 && band(220, 119)[2] == 0,
                "Lower capsule must step in at the right edge");
        require(band(77, 100)[1] > 200 && band(78, 100)[1] < 50 && band(79, 100)[1] > 200,
                "Expected white/black/white rim at 13 units before the text");
        // At 19-unit pitch the radius-11 caps recede between rows. The rims overlap
        // by three units across the common span, with a black stripe down the middle.
        for (int y : {109, 128}) {
            auto contact = [&](int x, int dy = 0) {
                return sample(canvas.x + x * scale + scale / 2, (y + dy) * scale + scale / 2);
            };
            require(contact(80)[1] == 0 && contact(83)[1] > 180,
                    "Adjacent capsule ends must curve inward at the left edge");
            require(contact(130, -1)[1] > 180 && contact(130)[1] < 50 && contact(130, 1)[1] > 180,
                    "Expected a white/black/white stripe where the capsules touch");
        }
        require(band(189, 112)[1] > 180 && band(192, 112)[1] == 0 &&
                    band(189, 128)[1] == 0 && band(192, 138)[1] > 180,
                "Stepped and equal-width rows must retain individual right caps");

        prepare(1.0f);
        chrome.draw_corners(w, h, screen, h / 12.0f, target.fbo);
        assert_chrome_gl_hygiene(gl, "SDF corners");
        target.read_rgba(rgba);
        require(sample(0, 0)[0] == 0 && sample(w - 1, h - 1)[0] == 0 &&
                    sample(w / 2, h / 2)[0] == 255,
                "Corner mask must black out the corners and preserve the center");
        const auto shadow = sample(w / 2, 2)[0];
        require(shadow > 100 && shadow < 240, "Missing inner edge vignette");

        prepare(1.0f);
        chrome.draw_wave_mask(w, h, screen, 30.0f, target.fbo);
        assert_chrome_gl_hygiene(gl, "Open SDF iris");
        target.read_rgba(rgba);
        // At progress 30 the horizontal radius is 45% of the screen width.
        const auto feather = sample(w * 92 / 100, h / 2)[0];
        require(sample(w / 2, h / 2)[0] == 255 && sample(0, 0)[0] == 0 &&
                    feather > 50 && feather < 200,
                "Expected an open center, feathered ellipse and black exterior");

        prepare(1.0f);
        chrome.draw_wave_mask(w, h, screen, 0.0f, target.fbo);
        assert_chrome_gl_hygiene(gl, "Closed SDF iris");
        target.read_rgba(rgba);
        require(all_black(rgba), "Closed SDF iris leaked pixels at " + std::to_string(h) + "p");
    }
    chrome.shutdown();
    std::cout << "  [OK] Procedural chrome at 1080p, 1440p and 4K (bands, corners, iris)\n";
}

void test_menu_artwork_order(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline) {
    OffscreenTarget output, red, green;
    require(output.create(gl, 32, 32) && red.create(gl, 1, 1) && green.create(gl, 1, 1),
            "Menu artwork test targets");
    auto fill = [&](const OffscreenTarget& target, float r, float g, float a) {
        gl.BindFramebuffer(GL_FRAMEBUFFER, target.fbo);
        gl.ClearColor(r, g, 0.0f, a);
        gl.Clear(GL_COLOR_BUFFER_BIT);
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    };
    fill(red, 1, 0, 1);
    fill(green, 0, 0.5f, 0.5f); // Premultiplied green.
    rd::hal::Palette256 palette{};
    palette[1] = {0, 0, 255};
    constexpr rd::ui::PixelRect canvas{0, 0, 32, 32};
    auto stripe = [&](int x) {
        pipeline.set_viewport_top_down({x, 0, 3, 32}, true);
        pipeline.clear_viewport(1, 2);
        pipeline.disable_scissor();
    };
    std::vector<rd::u8> pixels;
    auto resolve = [&] {
        pipeline.resolve({.dst_w = 32, .dst_h = 32, .canvas = canvas, .target_fbo = output.fbo});
        output.read_rgba(pixels);
        assert_gl_hygiene(gl, "menu artwork composition");
    };
    auto check = [&](int x, int y, std::array<int, 3> expected, const char* label) {
        const auto rgb = pixel_at(pixels, 32, 32, x, y);
        for (int i = 0; i < 3; ++i) require(std::abs(rgb[i] - expected[i]) <= 1, label);
    };
    require(pipeline.begin_frame(32, 32) && pipeline.prepare_rgba_layers(), "Menu RGBA layer");
    pipeline.sync_palette(palette);
    pipeline.defer_rgba_layer(red.tex, canvas);
    stripe(17);
    pipeline.defer_rgba_quad(green.tex, {0, 0, 22, 32}, {16, 4, 28, 16, 16, 28, 4, 16});
    stripe(9);
    resolve();
    check(14, 16, {127, 128, 0}, "Overlapping pack images lost alpha");
    check(18, 16, {0, 128, 127}, "Covered artwork reappeared through an indexed sprite");
    check(10, 16, {0, 0, 255}, "Later indexed layer did not cover artwork");
    check(23, 16, {255, 0, 0}, "Transformed artwork escaped its clip");
    check(6, 6, {255, 0, 0}, "Rotated artwork filled the bounding rectangle");

    require(pipeline.begin_frame(32, 32), "Menu RGBA second frame");
    pipeline.defer_rgba_layer(green.tex, canvas);
    resolve();
    check(14, 16, {0, 128, 0}, "Previous frame leaked into translucent artwork");

    // Verify IgnitionMenuRenderer::render_premultiplied_sprites (premultiplied alpha,
    // negative-origin canvas clipping and clip_right reveal clipping).
    rd::ui::IgnitionMenuRenderer menu_renderer;
    std::string err;
    require(menu_renderer.init(gl, &err), "IgnitionMenuRenderer premul test init: " + err);
    gl.BindFramebuffer(GL_FRAMEBUFFER, output.fbo);
    gl.ClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    const rd::ui::MenuLayers frame{.fb_w = 32, .fb_h = 32, .target_fbo = output.fbo,
                                   .canvas = {0, 0, 32, 32}, .width = 32, .height = 32};
    const rd::ui::MenuSprite sprites[] = {
        {green.tex, 0.0f, -8.0f, 24.0f, 20.0f, 16}, // Clipped top (<0) and right (clip_right=16)
        {green.tex, 0.0f, -40.0f, 16.0f, 16.0f, 0}, // Completely off-canvas above top
    };
    menu_renderer.render_premultiplied_sprites(frame, sprites);
    assert_gl_hygiene(gl, "render_premultiplied_sprites");
    output.read_rgba(pixels);
    check(8, 6, {127, 128, 0}, "Premultiplied sprite blended incorrectly over red");
    check(20, 6, {255, 0, 0}, "Premultiplied sprite escaped clip_right");
    check(8, 16, {255, 0, 0}, "Premultiplied sprite extended past bottom edge");
    menu_renderer.shutdown();
}

void run_procedural_fallback_test(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline) {
    rd::ui::HdMenuBackdrop backdrop;
    std::string err;
    require(backdrop.init_gl(gl, &err), "backdrop.init_gl failed: " + err);
    require(!backdrop.assets_loaded(), "Fresh backdrop must not have assets loaded");

    OffscreenTarget target;
    require(target.create(gl, 1280, 720), "OffscreenTarget 1280x720 failed");

    while (gl.GetError() != GL_NO_ERROR) {}
    backdrop.advance(0.1);
    backdrop.render(pipeline, 1280, 720, rd::ui::BackdropAspect::cover, target.fbo);
    assert_gl_hygiene(gl, "procedural fallback");

    std::vector<std::uint8_t> rgba;
    target.read_rgba(rgba);
    require(count_distinct_colors(rgba, 1280, 720, 0, 0, 1280, 720) > 10,
            "Procedural fallback expected >10 distinct colors");
    backdrop.shutdown_gl();
    std::cout << "  [OK] Pre-asset procedural Ignition backdrop rendered cleanly at 1280x720\n";
}

void run_hd_backdrop_and_bands_tests(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline,
                                     rd::headless::PosixCaseInsensitiveVfs& vfs,
                                     const rd::ui::MenuAssetBundle& assets) {
    rd::ui::HdMenuBackdrop backdrop;
    std::string err;
    require(backdrop.init_gl(gl, &err), "backdrop.init_gl failed: " + err);
    require(backdrop.load_assets(vfs, &err), "backdrop.load_assets failed: " + err);
    require(backdrop.assets_loaded(), "backdrop must report assets_loaded");

    // Advance a few frames into the active TEST.PFM sequence so frames are rich with track/car geometry
    const rd::u32 initial_frame = backdrop.current_frame_index();
    for (int i = 0; i < 12; ++i) {
        backdrop.advance(0.1);
    }
    require(backdrop.current_frame_index() != initial_frame,
            "HdMenuBackdrop::advance did not step TEST.PFM frames");

    struct ResCase {
        int w;
        int h;
        const char* name;
    };
    constexpr std::array<ResCase, 4> kRes = {{
        {1280, 720, "1280x720"},
        {1920, 1080, "1920x1080"},
        {2560, 1080, "2560x1080"},
        {3840, 2160, "3840x2160"},
    }};

    std::vector<std::uint8_t> rgba;
    for (const auto& rc : kRes) {
        OffscreenTarget target;
        require(target.create(gl, rc.w, rc.h), std::string("OffscreenTarget failed: ") + rc.name);

        // 1. Cover mode (edge-to-edge widescreen)
        while (gl.GetError() != GL_NO_ERROR) {}
        backdrop.render(pipeline, rc.w, rc.h, rd::ui::BackdropAspect::cover, target.fbo);
        assert_gl_hygiene(gl, rc.name);
        target.read_rgba(rgba);
        const std::size_t cover_colors = count_distinct_colors(rgba, rc.w, rc.h, 0, 0, rc.w, rc.h);
        require(cover_colors > 20,
                std::string(rc.name) + " Cover expected >20 colors, got " +
                    std::to_string(cover_colors));
        const int margin = rc.w / 12;
        require(has_non_black(rgba, rc.w, rc.h / 6, (5 * rc.h) / 6, 0, margin) &&
                    has_non_black(rgba, rc.w, rc.h / 6, (5 * rc.h) / 6, rc.w - margin, rc.w),
                std::string(rc.name) + " Cover side margins must be non-black");

        // 2. 4:3 pillarboxed mode (pure black sidebars + rich center)
        while (gl.GetError() != GL_NO_ERROR) {}
        backdrop.render(pipeline, rc.w, rc.h, rd::ui::BackdropAspect::aspect_4_3, target.fbo);
        assert_gl_hygiene(gl, rc.name);
        target.read_rgba(rgba);
        const auto canvas = backdrop.compute_canvas(rc.w, rc.h, rd::ui::BackdropAspect::aspect_4_3);
        require(canvas.x > 8, std::string(rc.name) + " expected non-zero 4:3 pillarbox width");
        require(!has_non_black(rgba, rc.w, rc.h / 6, (5 * rc.h) / 6, 0, canvas.x - 2) &&
                    !has_non_black(rgba, rc.w, rc.h / 6, (5 * rc.h) / 6, canvas.x + canvas.w + 2,
                                   rc.w),
                std::string(rc.name) + " 4:3 pillarboxes must be pure black");
        require(count_distinct_colors(rgba, rc.w, rc.h, canvas.x, 0, canvas.x + canvas.w, rc.h) > 20,
                std::string(rc.name) + " 4:3 center expected >20 distinct colors");
        std::cout << "  [OK] HdMenuBackdrop TEST.PFM verified at " << rc.name
                  << " (Cover + 4:3, zero GL errors)\n";
    }

    // Verify frame advance produces visible pixel change
    OffscreenTarget target_720;
    require(target_720.create(gl, 1280, 720), "OffscreenTarget 1280x720 failed");
    backdrop.render(pipeline, 1280, 720, rd::ui::BackdropAspect::cover, target_720.fbo);
    std::vector<std::uint8_t> frame_a, frame_b;
    target_720.read_rgba(frame_a);
    for (int i = 0; i < 6; ++i) backdrop.advance(0.1);
    backdrop.render(pipeline, 1280, 720, rd::ui::BackdropAspect::cover, target_720.fbo);
    target_720.read_rgba(frame_b);
    std::size_t anim_diff = 0;
    for (std::size_t i = 0; i < frame_a.size(); i += 16) {
        if (frame_a[i] != frame_b[i] || frame_a[i + 1] != frame_b[i + 1] ||
            frame_a[i + 2] != frame_b[i + 2]) {
            ++anim_diff;
        }
    }
    require(anim_diff > 100, "Advancing TEST.PFM must change rendered pixels");

    // Test MenuBandCompositor (MENUBKG.DAT 3-row stepped bands + IGN_LOGO.PIC + 4 corners via MENU.TAB)
    rd::ui::MenuBandCompositor compositor;
    require(compositor.init(pipeline), "MenuBandCompositor::init failed");

    while (gl.GetError() != GL_NO_ERROR) {}
    require(backdrop.render_indexed(pipeline, 1280, 720, rd::ui::BackdropAspect::cover),
            "render_indexed failed");
    const std::array<rd::ui::MenuBandRow, 3> rows = {{
        {84, 5, 130, 0, false},
        {78, 6, 142, 0, true},
        {118, 7, 64, 0, false},
    }};
    const rd::ui::PixelRect band_dst{160, 0, 960, 720};
    require(compositor.composite_bands(pipeline, assets, band_dst, 320, 200, rows, 3),
            "composite_bands failed");
    compositor.composite_logo(pipeline, assets, {160 + 75 * 3, 2 * 3, 173 * 3, 57 * 3}, 3);
    compositor.composite_corners(pipeline, assets, {0, 0, 1280, 720}, 3, 3);
    backdrop.resolve_backdrop(pipeline, 1280, 720, rd::ui::BackdropAspect::cover, target_720.fbo);
    assert_gl_hygiene(gl, "MenuBandCompositor");

    std::vector<std::uint8_t> with_bands;
    target_720.read_rgba(with_bands);
    std::size_t band_diff = 0;
    for (std::size_t i = 0; i < frame_b.size(); i += 4) {
        if (frame_b[i] != with_bands[i] || frame_b[i + 1] != with_bands[i + 1] ||
            frame_b[i + 2] != with_bands[i + 2]) {
            ++band_diff;
        }
    }
    require(band_diff > 2000,
            "MENUBKG.DAT + IGN_LOGO.PIC + corners must visibly composite over backdrop (diff=" +
                std::to_string(band_diff) + ")");
    compositor.shutdown(pipeline);
    backdrop.shutdown_gl();
    std::cout << "  [OK] MenuBandCompositor verified (MENUBKG.DAT bands + logo + corners, diff="
              << band_diff << " px)\n";
}

void run_font_atlas_tests(const rd::ui::GlApi& gl, rd::headless::PosixCaseInsensitiveVfs& vfs,
                          const rd::ui::MenuAssetBundle& assets) {
    rd::ui::UiFontAtlas atlas;
    require(atlas.init_cpu(&assets), "UiFontAtlas::init_cpu failed");
    require(atlas.has_lft_fonts(), "UiFontAtlas must have LFT fonts loaded");
    require(atlas.init_gl(gl), "UiFontAtlas::init_gl failed");

    // 1. Exact pixel width parity vs rd::gfx::FontSystem::get_text_width on RED_LITE.LFT
    rd::gfx::SpriteAtlas core_sprites;
    core_sprites.init();
    rd::gfx::FontSystem core_fonts;
    core_fonts.init();
    const rd::i32 core_id = core_fonts.load(vfs, core_sprites, "BALTAZAR/DATA/RED_LITE.LFT");
    require(core_id >= 0, "Core FontSystem::load RED_LITE.LFT failed");
    core_fonts.fonts[static_cast<std::size_t>(core_id)].is_proportional = 1;
    core_fonts.fonts[static_cast<std::size_t>(core_id)].extra_spacing = 1;

    const std::string_view sample = "PLAY ENHANCED";
    const rd::i32 core_w = core_fonts.get_text_width(sample, core_id);
    const Clay_Dimensions ui_1x =
        atlas.measure_text(rd::ui::UiFontId::lft_red_lite, 15, 0, 0, sample);
    require(std::abs(ui_1x.width - static_cast<float>(core_w)) <= 1.0f,
            "LFT 1x width parity mismatch: ui=" + std::to_string(ui_1x.width) +
                " core=" + std::to_string(core_w));
    const Clay_Dimensions ui_2x =
        atlas.measure_text(rd::ui::UiFontId::lft_red_lite, 30, 0, 0, sample);
    require(std::abs(ui_2x.width - ui_1x.width * 2.0f) <= 1.0f,
            "LFT 2x integer scaling width mismatch");

    // 2. Per-glyph FreeType2 fallback on mixed-case path & bracket characters
    std::vector<rd::ui::GlyphQuad> quads;
    const std::string_view mixed = "/home/user/ignition_cd.iso [F2]";
    atlas.layout_glyphs(rd::ui::UiFontId::lft_red_lite, 18, 0, 10.0f, 20.0f, mixed, quads);
    require(!quads.empty(), "Mixed-case fallback must emit glyph quads");
    bool saw_ft_or_bmp = false;
    for (const auto& q : quads) {
        if (!q.is_rgba) saw_ft_or_bmp = true;
    }
    require(saw_ft_or_bmp, "Lowercase/brackets in LFT run must fall back to FreeType/8x8");

    // Scale the visible HD text about each line center, retaining the retail layout metrics.
    using rd::ui::TextMode;
    using rd::ui::UiFontId;
    const GLuint lft = atlas.lft_texture();
    const bool beveled = atlas.has_beveled_fonts();
    GLuint bevel = 0;
    auto check_scaled = [&](const rd::ui::GlyphQuad& cell, const rd::ui::GlyphQuad& ink,
                            float cx, float cy) {
        const float scale = beveled ? 0.92f : 1.0f;
        auto matches = [&](float original, float actual, float center) {
            return std::abs(actual - (center + (original - center) * scale)) < 0.001f;
        };
        require(matches(cell.x0, ink.x0, cx) && matches(cell.x1, ink.x1, cx) &&
                    matches(cell.y0, ink.y0, cy) && matches(cell.y1, ink.y1, cy),
                "Only HD text should scale to 92% about the measured line center");
    };
    for (auto id : {UiFontId::lft_red_lite, UiFontId::lft_red_dark, UiFontId::lft_red_grey,
                    UiFontId::lft_blue_lite, UiFontId::lft_blue_dark, UiFontId::lft_blue_grey,
                    UiFontId::lft_small, UiFontId::lft_mini, UiFontId::lft_result}) {
        const auto px = atlas.menu_font_size(id);
        const std::string_view text = id == UiFontId::lft_result ? "A 123\nGO!" : "A 123\nabcdeFGH!";
        std::vector<rd::ui::GlyphQuad> retail;
        atlas.layout_glyphs(id, px, 0, 0, 0, text, retail, TextMode::menu);
        quads.clear();
        atlas.layout_glyphs(id, px, 0, 0, 0, text, quads, TextMode::menu, true);
        require(quads.size() == retail.size() && !quads.empty(), "HD font lost retail glyphs");
        if (!bevel) bevel = quads.front().texture;
        require(bevel && ((bevel != lft) == beveled), "Incorrect HD font selection");
        const auto newline = text.find('\n');
        auto measure = [&](std::string_view line) {
            return atlas.measure_text(id, px, 0, 0, line, TextMode::menu);
        };
        const float first = measure(text.substr(0, newline)).width;
        const float second = measure(text.substr(newline + 1)).width;
        const auto size = measure(text);
        require(size.width == std::max(first, second) && size.height == 2 * px &&
                    retail.front().y0 == 0 && retail.back().y0 == px,
                "HD font changed menu measurements or row spacing");
        for (std::size_t i = 0; i < quads.size(); ++i) {
            const auto& cell = retail[i];
            require(cell.texture == lft && quads[i].texture == bevel, "Wrong menu glyph texture");
            check_scaled(cell, quads[i], (cell.y0 == 0 ? first : second) * 0.5f,
                         cell.y0 + px * 0.5f);
        }
    }
    const auto red = UiFontId::lft_red_lite;
    if (beveled) {
        quads.clear();
        atlas.layout_glyphs(red, 15, 0, 0, 0, "a", quads, TextMode::menu, true);
        const auto accent = quads.at(0);
        constexpr std::string_view edit = "a[F2]%";
        const auto px = atlas.menu_font_size(red);
        atlas.layout_glyphs(red, px, 0, 11, 17, edit, quads, TextMode::ui, true);
        require(quads.size() == 7 && (quads[0].u0 != quads[1].u0 || quads[0].v0 != quads[1].v0),
                "Editable lowercase a must not use the retail Å cell");
        require(quads[0].x0 == accent.x0 && quads[0].y0 == accent.y0,
                "Appending UI text rescaled the previous line");
        for (const auto& q : quads) require(q.texture == bevel, "Unstyled menu punctuation");
        const float advance = atlas.measure_text(red, px, 0, 0, "a", TextMode::ui).width;
        const float width = atlas.measure_text(red, px, 0, 0, edit, TextMode::ui).width;
        check_scaled({11, 17, 11 + advance, 17.0f + px}, quads[1], 11 + width * 0.5f, 17 + px * 0.5f);
    }
    // rd_font_menu resets extra spacing to zero and the race font skips absent parentheses.
    core_fonts.fonts[static_cast<std::size_t>(core_id)].extra_spacing = 0;
    constexpr std::string_view prompt = "RESTART? (Y/N)";
    const auto race_width = core_fonts.get_text_width(prompt, core_id);
    require(atlas.measure_text(red, 15, 0, 0, prompt, TextMode::race).width == race_width,
            "HD confirmation must use the race font advances");
    std::vector<rd::ui::GlyphQuad> race_retail;
    atlas.layout_glyphs(red, 15, 0, 0, 0, prompt, race_retail, TextMode::race);
    quads.clear();
    atlas.layout_glyphs(red, 15, 0, 0, 0, prompt, quads, TextMode::race, true);
    require(!race_retail.empty() && race_retail.back().x1 == race_width &&
                quads.size() == race_retail.size(), "HD confirmation lost retail glyphs or advances");
    for (std::size_t i = 0; i < quads.size(); ++i) {
        check_scaled(race_retail[i], quads[i], race_width * 0.5f, atlas.menu_font_size(red) * 0.5f);
    }
    atlas.sync_gpu();
    assert_gl_hygiene(gl, "HD glyph upload");

    // 3. Clay_SetMeasureTextFunction integration
    rd::ui::ClayContext clay;
    require(clay.init(1280.0f, 720.0f), "ClayContext::init failed");
    clay.set_measure_text_fn(&rd::ui::UiFontAtlas::clay_measure_text, &atlas);
    clay.begin_layout();
    {
        Clay_ElementDeclaration root{};
        root.id = clay.hash_id("FontTestRoot");
        root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
        root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
        rd::ui::ClayElementScope scope(root);

        Clay_TextElementConfig t1{};
        t1.textColor = Clay_Color{255.0f, 255.0f, 255.0f, 255.0f};
        t1.fontId = static_cast<uint16_t>(rd::ui::UiFontId::lft_red_lite);
        t1.fontSize = 30;
        rd::ui::emit_text(clay.intern_string("PLAY ENHANCED"), t1);

        Clay_TextElementConfig t2{};
        t2.textColor = Clay_Color{220.0f, 230.0f, 240.0f, 255.0f};
        t2.fontId = static_cast<uint16_t>(rd::ui::UiFontId::ui_sans);
        t2.fontSize = 18;
        rd::ui::emit_text(clay.intern_string("/home/user/ignition_cd.iso"), t2);
    }
    Clay_RenderCommandArray cmds = clay.end_layout();
    require(clay.error_count() == 0, "Clay error with UiFontAtlas: " + clay.last_error());
    require(cmds.length >= 2, "Expected at least 2 text render commands");

    while (gl.GetError() != GL_NO_ERROR) {}
    atlas.sync_gpu();
    assert_gl_hygiene(gl, "UiFontAtlas::sync_gpu");
    atlas.shutdown();

    // 4. Zero-failure embedded 8x8 backup when TTF paths do not exist
    rd::ui::UiFontAtlas backup_atlas;
    require(backup_atlas.init_cpu(nullptr, "/nonexistent/sans.ttf", "/nonexistent/mono.ttf",
                                  "/nonexistent/bold.ttf"),
            "Backup UiFontAtlas::init_cpu failed");
    require(!backup_atlas.has_freetype_sans() && !backup_atlas.has_freetype_mono(),
            "Nonexistent TTF paths must disable FreeType faces");
    require(backup_atlas.init_gl(gl), "Backup UiFontAtlas::init_gl failed");
    quads.clear();
    const Clay_Dimensions bmp_dim =
        backup_atlas.measure_text(rd::ui::UiFontId::ui_sans, 16, 0, 0, "Fallback 8x8!");
    require(bmp_dim.width > 0.0f && bmp_dim.height >= 16.0f,
            "8x8 backup must produce positive text dimensions");
    backup_atlas.layout_glyphs(rd::ui::UiFontId::ui_sans, 16, 0, 0.0f, 0.0f, "Fallback 8x8!",
                               quads);
    require(!quads.empty() && quads[0].texture == backup_atlas.bitmap8_texture(),
            "8x8 backup must emit bitmap8_texture quads");
    assert_gl_hygiene(gl, "UiFontAtlas 8x8 backup");
    backup_atlas.set_menu_assets(&assets);
    quads.clear();
    backup_atlas.layout_glyphs(red, 15, 0, 0, 0, sample, quads, TextMode::menu, true);
    const auto& bitmap_p = assets.lft_font(red)->glyphs['P' - 32];
    require(!backup_atlas.has_beveled_fonts() && !quads.empty() &&
                quads.front().texture == backup_atlas.lft_texture() &&
                quads.front().x0 == 0 && quads.front().y0 == 0 &&
                quads.front().x1 == bitmap_p.width && quads.front().y1 == bitmap_p.height &&
                quads.back().x1 + 1 == ui_1x.width,
            "An unavailable bold font must leave retail lettering intact");
    backup_atlas.shutdown();

    // 5. Per-slot beveled font overrides (blue/red independence, toggle, corrupt rejection) + export.
    {
        const std::string bold_path = rd::ui::find_default_beveled_ttf();
        if (!bold_path.empty()) {
            std::ifstream in(bold_path, std::ios::binary);
            std::vector<rd::u8> ttf_bytes((std::istreambuf_iterator<char>(in)),
                                          std::istreambuf_iterator<char>());
            require(!ttf_bytes.empty(), "Failed to read default bold TTF bytes");

            rd::ui::UiFontAtlas override_atlas;
            require(override_atlas.init_cpu(&assets) && override_atlas.init_gl(gl),
                    "override_atlas init failed");
            const rd::ui::BevelStyleOverride cyan{{0, 240, 255}, {180, 255, 255}, {0, 120, 160}};
            const rd::ui::BevelStyleOverride magenta{{255, 40, 220}, {255, 180, 255}, {150, 0, 120}};
            require(override_atlas.set_beveled_font_override(rd::ui::UiFontId::lft_red_lite,
                                                             ttf_bytes, &cyan),
                    "set_beveled_font_override(red_lite) failed");
            require(override_atlas.has_font_overrides(), "has_font_overrides must be true");
            // Corrupt bytes must fail without clearing the valid red_lite override.
            const std::vector<rd::u8> corrupt = {0, 1, 2, 3, 4, 5, 6, 7};
            require(!override_atlas.set_beveled_font_override(rd::ui::UiFontId::lft_red_lite,
                                                              corrupt, &magenta),
                    "Corrupt font bytes must be rejected");

            std::vector<rd::ui::GlyphQuad> red_q, blue_q;
            override_atlas.layout_glyphs(rd::ui::UiFontId::lft_red_lite, 15, 0, 0, 0, "A", red_q,
                                         TextMode::menu, true);
            override_atlas.layout_glyphs(rd::ui::UiFontId::lft_blue_lite, 15, 0, 0, 0, "A", blue_q,
                                         TextMode::menu, true);
            require(!red_q.empty() && !blue_q.empty() &&
                        (red_q[0].u0 != blue_q[0].u0 || red_q[0].v0 != blue_q[0].v0),
                    "Overriding red_lite must not alias blue_lite bevel cells");
            override_atlas.sync_gpu();

            // Also override blue_lite separately with magenta, then toggle overrides off.
            require(override_atlas.set_beveled_font_override(rd::ui::UiFontId::lft_blue_lite,
                                                             ttf_bytes, &magenta),
                    "set_beveled_font_override(blue_lite) failed");
            override_atlas.set_font_overrides_enabled(false);
            red_q.clear();
            blue_q.clear();
            override_atlas.layout_glyphs(rd::ui::UiFontId::lft_red_lite, 15, 0, 0, 0, "A", red_q,
                                         TextMode::menu, true);
            override_atlas.layout_glyphs(rd::ui::UiFontId::lft_blue_lite, 15, 0, 0, 0, "A", blue_q,
                                         TextMode::menu, true);
            require(!red_q.empty() && !blue_q.empty() && red_q[0].u0 == blue_q[0].u0 &&
                        red_q[0].v0 == blue_q[0].v0,
                    "Disabling font overrides must restore shared default red/blue bevel cells");
            override_atlas.sync_gpu();
            assert_gl_hygiene(gl, "UiFontAtlas font overrides");

            // Atomic batch replace: mixed valid + corrupt must fail and keep prior valid overrides.
            override_atlas.set_font_overrides_enabled(true);
            std::array<rd::ui::UiFontAtlas::FontSlotOverride,
                       static_cast<std::size_t>(rd::ui::LftFontSlot::count)>
                bad_batch{};
            bad_batch[0] = {ttf_bytes, magenta};
            bad_batch[1] = {corrupt, std::nullopt};
            std::string batch_err;
            require(!override_atlas.replace_beveled_font_overrides(bad_batch, &batch_err) &&
                        !batch_err.empty() && override_atlas.has_font_overrides(),
                    "Failed batch font replace must preserve existing overrides");
            // Clean batch replace to empty clears all overrides cleanly.
            std::array<rd::ui::UiFontAtlas::FontSlotOverride,
                       static_cast<std::size_t>(rd::ui::LftFontSlot::count)>
                empty_batch{};
            require(override_atlas.replace_beveled_font_overrides(empty_batch, &batch_err) &&
                        !override_atlas.has_font_overrides(),
                    "Empty batch font replace must clear all overrides");

            // Phase 4: In-race HUD font overrides (slots 0=pos, 1=speed, 2=yellow).
            const rd::u64 gen0 = override_atlas.font_override_generation();
            require(override_atlas.set_hud_font_override(1, ttf_bytes, &cyan) &&
                        override_atlas.has_hud_font_override(1) &&
                        !override_atlas.has_hud_font_override(0) &&
                        override_atlas.font_override_generation() > gen0,
                    "set_hud_font_override(speed) failed");
            std::vector<rd::u8> hud_rgba;
            rd::i32 hud_w = 0, hud_h = 0;
            require(override_atlas.render_hud_text_rgba(1, "128", 48, 16, 2, hud_rgba, hud_w,
                                                        hud_h) &&
                        hud_w == 96 && hud_h == 32 &&
                        hud_rgba.size() == static_cast<std::size_t>(hud_w) * hud_h * 4u,
                    "render_hud_text_rgba(speed) failed");
            std::size_t hud_cyan = 0;
            for (std::size_t i = 0; i + 3 < hud_rgba.size(); i += 4) {
                if (hud_rgba[i] < 80 && hud_rgba[i + 1] > 150 && hud_rgba[i + 2] > 180 &&
                    hud_rgba[i + 3] > 128) {
                    ++hud_cyan;
                }
            }
            require(hud_cyan > 100, "render_hud_text_rgba(speed) missing cyan pixels");
            override_atlas.set_font_overrides_enabled(false);
            require(!override_atlas.has_hud_font_override(1) &&
                        !override_atlas.render_hud_text_rgba(1, "128", 48, 16, 2, hud_rgba, hud_w,
                                                             hud_h),
                    "Disabling font overrides must suppress HUD font rendering");
            override_atlas.set_font_overrides_enabled(true);
            require(override_atlas.set_hud_font_override(1, {}) &&
                        !override_atlas.has_hud_font_override(1),
                    "Clearing HUD font override failed");
            override_atlas.shutdown();

            // Verify beveled font glyph exporter (lite/dark/grey + ASCII + accents).
            rd::ui::BeveledFontExport exp{};
            std::string exp_err;
            require(rd::ui::export_beveled_font_glyphs(assets.lft_font(rd::ui::UiFontId::lft_red_lite),
                                                       bold_path, 6, exp, &exp_err),
                    "export_beveled_font_glyphs failed: " + exp_err);
            require(exp.styles.size() == 3 && exp.styles[0].name == "lite" &&
                        exp.cell_height == 90 && exp.styles[0].glyphs.size() >= 90,
                    "Unexpected beveled font export metadata");
            bool found_a = false, found_aring = false;
            for (const auto& g : exp.styles[0].glyphs) {
                if (g.codepoint == 'A') {
                    found_a = true;
                    bool has_gold = false, has_dark = false;
                    for (std::size_t i = 0; i < g.rgba.size(); i += 4) {
                        if (g.rgba[i + 3] > 200 && g.rgba[i] > 200 && g.rgba[i + 1] > 180 &&
                            g.rgba[i + 2] < 80) {
                            has_gold = true;
                        }
                        if (g.rgba[i + 3] > 200 && g.rgba[i] < 20 && g.rgba[i + 1] < 20 &&
                            g.rgba[i + 2] < 20) {
                            has_dark = true;
                        }
                    }
                    require(has_gold && has_dark,
                            "Exported 'A' glyph missing gold bevel or black outline");
                }
                if (g.codepoint == 0x00C5) found_aring = true; // Å
            }
            require(found_a && found_aring, "Exported font missing 'A' or accented 'Å'");

            // UTF-8 multi-byte string measurement in TextMode::ui iterates codepoints, not raw bytes.
            const auto w_utf8 = override_atlas.measure_text(
                rd::ui::UiFontId::ui_sans, 18, 0, 0, "\xC3\x85\xC3\x85", rd::ui::TextMode::ui);
            const auto w_ascii = override_atlas.measure_text(
                rd::ui::UiFontId::ui_sans, 18, 0, 0, "AA", rd::ui::TextMode::ui);
            const auto w_4ascii = override_atlas.measure_text(
                rd::ui::UiFontId::ui_sans, 18, 0, 0, "AAAA", rd::ui::TextMode::ui);
            require(w_utf8.width > 0.0f && w_utf8.width < w_4ascii.width * 0.85f &&
                        std::abs(w_utf8.width - w_ascii.width) < w_ascii.width * 0.35f,
                    "UTF-8 TextMode::ui measurement must decode codepoints rather than bytes");
        }
    }

    core_fonts.shutdown(core_sprites);
    core_sprites.shutdown();
    std::cout << "  [OK] UiFontAtlas verified (.LFT parity=" << core_w
              << "px, FreeType2 fallback, Clay integration, 8x8 backup, overrides & export)\n";
}

void assert_clay_gl_hygiene(const rd::ui::GlApi& gl, const char* label) {
    assert_gl_hygiene(gl, label);
    GLint vao = -1;
    gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    require(vao == 0, std::string(label) + ": GL_VERTEX_ARRAY_BINDING must be 0 on exit");
}

void run_clay_gl_renderer_tests(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline,
                                rd::headless::PosixCaseInsensitiveVfs* vfs,
                                const rd::ui::MenuAssetBundle* assets) {
    rd::ui::ClayGlRenderer renderer;
    std::string err;
    require(renderer.init(gl, &err), "ClayGlRenderer::init failed: " + err);

    rd::ui::UiFontAtlas font_atlas;
    require(font_atlas.init_cpu(assets), "UiFontAtlas::init_cpu failed");
    require(font_atlas.init_gl(gl, &err), "UiFontAtlas::init_gl failed: " + err);

    rd::ui::ClayContext clay;
    require(clay.init(1280.0f, 720.0f), "ClayContext::init failed");
    clay.set_measure_text_fn(&rd::ui::UiFontAtlas::clay_measure_text, &font_atlas);

    // Create a tiny 4x4 green test texture for CLAY_RENDER_COMMAND_TYPE_IMAGE
    GLuint img_tex = 0;
    gl.GenTextures(1, &img_tex);
    std::array<rd::u8, 4 * 4 * 4> green_px{};
    for (std::size_t i = 0; i < 16; ++i) {
        green_px[i * 4 + 1] = 220u;
        green_px[i * 4 + 3] = 255u;
    }
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, img_tex);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, green_px.data());

    auto build_demo = [&](float lw, float lh, bool has_assets) -> Clay_RenderCommandArray {
        clay.set_dimensions(lw, lh);
        clay.begin_layout();
        {
            Clay_ElementDeclaration root{};
            root.id = clay.hash_id("GlDemoRoot");
            root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
            root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
            root.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_TOP};
            root.layout.padding = rd::ui::padding_all(18);
            root.layout.childGap = 12;
            rd::ui::ClayElementScope scope(root);

            rd::ui::ignition_header(
                clay, {"RACING DYNAMITE", "ClayGlRenderer Test", true, has_assets, 1.0f});

            const std::array<rd::i32, 3> widths = {140, 150, 110};
            rd::ui::ignition_band_group(
                clay, {clay.hash_id("Bands"), widths, 1, 2.0f, 3}, [&] {
                    rd::ui::ignition_band_button(
                        clay, {clay.hash_id("b0"), "PLAY ORIGINAL", {}, false, true, false, true, 38.0f, 18});
                    rd::ui::ignition_band_button(
                        clay, {clay.hash_id("b1"), "PLAY ENHANCED", {}, true, true, false, true, 38.0f, 18});
                    rd::ui::ignition_band_button(
                        clay, {clay.hash_id("b2"), "EXIT", {}, false, true, false, true, 38.0f, 18});
                });

            rd::ui::IgnitionCardDesc card{};
            card.id = clay.hash_id("InfoCard");
            card.sizing = {rd::ui::sizing_fixed(420.0f), rd::ui::sizing_fit()};
            card.accent_left_bar = true;
            rd::ui::ignition_card(clay, card, [&] {
                rd::ui::ignition_progress_bar(
                    clay, {clay.hash_id("Prog"), 0.72f, false, 0.0f, "Extracting...", true, 20.0f, 13});
                auto* ref = clay.alloc_frame<rd::ui::UiImageRef>();
                ref->gl_texture = img_tex;
                Clay_ElementDeclaration img{};
                img.layout.sizing = {rd::ui::sizing_fixed(32.0f), rd::ui::sizing_fixed(32.0f)};
                img.image.imageData = ref;
                rd::ui::ClayElementScope img_scope(img);
            });

            rd::ui::ignition_toast(clay, {"Enhanced Graphics", false, 1.0f, 12.0f, 15});
            const std::array<rd::ui::IgnitionHintItem, 2> hints = {{
                {"[F1]", "Original GFX", true},
                {"[F2]", "Settings", false},
            }};
            rd::ui::ignition_hint_stack(clay, {hints, 14.0f, 12.0f, 13});
            rd::ui::ignition_corners(clay, {0, 3});
        }
        return clay.end_layout();
    };

    // 1. Scissor clipping containment test on clean black target
    {
        OffscreenTarget clip_target;
        require(clip_target.create(gl, 640, 480), "OffscreenTarget clip failed");
        gl.BindFramebuffer(GL_FRAMEBUFFER, clip_target.fbo);
        gl.Viewport(0, 0, 640, 480);
        gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl.Clear(GL_COLOR_BUFFER_BIT);
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

        clay.set_dimensions(640.0f, 480.0f);
        clay.begin_layout();
        {
            Clay_ElementDeclaration clip_box{};
            clip_box.id = clay.hash_id("ClipBox");
            clip_box.layout.sizing = {rd::ui::sizing_fixed(120.0f), rd::ui::sizing_fixed(120.0f)};
            clip_box.clip.horizontal = true;
            clip_box.clip.vertical = true;
            rd::ui::ClayElementScope cs(clip_box);

            Clay_ElementDeclaration big{};
            big.layout.sizing = {rd::ui::sizing_fixed(400.0f), rd::ui::sizing_fixed(400.0f)};
            big.backgroundColor = Clay_Color{255.0f, 0.0f, 0.0f, 255.0f};
            rd::ui::ClayElementScope bs(big);
        }
        Clay_RenderCommandArray clip_cmds = clay.end_layout();
        while (gl.GetError() != GL_NO_ERROR) {}
        renderer.render_rgba_pass(clip_cmds, font_atlas, nullptr, 640.0f, 480.0f, 640, 480, false,
                                  clip_target.fbo);
        assert_clay_gl_hygiene(gl, "ClayGlRenderer scissor clip");

        std::vector<rd::u8> px;
        clip_target.read_rgba(px);
        // glReadPixels is bottom-up: Clay top-left [0..120, 0..120] maps to rows [360..480].
        require(has_non_black(px, 640, 370, 470, 10, 100),
                "Inside scissor clip region must be rendered");
        require(!has_non_black(px, 640, 370, 470, 140, 400),
                "Outside scissor clip region (right) must stay pure black");
        require(!has_non_black(px, 640, 10, 340, 10, 400),
                "Outside scissor clip region (bottom) must stay pure black");
    }

    // 2. RGBA-only overlay pass without retail assets (pre-asset Launcher fallback)
    {
        OffscreenTarget target;
        require(target.create(gl, 1280, 720), "OffscreenTarget 1280x720 failed");
        gl.BindFramebuffer(GL_FRAMEBUFFER, target.fbo);
        gl.Viewport(0, 0, 1280, 720);
        gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl.Clear(GL_COLOR_BUFFER_BIT);
        gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

        Clay_RenderCommandArray cmds = build_demo(1280.0f, 720.0f, false);
        while (gl.GetError() != GL_NO_ERROR) {}
        renderer.render_rgba_pass(cmds, font_atlas, nullptr, 1280.0f, 720.0f, 1280, 720, false,
                                  target.fbo);
        assert_clay_gl_hygiene(gl, "ClayGlRenderer pre-asset RGBA pass");
        std::vector<rd::u8> px;
        target.read_rgba(px);
        require(count_distinct_colors(px, 1280, 720, 0, 0, 1280, 720) > 15,
                "Pre-asset RGBA pass expected >15 distinct colors");
    }

    // 3. Full two-tier pass (HdMenuBackdrop + Pass 1 indexed chrome + resolve + Pass 2 RGBA)
    //    at 1280x720 (dpi 1.0) and HiDPI layout=960x540 / fb=1920x1080 (dpi 2.0)
    if (vfs && assets && assets->loaded()) {
        rd::ui::HdMenuBackdrop backdrop;
        require(backdrop.init_gl(gl, &err), err);
        require(backdrop.load_assets(*vfs, &err), err);
        rd::ui::MenuBandCompositor band_comp;
        require(band_comp.init(pipeline), "MenuBandCompositor::init failed");

        struct Case {
            const char* name;
            float lw, lh;
            int fbw, fbh;
            float dpi;
        };
        const std::array<Case, 2> cases = {{
            {"1280x720 (1x)", 1280.0f, 720.0f, 1280, 720, 1.0f},
            {"1920x1080 HiDPI (2x)", 960.0f, 540.0f, 1920, 1080, 2.0f},
        }};
        for (const auto& c : cases) {
            OffscreenTarget target;
            require(target.create(gl, c.fbw, c.fbh), c.name);
            font_atlas.set_dpi_scale(c.dpi);
            Clay_RenderCommandArray cmds = build_demo(c.lw, c.lh, true);

            while (gl.GetError() != GL_NO_ERROR) {}
            require(backdrop.render_indexed(pipeline, c.fbw, c.fbh, rd::ui::BackdropAspect::cover),
                    "backdrop render_indexed failed");
            const bool idx_done = renderer.render_indexed_pass(
                cmds, pipeline, band_comp, *assets, c.lw, c.lh, c.fbw, c.fbh);
            require(idx_done, "render_indexed_pass must return true");
            backdrop.resolve_backdrop(pipeline, c.fbw, c.fbh, rd::ui::BackdropAspect::cover,
                                      target.fbo);
            renderer.render_rgba_pass(cmds, font_atlas, assets, c.lw, c.lh, c.fbw, c.fbh, idx_done,
                                      target.fbo);
            assert_clay_gl_hygiene(gl, c.name);

            std::vector<rd::u8> px;
            target.read_rgba(px);
            require(count_distinct_colors(px, c.fbw, c.fbh, 0, 0, c.fbw, c.fbh) > 30,
                    std::string(c.name) + " expected >30 distinct colors");
        }

        // Also test RGBA-only overlay pass WITH retail assets (e.g. Enhanced Settings over paused race)
        {
            OffscreenTarget ov_target;
            require(ov_target.create(gl, 1280, 720), "Overlay target failed");
            font_atlas.set_dpi_scale(1.0f);
            Clay_RenderCommandArray cmds = build_demo(1280.0f, 720.0f, true);
            while (gl.GetError() != GL_NO_ERROR) {}
            renderer.render_rgba_pass(cmds, font_atlas, assets, 1280.0f, 720.0f, 1280, 720, false,
                                      ov_target.fbo);
            assert_clay_gl_hygiene(gl, "ClayGlRenderer retail RGBA overlay");
        }

        band_comp.shutdown(pipeline);
        backdrop.shutdown_gl();
    }

    gl.DeleteTextures(1, &img_tex);
    clay.shutdown();
    font_atlas.shutdown();
    renderer.shutdown();
    std::cout << "  [OK] ClayGlRenderer verified (two-tier indexed+RGBA, HiDPI 2x, scissor clip, RGBA overlay, GL hygiene)\n";
}

void run_horizontal_wipe_tests(const rd::ui::GlApi& gl) {
    rd::ui::GlHorizontalWipe wipe;
    std::string err;
    require(wipe.init(gl, &err), "GlHorizontalWipe::init failed: " + err);

    constexpr int kW = 640;
    constexpr int kH = 360;
    OffscreenTarget target;
    require(target.create(gl, kW, kH), "OffscreenTarget for wipe failed");

    auto make_solid_tex = [&](rd::u8 r, rd::u8 g, rd::u8 b) -> GLuint {
        std::vector<rd::u8> px(static_cast<std::size_t>(kW) * kH * 4u);
        for (std::size_t i = 0; i < px.size(); i += 4) {
            px[i + 0] = r;
            px[i + 1] = g;
            px[i + 2] = b;
            px[i + 3] = 255u;
        }
        GLuint tex = 0;
        gl.GenTextures(1, &tex);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.BindTexture(GL_TEXTURE_2D, tex);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kW, kH, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl.BindTexture(GL_TEXTURE_2D, 0);
        return tex;
    };

    const GLuint from_tex = make_solid_tex(20, 40, 220); // blue (old)
    const GLuint to_tex = make_solid_tex(30, 210, 60);   // green (new)

    while (gl.GetError() != GL_NO_ERROR) {}
    wipe.draw_cross_wipe(kW, kH, from_tex, to_tex, 0.5f, target.fbo);
    assert_clay_gl_hygiene(gl, "GlHorizontalWipe::draw_cross_wipe");

    std::vector<rd::u8> px;
    target.read_rgba(px);
    const std::size_t left_off = (static_cast<std::size_t>(kH / 2) * kW + 40) * 4u;
    const std::size_t right_off = (static_cast<std::size_t>(kH / 2) * kW + (kW - 40)) * 4u;
    require(px[left_off + 1] > 180 && px[left_off + 2] < 90,
            "Cross-wipe left side must show new green to_tex");
    require(px[right_off + 2] > 180 && px[right_off + 1] < 90,
            "Cross-wipe right side must show old blue from_tex");

    // Pixelated classic cross-wipe
    while (gl.GetError() != GL_NO_ERROR) {}
    wipe.draw_cross_wipe(kW, kH, from_tex, to_tex, 0.5f, target.fbo, true);
    assert_clay_gl_hygiene(gl, "GlHorizontalWipe::draw_cross_wipe pixelated");
    target.read_rgba(px);
    require(px[left_off + 1] > 180 && px[left_off + 2] < 90,
            "Pixelated cross-wipe left side must show new green to_tex");
    require(px[right_off + 2] > 180 && px[right_off + 1] < 90,
            "Pixelated cross-wipe right side must show old blue from_tex");

    // Curtain wipe (reveal=true and reveal=false)
    while (gl.GetError() != GL_NO_ERROR) {}
    wipe.draw_curtain_wipe(kW, kH, 0.5f, true, target.fbo);
    assert_clay_gl_hygiene(gl, "GlHorizontalWipe::draw_curtain_wipe reveal=true");
    wipe.draw_curtain_wipe(kW, kH, 0.5f, false, target.fbo);
    assert_clay_gl_hygiene(gl, "GlHorizontalWipe::draw_curtain_wipe reveal=false");

    gl.DeleteTextures(1, &from_tex);
    gl.DeleteTextures(1, &to_tex);
    wipe.shutdown();
    std::cout << "  [OK] GlHorizontalWipe verified (cross-wipe left=new/right=old + curtain reveal/close + GL hygiene)\n";
}

void run_ui_host_smoke_test() {
    rd::ui::UiHost host;
    rd::ui::UiHostConfig cfg{};
    cfg.title = "rd_ui_host_smoke";
    cfg.width = 960;
    cfg.height = 540;
    cfg.hidden = true;
    cfg.vsync = false;
    std::string err;
    require(host.open(cfg, &err), "UiHost::open failed: " + err);
    require(host.is_open() && host.window() != nullptr && host.gl_context() != nullptr,
            "UiHost must report open with valid window & GL context");

    std::error_code ec;
    if (std::filesystem::is_directory("build/port-assets/data", ec)) {
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
        require(host.load_menu_assets(vfs, &err), "UiHost::load_menu_assets failed: " + err);
    }

    rd::ui::UiInputFrame in{};
    for (int f = 0; f < 2; ++f) {
        host.poll_input(in, 1.0f / 60.0f);
        host.backdrop().advance(1.0 / 60.0);
        host.begin_ui_frame(in);
        host.clay().begin_layout();
        {
            Clay_ElementDeclaration root{};
            root.id = host.clay().hash_id("HostSmokeRoot");
            root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
            root.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
            rd::ui::ClayElementScope scope(root);
            rd::ui::ignition_header(host.clay(), {"RACING DYNAMITE", "UiHost Smoke", true,
                                                  host.assets().loaded(), 1.0f});
        }
        Clay_RenderCommandArray cmds = host.clay().end_layout();
        require(host.clay().error_count() == 0, "UiHost Clay error: " + host.clay().last_error());
        host.render_menu_frame(cmds, rd::ui::BackdropAspect::cover, 0.0f);
        assert_clay_gl_hygiene(host.gl(), "UiHost::render_menu_frame");
        host.swap_buffers();
    }

    host.close();
    require(!host.is_open(), "UiHost must report closed after close()");
    std::cout << "  [OK] UiHost hidden-window lifecycle verified (open -> assets -> 2 frames -> close)\n";
}

void run_ignition_menu_renderer_tests(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline,
                                      rd::headless::PosixCaseInsensitiveVfs* vfs,
                                      const rd::ui::MenuAssetBundle* assets) {
    using namespace rd::ui;

    HdMenuBackdrop backdrop;
    MenuBandCompositor bands;
    UiFontAtlas fonts;
    IgnitionMenuRenderer renderer;
    std::string err;

    require(backdrop.init_gl(gl, &err), "HdMenuBackdrop init_gl failed: " + err);
    require(bands.init(pipeline), "MenuBandCompositor init failed");
    require(fonts.init_cpu(assets), "UiFontAtlas init_cpu failed");
    require(fonts.init_gl(gl, &err), "UiFontAtlas init_gl failed: " + err);
    require(renderer.init(gl, &err), "IgnitionMenuRenderer init failed: " + err);
    if (vfs && assets) {
        require(backdrop.load_assets(*vfs, &err), "HdMenuBackdrop load_assets failed: " + err);
    }

    if (fonts.has_beveled_fonts()) {
        // At 6x, find the straight interiors of H without assuming a particular bold face.
        OffscreenTarget target;
        require(target.create(gl, 360, 96), "Failed to create HD lettering target");
        target.clear(0);
        renderer.set_font_atlas(fonts);
        const MenuText letters[] = {{0, 0, UiFontId::lft_red_lite, "H"},
                                    {20, 0, UiFontId::lft_red_dark, "H"},
                                    {40, 0, UiFontId::lft_red_grey, "H"}};
        renderer.render_text({.fb_w = 360, .fb_h = 96, .target_fbo = target.fbo,
                              .canvas = {0, 0, 360, 96}, .width = 60, .height = 16}, letters);
        assert_gl_hygiene(gl, "HD lettering");
        std::vector<rd::u8> rgba;
        target.read_rgba(rgba);
        auto flat_stem = [&](int x0, int r, int g, int b) {
            int columns = 0;
            for (int x = x0; x < x0 + 120; ++x) {
                const auto [r0, g0, b0] = pixel_at(rgba, 360, 96, x, 18);
                if (std::max({std::abs(r0 - r), std::abs(g0 - g), std::abs(b0 - b)}) > 10) continue;
                int y = 19;
                for (; y < 66; ++y) {
                    const auto [rr, gg, bb] = pixel_at(rgba, 360, 96, x, y);
                    if (std::max({std::abs(rr - r0), std::abs(gg - g0), std::abs(bb - b0)}) > 2) break;
                }
                if (y == 66) ++columns;
            }
            return columns >= 3;
        };
        require(flat_stem(0, 255, 241, 0), "Focused letters need a solid bright yellow face");
        require(flat_stem(120, 220, 183, 0), "Inactive letters need a solid darker yellow face");
        require(flat_stem(240, 138, 138, 142), "Disabled letters must stay gray");

        // MINI has unusually wide M/V cells. Compare their visible ink to H at 11x.
        const auto mini = UiFontId::lft_mini;
        const MenuText caps[] = {{0, 0, mini, "H"}, {8, 0, mini, "I"},
                                 {16, 0, mini, "M"}, {24, 0, mini, "V"}};
        target.clear(0);
        renderer.render_text({.fb_w = 360, .fb_h = 96, .target_fbo = target.fbo,
                              .canvas = {0, 0, 352, 88}, .width = 32, .height = 8}, caps);
        assert_gl_hygiene(gl, "MINI capitals");
        target.read_rgba(rgba);
        int widths[4]{}, h_stems = 0, i_stem = 0;
        for (int i = 0; i < 4; ++i) {
            int left = 88, right = -1;
            for (int y = 0; y < 88; ++y) {
                for (int x = 0; x < 88; ++x) {
                    const auto rgb = pixel_at(rgba, 360, 96, i * 88 + x, y);
                    if (rgb[0] < 120 || rgb[1] < 80) continue;
                    left = std::min(left, x);
                    right = std::max(right, x);
                    if (i == 0 && y == 36) ++h_stems; // Above the crossbar.
                    if (i == 1 && y == 49) ++i_stem;  // Between the serifs.
                }
            }
            require(right > left, "Missing MINI capital");
            widths[i] = right - left + 1;
        }
        require(std::max(widths[2], widths[3]) <= 1.45f * widths[0], "MINI M or V is too wide");
        require(h_stems > 0 && std::abs(2 * i_stem - h_stems) <= h_stems / 3,
                "MINI I stem differs from H");
    }

    if (assets) {
        // Use the same MINI.LFT text in all three positions to isolate the help scale.
        constexpr int scale = 4, w = 480 * scale, h = 360 * scale;
        OffscreenTarget target;
        require(target.create(gl, w, h), "Failed to create menu help target");
        MenuPage page;
        page.id = "help";
        page.custom_base_y = 140;
        page.items.resize(1);
        page.items[0].label = "DISPLAY";
        page.title = page.footer_hint = page.items[0].tooltip = "HELP WITH MENU SETTINGS";
        IgnitionMenuController menu;
        std::vector<rd::u8> rgba;
        auto draw = [&](bool hd) {
            menu.set_pages({page}, page.id);
            target.clear(0);
            IgnitionMenuRenderOptions opts{};
            opts.show_logo = opts.show_corners = false;
            opts.procedural_chrome = true;
            opts.hd_fonts = hd;
            opts.target_fbo = target.fbo;
            require(renderer.render_overlay(fonts, assets, menu, w, h, opts), "Menu help render failed");
            assert_gl_hygiene(gl, "Menu help");
            target.read_rgba(rgba);
            return renderer.hit_rects().at(0).full_rect;
        };
        auto ink = [&](int top, int bottom) {
            int left = w, right = -1, first = h, last = -1;
            for (int y = top * scale; y < bottom * scale; ++y) {
                for (int x = 0; x < w; ++x) {
                    const auto [r, g, b] = pixel_at(rgba, w, h, x, y);
                    if (r < 120 || g < 80 || r < b + 60) continue;
                    left = std::min(left, x);
                    right = std::max(right, x);
                    first = std::min(first, y);
                    last = std::max(last, y);
                }
            }
            require(right > left && std::abs(left + right - w) <= 3 * scale,
                    "Menu help missing or off center");
            return PixelRect{left, first, right - left + 1, last - first + 1};
        };
        PixelRect bitmap_hit{};
        const float advance = fonts.measure_text(UiFontId::lft_mini, 8, 0, 0, page.title).width;
        for (bool hd : {false, true}) {
            const auto hit = draw(hd);
            if (!hd) bitmap_hit = hit;
            require(hit.x == bitmap_hit.x && hit.y == bitmap_hit.y &&
                        hit.w == bitmap_hit.w && hit.h == bitmap_hit.h, "Help changed the row hit target");
            const bool enlarged = hd && fonts.has_beveled_fonts();
            const auto title = ink(110, 130);
            require(std::abs(title.w - advance * scale * (enlarged ? 0.92f : 1.0f)) < 5 * scale,
                    "Larger help text changed the ordinary title size");
            for (const auto help : {ink(290, 330), ink(335, 360)}) {
                const float ratio = enlarged ? 1.04f / 0.92f : 1.0f;
                // The fitted line includes the final advance and rounds to whole logical pixels.
                require(std::abs(help.w - title.w * ratio) <= 2.5f * scale &&
                            (!enlarged || help.h > title.h), "Incorrect tooltip or footer size");
            }
        }
        if (fonts.has_beveled_fonts()) {
            page.items[0].tooltip = page.footer_hint = std::string(80, 'H');
            page.items.push_back(page.items.front());
            page.max_visible_rows = 1; // Include the automatic page number in the footer.
            draw(true);
            require(ink(285, 330).w <= 396 * scale && ink(335, 360).w <= 444 * scale,
                    "Long HD tooltip or paginated footer exceeded its width limit");
        }
    }

    if (assets) {
        // Swedish Ä and ASCII B have different widths in RED_LITE.LFT.
        MenuPage swedish{};
        swedish.id = "swedish";
        swedish.retail_font_bytes = true;
        swedish.items.resize(1);
        swedish.items[0].label = "INSTbLLNINGAR";
        IgnitionMenuController menu;
        menu.set_pages({swedish}, swedish.id);
        renderer.ensure_layout(fonts, assets, menu, 480, 360, {});
        require(renderer.hit_rects().size() == 1, "Swedish menu layout missing");
        const auto* font = assets->lft_font(UiFontId::lft_red_lite);
        require(font != nullptr, "missing RED_LITE font");
        int width = 30; // hit padding is 14 pixels on the left and 16 on the right
        for (const char ch : swedish.items[0].label) width += font->glyphs[ch - 32].width + 1;
        require(renderer.hit_rects()[0].label_rect.w == width,
                "retail menu layout replaced Ä with B");
    }

    // Build single-column page and two-column page with slider & edit cursor
    MenuPage single{};
    single.id = "main";
    single.title = "MAIN MENU";
    single.footer_hint = "UP/DN: MOVE  ENTER: SELECT";
    single.two_column = false;
    {
        MenuItem i0{}; i0.id = "orig"; i0.label = "PLAY ORIGINAL"; i0.kind = MenuItemKind::action;
        MenuItem i1{}; i1.id = "enh";  i1.label = "PLAY ENHANCED"; i1.kind = MenuItemKind::action;
        MenuItem i2{}; i2.id = "exit"; i2.label = "EXIT";          i2.kind = MenuItemKind::action;
        single.items = {i0, i1, i2};
    }

    MenuPage twocol{};
    twocol.id = "opts";
    twocol.title = "OPTIONS";
    twocol.two_column = true;
    {
        MenuItem i0{}; i0.id = "mode"; i0.label = "DISPLAY"; i0.kind = MenuItemKind::cycler;
        i0.options = {"WINDOWED", "FULLSCREEN"};
        MenuItem i1{}; i1.id = "vol";  i1.label = "VOLUME";  i1.kind = MenuItemKind::slider;
        i1.int_min = 0; i1.int_max = 100; i1.int_value = 60; i1.int_step = 10; i1.slider_suffix = "%";
        MenuItem i2{}; i2.id = "ip";   i2.label = "HOST IP"; i2.kind = MenuItemKind::text_field;
        i2.text_value = "127.0.0.1"; i2.ipv4_filter = true;
        MenuItem i3{}; i3.id = "rst";  i3.label = "RESET";   i3.kind = MenuItemKind::confirm_action;
        i3.confirm_prompt = "RESET ALL?";
        twocol.items = {i0, i1, i2, i3};
    }

    MenuPage widecol{};
    widecol.id = "perf";
    widecol.title = "PERFORMANCE";
    widecol.two_column = true;
    {
        MenuItem i0{}; i0.id = "fps"; i0.label = "FPS LIMIT"; i0.kind = MenuItemKind::cycler;
        i0.options = {"36", "60", "MATCH DISPLAY", "UNLIMITED"}; i0.selected_option = 2;
        MenuItem i1{}; i1.id = "vs"; i1.label = "VSYNC"; i1.kind = MenuItemKind::cycler;
        i1.options = {"OFF", "ON", "ADAPTIVE"}; i1.selected_option = 2;
        MenuItem i2{}; i2.id = "interp"; i2.label = "INTERPOLATION"; i2.kind = MenuItemKind::toggle;
        i2.bool_value = true;
        MenuItem i3{}; i3.id = "perf"; i3.label = "PERF OVERLAY"; i3.kind = MenuItemKind::toggle;
        i3.bool_value = true;
        MenuItem i4{}; i4.id = "back"; i4.label = "BACK"; i4.kind = MenuItemKind::action;
        widecol.items = {i0, i1, i2, i3, i4};
    }

    IgnitionMenuController menu;
    menu.set_pages({single, twocol, widecol}, "main");

    const std::array<std::pair<int, int>, 4> sizes = {{
        {1280, 720},
        {1920, 1080},
        {3840, 2160},
        {800, 600},
    }};

    for (const auto& [w, h] : sizes) {
        OffscreenTarget target;
        require(target.create(gl, w, h), "Failed to create offscreen target");

        IgnitionMenuRenderOptions opts{};
        opts.show_logo = true;
        opts.show_corners = true;
        opts.notice_text = "NOTICE BANNER";
        opts.footer_override = "MINI.LFT FOOTER";
        opts.target_fbo = target.fbo;

        // 1) Single-column render_screen
        menu.set_pages({single, twocol, widecol}, "main");
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, menu, w, h, opts),
                "render_screen (single) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(single)");
        require(renderer.hit_rects().size() >= 2u, "single-column must emit hit_rects");
        for (std::size_t ri = 1; ri < renderer.hit_rects().size(); ++ri) {
            require(renderer.hit_rects()[ri].label_rect.x == renderer.hit_rects()[0].label_rect.x,
                    "single-column rows must be left-aligned to the same x");
        }

        std::vector<std::uint8_t> rgba;
        target.read_rgba(rgba);
        require(has_non_black(rgba, w, 0, h, 0, w), "render_screen(single) produced blank frame");

        // 2) Two-column render_screen with edit cursor on HOST IP
        menu.push_page("opts");
        menu.select_index(2);
        menu.handle_command(MenuCommand::confirm); // start editing cursor
        require(menu.is_editing(), "expected editing state");
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, menu, w, h, opts),
                "render_screen (twocol editing) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(twocol)");

        // Hit-test left (label) and right (value) halves of row 0
        require(!renderer.hit_rects().empty(), "hit_rects must be populated");
        const auto& r0 = renderer.hit_rects()[0];
        const auto hl = renderer.hit_test(r0.label_rect.x + r0.label_rect.w * 0.5f,
                                          r0.label_rect.y + r0.label_rect.h * 0.5f);
        require(hl.item_index == 0 && hl.zone == MenuHitZone::label, "label hit_test mismatch");
        const auto hvl = renderer.hit_test(r0.value_left_half.x + r0.value_left_half.w * 0.5f,
                                           r0.value_left_half.y + r0.value_left_half.h * 0.5f);
        const auto hvr = renderer.hit_test(r0.value_right_half.x + r0.value_right_half.w * 0.5f,
                                           r0.value_right_half.y + r0.value_right_half.h * 0.5f);
        require(hvl.item_index == 0 && hvl.zone == MenuHitZone::value_left,
                "value_left hit_test mismatch");
        require(hvr.item_index == 0 && hvr.zone == MenuHitZone::value_right,
                "value_right hit_test mismatch");

        // 2b) Wide two-column page (PERFORMANCE): verify strict non-overlap & 4:3 bounds
        menu.handle_command(MenuCommand::back); // cancel edit
        menu.push_page("perf");
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, menu, w, h, opts),
                "render_screen (widecol perf) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(widecol)");
        const auto canvas = renderer.ui_canvas();
        require(!renderer.hit_rects().empty(), "widecol page must emit hit_rects");
        const int col_left_x = renderer.hit_rects()[0].label_rect.x;
        for (const auto& hr : renderer.hit_rects()) {
            require(hr.label_rect.x == col_left_x,
                    "all red label/action rows on a two-column page must be left-aligned");
            if (hr.value_rect.w <= 0) continue;
            require(hr.label_rect.x + hr.label_rect.w < hr.value_rect.x,
                    "Two-column label and value bands overlapped on widecol page");
            require(hr.label_rect.x >= canvas.x &&
                        hr.value_rect.x + hr.value_rect.w <= canvas.x + canvas.w,
                    "Two-column bands exceeded 4:3 safe area");
        }
        menu.pop_page();

        // 3) Confirm prompt overlay (paused_race_overlay = true)
        menu.select_index(3);
        menu.handle_command(MenuCommand::confirm); // enter confirm prompt
        require(menu.in_confirm_prompt(), "expected confirm prompt state");
        opts.paused_race_overlay = true;
        require(renderer.render_overlay(fonts, assets, menu, w, h, opts),
                "render_overlay (paused confirm) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_overlay(paused)");
    }

    if (assets) {
        constexpr int w = 1280, h = 720, scale = h / 360;
        OffscreenTarget target;
        require(target.create(gl, w, h), "Failed to create procedural menu target");
        std::vector<rd::u8> rgba;
        menu.set_pages({twocol}, "opts");
        IgnitionMenuRenderOptions opts{};
        opts.procedural_chrome = true;
        opts.target_fbo = target.fbo;
        // Remove all indexed content. Both the bands and the .LFT labels must survive.
        opts.after_captions_hook = [](GlIndexedPipeline& scene, const PixelRect&) {
            scene.clear_viewport(0, 0);
        };
        auto draw_screen = [&] {
            require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, menu, w, h,
                                           opts),
                    "Procedural menu screen failed");
            assert_chrome_gl_hygiene(gl, "Procedural menu screen");
            target.read_rgba(rgba);
        };
        auto check_body = [&] {
            const auto& label = renderer.hit_rects().at(0).label_rect;
            const auto& value = renderer.hit_rects().at(0).value_rect;
            const auto& bar = renderer.hit_rects().at(1).slider_bar_rect;
            const int mid = label.y + label.h / 2;
            const auto red = pixel_at(rgba, w, h, label.x + 8 * scale, mid);
            const auto blue = pixel_at(rgba, w, h, value.x + 8 * scale, mid);
            require(red[0] > red[2] + 80 && blue[2] > blue[0] + 80,
                    "Missing procedural label or value band");
            // At mid-height the fill is uniform. Only the DISPLAY glyphs add more colors.
            require(count_distinct_colors(rgba, w, h, label.x + 14 * scale, h - 1 - mid,
                                          label.x + label.w - 16 * scale, h - mid) > 3,
                    "Missing .LFT caption above the procedural band");
            // The opaque red fill baked into DISPLAY's D must reveal the glass beneath it.
            const auto& glyph = assets->lft_font(UiFontId::lft_red_lite)->glyphs['D' - 32];
            const auto fill = std::find(glyph.pixels.begin(), glyph.pixels.end(), 0xFD);
            require(fill != glyph.pixels.end(), "Missing retail glyph fill");
            const int pos = static_cast<int>(fill - glyph.pixels.begin());
            const int x = label.x + (14 + pos % glyph.width) * scale;
            const int y = label.y + (2 + pos / glyph.width) * scale;
            require(pixel_at(rgba, w, h, x, y) == pixel_at(rgba, w, h, label.x + 13 * scale, y),
                    "Retail glyph fill obscured the translucent band");
            const auto gold = pixel_at(rgba, w, h, bar.x + 5, bar.y + bar.h / 2);
            require(gold[0] > 180 && gold[1] > 120 && gold[2] < 80,
                    "Missing lit slider above the procedural band");
        };
        draw_screen();
        check_body();
        for (bool paused : {false, true}) {
            target.clear(1.0f);
            opts.paused_race_overlay = paused;
            require(renderer.render_overlay(fonts, assets, menu, w, h, opts),
                    "Procedural menu overlay failed");
            assert_chrome_gl_hygiene(gl, "Procedural menu overlay");
            target.read_rgba(rgba);
            check_body();
            require(pixel_at(rgba, w, h, 0, 0)[0] == (paused ? 255 : 0),
                    "Paused overlay must preserve corners and normal overlay must round them");
        }

        opts.paused_race_overlay = false;
        opts.after_captions_hook = {};
        opts.wave_active = true;
        opts.wave_progress = 0.0f;
        draw_screen();
        require(all_black(rgba), "Closed procedural menu iris leaked pixels");
        target.clear(1.0f);
        require(renderer.render_overlay(fonts, assets, menu, w, h, opts),
                "Procedural overlay with closed iris failed");
        assert_chrome_gl_hygiene(gl, "Closed procedural overlay iris");
        target.read_rgba(rgba);
        require(all_black(rgba), "Closed procedural overlay iris leaked pixels");
        opts.notice_text = "NOTICE BANNER";
        draw_screen();
        const auto body_bytes = static_cast<std::size_t>(w) * (h - 32 * scale) * 4u;
        require(all_black(std::span(rgba).first(body_bytes)) && !all_black(rgba),
                "Only the top notice should remain visible over a closed iris");

        opts.procedural_chrome = false;
        opts.hd_fonts = true;
        draw_screen();
        require(all_black(std::span(rgba).first(body_bytes)) && !all_black(rgba),
                "The bitmap iris must mask HD text and leave notices visible");

        // A horizontal scan through the clear area below the buttons crosses both
        // edges of the iris. Forcing HD text must leave every bitmap wave pixel there intact.
        opts.notice_text = {};
        opts.hd_fonts = false;
        opts.wave_progress = 25.0f;
        draw_screen();
        const auto before = rgba;
        opts.hd_fonts = true;
        draw_screen();
        const auto scan = static_cast<std::size_t>(h - 1 - 270 * scale) * w * 4;
        require(std::equal(before.begin() + scan, before.begin() + scan + w * 4,
                           rgba.begin() + scan), "HD text changed the indexed wave");
    }

    // 4) Tooltips (1-line and 2-line), top_banner, info_lines, 8-row page, and closed iris wave
    {
        MenuPage p_tip{};
        p_tip.id = "tips";
        p_tip.title = "GRAPHICS";
        p_tip.two_column = true;
        p_tip.max_visible_rows = 8;
        for (int i = 0; i < 8; ++i) {
            MenuItem it{};
            it.id = "k" + std::to_string(i);
            it.label = "KEY " + std::to_string(i);
            it.tooltip = (i == 0)
                             ? "SHORT TOOLTIP LINE"
                             : "THIS IS A LONGER TWO LINE TOOLTIP THAT WRAPS CLEANLY INSIDE THE IGNITION MENU CANVAS";
            it.kind = MenuItemKind::cycler;
            it.options = {"ON", "OFF"};
            p_tip.items.push_back(std::move(it));
        }

        MenuPage p_banner{};
        p_banner.id = "confirm_retail";
        p_banner.top_banner = "QUIT GAME?";
        {
            MenuItem yes{};
            yes.id = "yes";
            yes.label = "YES";
            yes.kind = MenuItemKind::action;
            MenuItem no{};
            no.id = "no";
            no.label = "NO";
            no.kind = MenuItemKind::action;
            p_banner.items = {std::move(yes), std::move(no)};
        }

        MenuPage p_info{};
        p_info.id = "info";
        p_info.info_lines = {"NETWORK SESSION", "WAITING FOR HOST", "PRESS ESC TO CANCEL"};
        p_info.footer_hint = "PRESS ANY KEY";

        IgnitionMenuController tmenu;
        tmenu.set_pages({std::move(p_tip), std::move(p_banner), std::move(p_info)}, "tips");

        IgnitionMenuRenderOptions opts{};
        opts.show_logo = true;
        opts.show_corners = (assets != nullptr);
        opts.backdrop_aspect = BackdropAspect::cover;

        // 1-line tooltip + 8 rows
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, tmenu, 1280, 720,
                                       opts),
                "render_screen (8 rows + 1-line tooltip) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(8row+tip1)");
        require(renderer.hit_rects().size() == 8u, "8-row page must emit 8 hit rects");

        // 2-line wrapped tooltip + overlay mode
        tmenu.select_index(1);
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, tmenu, 1280, 720,
                                       opts),
                "render_screen (8 rows + 2-line tooltip) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(8row+tip2)");
        opts.paused_race_overlay = true;
        require(renderer.render_overlay(fonts, assets, tmenu, 1280, 720, opts),
                "render_overlay (2-line tooltip) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_overlay(tip2)");
        opts.paused_race_overlay = false;

        // top_banner confirmation page
        tmenu.push_page("confirm_retail");
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, tmenu, 1280, 720,
                                       opts),
                "render_screen (top_banner) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(top_banner)");

        // info_lines page
        tmenu.push_page("info");
        require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, tmenu, 1280, 720,
                                       opts),
                "render_screen (info_lines) failed");
        assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(info_lines)");

        // Closed iris wave (wave_active = true, wave_progress = 0.0f) must black out screen
        if (assets) {
            opts.wave_active = true;
            opts.wave_progress = 0.0f;
            require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, tmenu, 1280,
                                           720, opts),
                    "render_screen (closed iris wave) failed");
            assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(closed_iris)");
            std::vector<rd::u8> px(1280u * 720u * 4u, 255u);
            gl.ReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            int non_black = 0;
            for (std::size_t i = 0; i < px.size(); i += 4) {
                if (px[i] > 4 || px[i + 1] > 4 || px[i + 2] > 4) ++non_black;
            }
            require(non_black == 0, "closed iris wave (wave_active=true, progress=0) leaked pixels");
        }

        // Phase 2 layout: table_rows, header_label/header_value, bottom_banner, custom_left_x, hooks
        {
            MenuPage p_tbl{};
            p_tbl.id = "records";
            p_tbl.two_column = true;
            p_tbl.custom_base_y = 96;
            p_tbl.table_base_y = 154;
            p_tbl.min_right_col_width = 130;
            {
                MenuItem trk{};
                trk.id = "trk";
                trk.label = "TRACK";
                trk.kind = MenuItemKind::cycler;
                trk.options = {"CANADA"};
                p_tbl.items.push_back(std::move(trk));
            }
            p_tbl.table_rows = {
                {{"1.", "BOB", "01:12:34"}},
                {{"2.", "AMY", "01:14:56"}},
                {{"3.", "SAM", "01:16:78"}},
                {{"4.", "MAX", "01:19:01"}},
                {{"5.", "ZED", "01:22:33"}},
            };

            MenuPage p_lobby{};
            p_lobby.id = "lobby";
            p_lobby.show_logo = false;
            p_lobby.top_banner = "LOBBY";
            p_lobby.header_label = "TRACK";
            p_lobby.header_value = "CANADA";
            p_lobby.bottom_banner = "WAITING FOR HOST";
            p_lobby.footer_hint = "ESC: LEAVE LOBBY";

            MenuPage p_left{};
            p_left.id = "tracks";
            p_left.custom_left_x = 42;
            p_left.custom_base_y = 122;
            p_left.max_visible_rows = 7;
            for (int i = 0; i < 7; ++i) {
                MenuItem it{};
                it.id = "t" + std::to_string(i);
                it.label = "TRACK " + std::to_string(i + 1);
                it.kind = MenuItemKind::action;
                p_left.items.push_back(std::move(it));
            }

            IgnitionMenuController p2menu;
            p2menu.set_pages({std::move(p_tbl), std::move(p_lobby), std::move(p_left)}, "records");

            int hook_order = 0;
            bool saw_before = false;
            bool saw_after = false;
            IgnitionMenuRenderOptions p2opts{};
            p2opts.show_logo = true;
            p2opts.show_corners = (assets != nullptr);
            p2opts.backdrop_aspect = BackdropAspect::cover;
            p2opts.before_bands_hook = [&](GlIndexedPipeline&, const PixelRect&) {
                require(hook_order == 0, "before_bands_hook must run first");
                hook_order = 1;
                saw_before = true;
            };
            p2opts.after_captions_hook = [&](GlIndexedPipeline&, const PixelRect&) {
                require(hook_order == 1, "after_captions_hook must run after before_bands_hook");
                hook_order = 2;
                saw_after = true;
            };
            require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, p2menu, 1280,
                                           720, p2opts),
                    "render_screen (table_rows) failed");
            assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(table_rows)");
            if (assets) {
                require(saw_before && saw_after, "Phase 2 hooks were not invoked in order");
            }

            p2menu.push_page("lobby");
            p2opts.show_logo = false;
            p2opts.before_bands_hook = {};
            p2opts.after_captions_hook = {};
            require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, p2menu, 1280,
                                           720, p2opts),
                    "render_screen (lobby) failed");
            assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(lobby)");

            p2menu.push_page("tracks");
            p2opts.show_logo = true;
            require(renderer.render_screen(pipeline, backdrop, bands, fonts, assets, p2menu, 1280,
                                           720, p2opts),
                    "render_screen (custom_left_x tracks) failed");
            assert_gl_hygiene(gl, "IgnitionMenuRenderer::render_screen(tracks)");
            require(renderer.hit_rects().size() == 7u, "tracks page must emit 7 hit rects");
        }
    }

    renderer.shutdown();
    fonts.shutdown();
    bands.shutdown(pipeline);
    backdrop.shutdown_gl();
    std::cout << "  [OK] IgnitionMenuRenderer (" << (assets ? "retail" : "fallback")
              << ", 4 resolutions, hit-test, overlay & GL hygiene)\n";
}

void test_glide_pipeline_and_backdrop(const rd::ui::GlApi& gl, rd::ui::GlIndexedPipeline& pipeline,
                                     const rd::headless::PosixCaseInsensitiveVfs* vfs) {
    using namespace rd::ui;

    constexpr int W = 64, H = 64;
    OffscreenTarget target;
    require(target.create(gl, W, H), "Glide pipeline offscreen target failed");

    // Palette: 0 = black (chromakey), 1 = grey (128,128,128), 2 = red (255,0,0),
    //          3 = green (0,255,0), 4 = white (255,255,255).
    rd::hal::Palette256 pal{};
    pal[0] = {0, 0, 0};
    pal[1] = {128, 128, 128};
    pal[2] = {255, 0, 0};
    pal[3] = {0, 255, 0};
    pal[4] = {255, 255, 255};

    // 256x256 sheet:
    //   top-left 64x64: red(2) / green(3) 1px checkerboard for bilinear vs nearest.
    //   tile (1,0) at x=64..127, y=0..63: chromakey 0 on left half, pure red(2) on right half.
    rd::gfx::LisaTextures tex;
    tex.sheets.resize(1);
    std::vector<rd::u8> sheet0(256u * 256u, 0u);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            sheet0[static_cast<std::size_t>(y) * 256u + x] = ((x + y) & 1) ? 3u : 2u;
        }
        for (int x = 96; x < 128; ++x) {
            sheet0[static_cast<std::size_t>(y) * 256u + x] = 2u;
        }
    }
    require(tex.generate_mipmaps(0, sheet0, 1), "Glide generate_mipmaps failed");
    std::vector<rd::u8> dummy_lut(65536u, 1u);
    const std::array<std::span<const rd::u8>, 4> luts = {dummy_lut, dummy_lut, dummy_lut, dummy_lut};

    auto draw_quad = [&](const GlideRenderOptions& gopts, int mode, int lut_id, int byte_off,
                         float u0, float v0, float u1, float v1,
                         std::vector<rd::u8>& out_rgba) {
        require(pipeline.begin_frame(W, H), "Glide begin_frame failed");
        pipeline.sync_sheets(tex);
        pipeline.sync_palette(pal);
        pipeline.sync_luts(luts);
        pipeline.set_glide_state(gopts);
        pipeline.set_viewport_top_down({0, 0, W, H}, false);
        pipeline.clear_viewport(1u, 1u);
        pipeline.begin_painter_batch({0, 0, W, H}, 2);
        const IndexedVertex a{-1.0f, 1.0f, 0.0f, 1.0f, u0, v0, mode, lut_id, byte_off, 2};
        const IndexedVertex b{1.0f, 1.0f, 0.0f, 1.0f, u1, v0, mode, lut_id, byte_off, 2};
        const IndexedVertex c{1.0f, -1.0f, 0.0f, 1.0f, u1, v1, mode, lut_id, byte_off, 2};
        const IndexedVertex d{-1.0f, -1.0f, 0.0f, 1.0f, u0, v1, mode, lut_id, byte_off, 2};
        pipeline.submit_painter_tri(a, b, c, 1u);
        pipeline.submit_painter_tri(a, c, d, 1u);
        pipeline.end_painter_batch();
        GlIndexedPipeline::ResolveParams rp{};
        rp.dst_w = W;
        rp.dst_h = H;
        rp.canvas = {0, 0, W, H};
        rp.target_fbo = target.fbo;
        pipeline.resolve(rp);
        assert_gl_hygiene(gl, "Glide pipeline draw_quad");
        target.read_rgba(out_rgba);
    };

    auto near_rgb = [](const std::array<rd::u8, 3>& got, int er, int eg, int eb, int tol = 6) {
        return std::abs(int(got[0]) - er) <= tol && std::abs(int(got[1]) - eg) <= tol &&
               std::abs(int(got[2]) - eb) <= tol;
    };

    std::vector<rd::u8> nearest_buf, bilinear_buf, buf;
    // 1. P_8 RGB bilinear vs nearest on red/green checkerboard.
    draw_quad({true, false}, 2, 0, 0, 0.0f, 0.0f, 4.0f, 4.0f, nearest_buf);
    draw_quad({true, true}, 2, 0, 0, 0.0f, 0.0f, 4.0f, 4.0f, bilinear_buf);
    const auto np = pixel_at(nearest_buf, W, H, 8, 8);
    const auto bp = pixel_at(bilinear_buf, W, H, 8, 8);
    require((np[0] > 200 && np[1] < 20) || (np[1] > 200 && np[0] < 20),
            "Nearest checkerboard must stay pure red or green");
    require(bp[0] > 80 && bp[1] > 80 && bp[2] < 20,
            "Bilinear checkerboard must blend red and green");

    // 2. Chromakey-0 bilinear cutout: red edge next to transparent index 0 must have zero black fringe.
    draw_quad({true, true}, 3, 2, 0, 94.0f, 10.0f, 98.0f, 14.0f, buf);
    for (int x = 0; x < W; ++x) {
        const auto px = pixel_at(buf, W, H, x, H / 2);
        // Must be either background grey (128,128,128) or pure red (255,0,0), never dark fringe!
        require(near_rgb(px, 128, 128, 128, 4) || near_rgb(px, 255, 0, 0, 12),
                "Chromakey-0 bilinear leaked dark fringe pixel");
    }

    // 3. Modes 6..11 exact blend math over (128, 128, 128) background.
    // Mode 6: textured translucent (red 255,0,0 at alpha 0x80 over 128,128,128 -> ~192,64,64).
    draw_quad({true, false}, 6, 0x80, 0, 100.0f, 10.0f, 110.0f, 20.0f, buf);
    require(near_rgb(pixel_at(buf, W, H, W / 2, H / 2), 192, 64, 64, 6),
            "Mode 6 textured translucent math mismatch");

    // Mode 7: textured additive (red 255,0,0 * 0x80/255 + 128,128,128 -> ~255,128,128).
    draw_quad({true, false}, 7, 0x80, 0, 100.0f, 10.0f, 110.0f, 20.0f, buf);
    require(near_rgb(pixel_at(buf, W, H, W / 2, H / 2), 255, 128, 128, 6),
            "Mode 7 textured additive math mismatch");

    // Mode 8: textured darken (128,128,128 * (1 - 1,0,0) -> 0,128,128).
    draw_quad({true, false}, 8, 0xFF, 0, 100.0f, 10.0f, 110.0f, 20.0f, buf);
    require(near_rgb(pixel_at(buf, W, H, W / 2, H / 2), 0, 128, 128, 6),
            "Mode 8 textured darken math mismatch");

    // Mode 9: untextured translucent RGB (0x80, 0, 255, 0 over 128,128,128 -> ~64,192,64).
    draw_quad({true, false}, 9, pack_glide_argb(0x80u, 0, 255, 0), 0, 0.0f, 0.0f, 1.0f, 1.0f, buf);
    require(near_rgb(pixel_at(buf, W, H, W / 2, H / 2), 64, 192, 64, 6),
            "Mode 9 untextured translucent math mismatch");

    // Mode 10: untextured additive RGB gradient (top 0x800000FF, bottom 0x80FFFFFF -> mid ~0x808080FF).
    draw_quad({true, false}, 10, kGlideRainTopArgb, kGlideRainBottomArgb, 0.0f, 0.0f, 1.0f, 1.0f, buf);
    const auto rain_left = pixel_at(buf, W, H, 1, H / 2);
    const auto rain_right = pixel_at(buf, W, H, W - 2, H / 2);
    require(near_rgb(rain_left, 128, 128, 255, 8) && near_rgb(rain_right, 255, 255, 255, 8),
            "Mode 10 gradient rain math mismatch");

    // Mode 11: untextured darken RGB (0x80, 128, 128, 128 -> Dst * (1 - C)).
    draw_quad({true, false}, 11, pack_glide_argb(0xFFu, 128, 128, 128), 0, 0.0f, 0.0f, 1.0f, 1.0f, buf);
    require(near_rgb(pixel_at(buf, W, H, W / 2, H / 2), 64, 64, 64, 6),
            "Mode 11 untextured darken math mismatch");

    // 4. Real 3DFX/ .TFX patch on HdMenuBackdrop (when ../3DFX is available).
    std::error_code ec;
    if (vfs && std::filesystem::is_directory("../3DFX", ec)) {
        rd::assets::TfxPatchBundle bundle;
        std::string terr;
        if (bundle.load_from_dir("../3DFX", &terr)) {
            HdMenuBackdrop backdrop;
            require(backdrop.init_gl(gl, &terr), terr);
            auto& mutable_vfs = const_cast<rd::headless::PosixCaseInsensitiveVfs&>(*vfs);
            require(backdrop.load_assets(mutable_vfs, &terr), terr);
            require(backdrop.apply_tfx_patch(bundle), "HdMenuBackdrop::apply_tfx_patch failed");
            require(backdrop.has_tfx_textures(), "Expected has_tfx_textures()");

            OffscreenTarget bt;
            require(bt.create(gl, 320, 240), "Backdrop Glide target failed");
            std::vector<rd::u8> sw_img, fx_img;
            require(backdrop.render_indexed(pipeline, 320, 240, BackdropAspect::aspect_4_3, {},
                                            {false, false}),
                    "Backdrop software render failed");
            backdrop.resolve_backdrop(pipeline, 320, 240, BackdropAspect::aspect_4_3, bt.fbo);
            assert_gl_hygiene(gl, "Backdrop software");
            bt.read_rgba(sw_img);

            require(backdrop.render_indexed(pipeline, 320, 240, BackdropAspect::aspect_4_3, {},
                                            {true, true}),
                    "Backdrop 3Dfx render failed");
            backdrop.resolve_backdrop(pipeline, 320, 240, BackdropAspect::aspect_4_3, bt.fbo);
            assert_gl_hygiene(gl, "Backdrop 3Dfx");
            bt.read_rgba(fx_img);
            require(sw_img != fx_img, "3Dfx backdrop frame must differ from software frame");
            backdrop.shutdown_gl();
        }
    }

    std::cout << "  [OK] Glide pipeline (P_8 bilinear, chromakey-0, modes 6..11, HdMenuBackdrop 3Dfx)\n";
}

} // namespace

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cout << "rd_ui_gl_tests: SKIP (SDL_Init video failed: " << SDL_GetError() << ")\n";
        return 77;
    }
    const char* driver = SDL_GetCurrentVideoDriver();
    if (driver && std::strcmp(driver, "dummy") == 0) {
        // Verify UiHost fails cleanly without leaking or crashing under dummy driver.
        rd::ui::UiHost dummy_host;
        rd::ui::UiHostConfig dcfg{};
        dcfg.hidden = true;
        std::string dummy_err;
        const bool opened = dummy_host.open(dcfg, &dummy_err);
        if (opened) dummy_host.close();
        SDL_Quit();
        std::cout << "rd_ui_gl_tests: SKIP (SDL_VIDEO_DRIVER=dummy has no OpenGL 3.3 context)\n";
        return 77;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow("rd_ui_gl_tests", 1280, 720,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) {
        SDL_Quit();
        std::cout << "rd_ui_gl_tests: SKIP (SDL_CreateWindow failed: " << SDL_GetError() << ")\n";
        return 77;
    }
    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    if (!gl_ctx) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        std::cout << "rd_ui_gl_tests: SKIP (SDL_GL_CreateContext failed: " << SDL_GetError()
                  << ")\n";
        return 77;
    }

    int rc = 0;
    bool missing_assets = false;
    try {
        rd::ui::GlApi gl;
        std::string err;
        require(rd::ui::load_gl_api(gl, &err), err);

        rd::ui::GlIndexedPipeline pipeline;
        require(pipeline.init(gl, &err), err);

        test_menu_artwork_order(gl, pipeline);
        run_procedural_fallback_test(gl, pipeline);
        run_horizontal_wipe_tests(gl);
        test_procedural_chrome_renderer(gl);

        std::error_code ec;
        if (std::filesystem::is_directory("build/port-assets/data", ec)) {
            rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");
            rd::ui::MenuAssetBundle assets;
            require(assets.load(vfs, &err), err);
            test_glide_pipeline_and_backdrop(gl, pipeline, &vfs);
            run_hd_backdrop_and_bands_tests(gl, pipeline, vfs, assets);
            run_font_atlas_tests(gl, vfs, assets);
            run_clay_gl_renderer_tests(gl, pipeline, &vfs, &assets);
            run_ignition_menu_renderer_tests(gl, pipeline, &vfs, &assets);
        } else {
            test_glide_pipeline_and_backdrop(gl, pipeline, nullptr);
            run_clay_gl_renderer_tests(gl, pipeline, nullptr, nullptr);
            run_ignition_menu_renderer_tests(gl, pipeline, nullptr, nullptr);
            missing_assets = true;
            std::cout << "  [SKIP] Retail asset GL checks (build/port-assets/data not found)\n";
        }

        pipeline.shutdown();
        std::cout << "rd_ui_gl_tests: " << (missing_assets ? "fallback checks" : "retail checks")
                  << " passed (OpenGL " << gl.major_version << "." << gl.minor_version << ")\n";
    } catch (const std::exception& e) {
        std::cerr << "rd_ui_gl_tests FAILED: " << e.what() << '\n';
        rc = 1;
    }

    SDL_GL_DestroyContext(gl_ctx);
    SDL_DestroyWindow(window);

    if (rc == 0) {
        try {
            run_ui_host_smoke_test();
        } catch (const std::exception& e) {
            std::cerr << "rd_ui_gl_tests UiHost FAILED: " << e.what() << '\n';
            rc = 1;
        }
    }

    SDL_Quit();
    return rc == 0 && missing_assets ? 77 : rc;
}
