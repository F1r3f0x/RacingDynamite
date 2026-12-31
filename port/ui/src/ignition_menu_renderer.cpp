#include <rd/ui/ignition_menu_renderer.hpp>

#include <rd/core/gfx/menu_panel.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>

namespace rd::ui {
namespace {

const char* kMenuVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aMode;
uniform vec2 uScreen;
out vec2 vUv;
out vec4 vColor;
out float vMode;
void main() {
    vec2 ndc = vec2((aPos.x / uScreen.x) * 2.0 - 1.0, 1.0 - (aPos.y / uScreen.y) * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
    vMode = aMode;
}
)GLSL";

const char* kMenuFrag = R"GLSL(#version 330 core
in vec2 vUv;
in vec4 vColor;
in float vMode;
uniform sampler2D uTex;
uniform usampler2D uWave;
uniform bool uHasWave;
out vec4 FragColor;
void main() {
    if (vMode > 3.5) {
        FragColor = texture(uTex, vUv) * vColor;
    } else if (vMode > 2.5) {
        vec4 t = texture(uTex, vUv);
        if (all(lessThan(abs(t.rgb - vColor.rgb), vec3(0.5 / 255.0)))) discard;
        FragColor = t;
    } else if (vMode > 1.5) {
        float a = texture(uTex, vUv).r;
        FragColor = vec4(vColor.rgb, vColor.a * a);
    } else if (vMode > 0.5) {
        vec4 t = texture(uTex, vUv);
        if (t.a <= 0.005) discard;
        FragColor = t * vColor;
    } else {
        FragColor = vColor;
    }
    if (uHasWave) {
        // Retail MENU.TAB uses levels 0..5 for the rim and 20 for blackout.
        uint level = texelFetch(uWave, ivec2(gl_FragCoord.xy), 0).g >> 2u;
        FragColor.rgb *= max(0.0, 1.0 - float(level) / 6.0);
    }
}
)GLSL";

constexpr i32 kLogoW = 173;
constexpr i32 kLogoH = 57;
constexpr i32 kLogoX = (480 - kLogoW) / 2;
constexpr i32 kLogoY = 20;

bool can_blit_lft_indexed(const MenuAssetBundle* assets, UiFontId fid,
                          std::string_view text) noexcept {
    if (!assets || !assets->loaded() || !is_lft_font(fid)) return false;
    const auto* lft = assets->lft_font(fid);
    if (!lft) return false;
    for (char c : text) {
        const unsigned char ch = static_cast<unsigned char>(c);
        if (ch == ' ') continue;
        if (ch < 33) return false;
        const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
        if (!g.present) return false;
    }
    return true;
}

i32 measure_lft_indexed(const formats::LftFont* lft, std::string_view text) noexcept {
    if (!lft) return 0;
    i32 width = 0;
    for (char c : text) {
        const unsigned char ch = static_cast<unsigned char>(c);
        if (ch == ' ') {
            width += static_cast<i32>(static_cast<f64>(lft->height) * 0.35);
        } else if (ch >= 33) {
            const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
            if (g.present) width += g.width + 1;
        }
    }
    return width;
}

void blit_lft_indexed(std::span<u8> dst, i32 dst_w, i32 dst_h, i32 x, i32 y,
                      const formats::LftFont* lft, std::string_view text, bool centered) noexcept {
    if (!lft || text.empty() || dst_w <= 0 || dst_h <= 0) return;
    if (dst.size() < static_cast<std::size_t>(dst_w) * static_cast<std::size_t>(dst_h)) return;
    i32 cursor_x = centered ? (x - measure_lft_indexed(lft, text) / 2) : x;
    for (char c : text) {
        const unsigned char ch = static_cast<unsigned char>(c);
        if (ch == ' ') {
            cursor_x += static_cast<i32>(static_cast<f64>(lft->height) * 0.35);
            continue;
        }
        if (ch < 33) continue;
        const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
        if (!g.present) continue;
        if (g.width > 0 && g.height > 0 &&
            g.pixels.size() >= static_cast<std::size_t>(g.width) * static_cast<std::size_t>(g.height)) {
            for (i32 gy = 0; gy < g.height; ++gy) {
                const i32 dy = y + gy;
                if (dy < 0 || dy >= dst_h) continue;
                const u8* src_row = g.pixels.data() + static_cast<std::size_t>(gy) * g.width;
                u8* dst_row = dst.data() + static_cast<std::size_t>(dy) * dst_w;
                for (i32 gx = 0; gx < g.width; ++gx) {
                    const i32 dx = cursor_x + gx;
                    if (dx < 0 || dx >= dst_w) continue;
                    const u8 px = src_row[gx];
                    if (px != 0) dst_row[dx] = px;
                }
            }
        }
        cursor_x += g.width + 1;
    }
}

std::string to_upper_ascii(std::string_view sv) {
    std::string out(sv);
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

PixelRect compute_4_3_canvas(i32 fb_w, i32 fb_h) noexcept {
    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
    const i32 w = unit * 4;
    const i32 h = unit * 3;
    return {(fb_w - w) / 2, (fb_h - h) / 2, w, h};
}

UiFontId pick_band_font(bool focused, bool enabled, bool blue) noexcept {
    if (!enabled) return blue ? UiFontId::lft_blue_grey : UiFontId::lft_red_grey;
    if (focused) return blue ? UiFontId::lft_blue_lite : UiFontId::lft_red_lite;
    return blue ? UiFontId::lft_blue_dark : UiFontId::lft_red_dark;
}

u8 band_rgba_alpha_for_index(u8 idx) noexcept {
    if (idx == 0) return 0u;
    if (idx >= 240u || idx == 229u) return 245u; // Chrome bevel rim
    if (idx <= 5u) return 155u;                  // Drop shadow
    return 216u;                                 // Translucent red/blue glass body
}

bool point_in_rect(const PixelRect& r, f32 x, f32 y) noexcept {
    return r.w > 0 && r.h > 0 && x >= static_cast<f32>(r.x) &&
           x < static_cast<f32>(r.x + r.w) && y >= static_cast<f32>(r.y) &&
           y < static_cast<f32>(r.y + r.h);
}

std::string default_footer_text(const IgnitionMenuController& menu) {
    if (menu.in_confirm_prompt()) {
        return "UP/DN: SELECT   ENTER: OK   ESC: CANCEL";
    }
    if (menu.is_binding_key()) {
        return "PRESS KEY OR BUTTON   ESC: CANCEL";
    }
    if (menu.is_editing()) {
        return "TYPE: EDIT   ENTER: OK   ESC: CANCEL";
    }
    std::string out = "ARROWS: NAVIGATE   ENTER: SELECT   ESC: BACK";
    if (menu.subpage_count() > 1) {
        out += "   PG " + std::to_string(menu.current_subpage() + 1) + "/" +
               std::to_string(menu.subpage_count());
    }
    return out;
}

} // namespace

IgnitionMenuRenderer::~IgnitionMenuRenderer() {
    shutdown();
}

bool IgnitionMenuRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    prog_ = link_gl_program(api, kMenuVert, kMenuFrag, error);
    if (!prog_ || !proc_chrome_.init(api, error)) {
        shutdown();
        return false;
    }
    u_screen_ = api.GetUniformLocation(prog_, "uScreen");
    u_tex_ = api.GetUniformLocation(prog_, "uTex");
    u_wave_ = api.GetUniformLocation(prog_, "uWave");
    u_has_wave_ = api.GetUniformLocation(prog_, "uHasWave");

    api.GenVertexArrays(1, &vao_);
    api.GenBuffers(1, &vbo_);
    api.BindVertexArray(vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, vbo_);
    api.BufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
    const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(Vertex, x)));
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(Vertex, u)));
    api.EnableVertexAttribArray(2);
    api.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(Vertex, r)));
    api.EnableVertexAttribArray(3);
    api.VertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(Vertex, mode)));
    api.BindVertexArray(0);
    api.BindBuffer(GL_ARRAY_BUFFER, 0);

    api.GenTextures(1, &band_rgba_tex_);
    api.GenTextures(1, &logo_rgba_tex_);
    api.GenTextures(4, corner_rgba_tex_);
    sprites_uploaded_ = false;
    return true;
}

void IgnitionMenuRenderer::shutdown() {
    text_fonts_ = nullptr;
    proc_chrome_.shutdown();
    if (gl_) {
        if (band_slot_.tex) gl_->DeleteTextures(1, &band_slot_.tex);
        if (text_slot_.tex) gl_->DeleteTextures(1, &text_slot_.tex);
    }
    band_slot_valid_ = false;
    band_slot_owner_ = nullptr;
    band_slot_ = {};
    text_slot_ = {};

    if (gl_) {
        if (prog_) gl_->DeleteProgram(prog_);
        if (vbo_) gl_->DeleteBuffers(1, &vbo_);
        if (vao_) gl_->DeleteVertexArrays(1, &vao_);
        if (band_rgba_tex_) gl_->DeleteTextures(1, &band_rgba_tex_);
        if (logo_rgba_tex_) gl_->DeleteTextures(1, &logo_rgba_tex_);
        if (corner_rgba_tex_[0]) gl_->DeleteTextures(4, corner_rgba_tex_);
        gl_ = nullptr;
    }
    prog_ = vao_ = vbo_ = 0;
    band_rgba_tex_ = logo_rgba_tex_ = 0;
    std::fill(std::begin(corner_rgba_tex_), std::end(corner_rgba_tex_), 0u);
    sprites_uploaded_ = false;
    left_panels_.clear();
    right_panels_.clear();
    banner_panels_.clear();
    header_left_panels_.clear();
    header_right_panels_.clear();
    for (auto& col : table_col_panels_) col.clear();
    bottom_banner_panels_.clear();
    tooltip_panels_.clear();
    left_scratch_.clear();
    right_scratch_.clear();
    merged_layer_.clear();
    text_layer_.clear();
    band_rgba_.clear();
    capsules_.clear();
    captions_.clear();
    sliders_.clear();
    fallback_bands_.clear();
    hit_rects_.clear();
    glyph_scratch_.clear();
    verts_.clear();
}

void IgnitionMenuRenderer::invalidate_asset_cache() noexcept {
    sprites_uploaded_ = false;
}

void IgnitionMenuRenderer::restore_gl_state() noexcept {
    if (!gl_) return;
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void IgnitionMenuRenderer::push_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1,
                                     f32 v1, f32 r, f32 g, f32 b, f32 a, f32 mode) {
    const Vertex tl{x0, y0, u0, v0, r, g, b, a, mode};
    const Vertex tr{x1, y0, u1, v0, r, g, b, a, mode};
    const Vertex br{x1, y1, u1, v1, r, g, b, a, mode};
    const Vertex bl{x0, y1, u0, v1, r, g, b, a, mode};
    verts_.push_back(tl);
    verts_.push_back(tr);
    verts_.push_back(br);
    verts_.push_back(tl);
    verts_.push_back(br);
    verts_.push_back(bl);
}

void IgnitionMenuRenderer::draw_batch(GLuint tex, std::size_t first_vert, std::size_t count) {
    if (!gl_ || count == 0) return;
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, tex);
    gl_->DrawArrays(GL_TRIANGLES, static_cast<GLint>(first_vert), static_cast<GLsizei>(count));
}

void IgnitionMenuRenderer::compute_layout(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                          const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                                          const IgnitionMenuRenderOptions& opts) {
    ui_canvas_ = compute_4_3_canvas(fb_w, fb_h);
    left_panels_.clear();
    right_panels_.clear();
    banner_panels_.clear();
    header_left_panels_.clear();
    header_right_panels_.clear();
    for (auto& col : table_col_panels_) col.clear();
    bottom_banner_panels_.clear();
    tooltip_panels_.clear();
    captions_.clear();
    sliders_.clear();
    fallback_bands_.clear();
    hit_rects_.clear();

    const bool has_lft = (assets != nullptr && assets->loaded());
    const f32 sx = static_cast<f32>(ui_canvas_.w) / static_cast<f32>(kCanvasW);
    const f32 sy = static_cast<f32>(ui_canvas_.h) / static_cast<f32>(kCanvasH);

    auto measure_320 = [&](UiFontId fid, std::string_view sv, bool raw_lft) -> i32 {
        if (sv.empty()) return 0;
        const auto mode = raw_lft ? TextMode::menu : TextMode::ui;
        const auto d = fonts.measure_text(fid, fonts.menu_font_size(fid), 0, 0, sv, mode);
        return static_cast<i32>(std::ceil(d.width));
    };

    auto to_fb_rect = [&](i32 x0, i32 y0, i32 x1, i32 y1) -> PixelRect {
        const i32 px0 = ui_canvas_.x + static_cast<i32>(std::lround(static_cast<f32>(x0) * sx));
        const i32 py0 = ui_canvas_.y + static_cast<i32>(std::lround(static_cast<f32>(y0) * sy));
        const i32 px1 = ui_canvas_.x + static_cast<i32>(std::lround(static_cast<f32>(x1) * sx));
        const i32 py1 = ui_canvas_.y + static_cast<i32>(std::lround(static_cast<f32>(y1) * sy));
        return {px0, py0, std::max<i32>(0, px1 - px0), std::max<i32>(0, py1 - py0)};
    };

    auto push_band = [&](i32 text_x, i32 text_y, i32 text_w, bool blue, bool focused, bool enabled) {
        const i32 w = std::max<i32>(20, text_w);
        const MenuBandRow row{text_x - 13, text_y / 19, w, text_y % 19 - 12, blue};
        if (blue) {
            right_panels_.push_back(row);
        } else {
            left_panels_.push_back(row);
        }
        fallback_bands_.push_back({static_cast<f32>(text_x - 10), static_cast<f32>(text_y - 2),
                                   static_cast<f32>(w + 20), 17.0f, blue, focused, enabled});
    };

    const bool cursor_on = (std::fmod(std::max(0.0, opts.time_seconds), 0.7) < 0.35);
    constexpr i32 kCenterX = kCanvasW / 2;

    const auto* page = menu.current_page();
    const auto caption_text = [page](std::string_view text) {
        return page && page->retail_font_bytes ? std::string(text) : to_upper_ascii(text);
    };
    const std::string_view raw_tooltip = menu.focused_tooltip();
    const bool has_tooltip = !raw_tooltip.empty();

    if (menu.in_confirm_prompt()) {
        const std::string prompt = caption_text(menu.confirm_prompt_text());
        const i32 pw = measure_320(UiFontId::lft_blue_lite, prompt, true);
        const i32 px = kCenterX - pw / 2;
        const i32 prompt_y = (opts.paused_race_overlay || !opts.show_logo) ? 126 : 136;
        push_band(px, prompt_y, pw, true, true, true);
        captions_.push_back({px, prompt_y,
                             UiFontId::lft_blue_lite, prompt});

        static constexpr std::array<const char*, 2> kChoices = {"YES", "NO"};
        i32 max_choice_w = 20;
        for (i32 i = 0; i < 2; ++i) {
            const bool focused = (menu.confirm_selected_index() == i);
            const UiFontId fid = pick_band_font(focused, true, false);
            max_choice_w =
                std::max(max_choice_w, measure_320(fid, kChoices[static_cast<std::size_t>(i)], true));
        }
        const i32 choice_x = kCenterX - max_choice_w / 2;
        for (i32 i = 0; i < 2; ++i) {
            const bool focused = (menu.confirm_selected_index() == i);
            const UiFontId fid = pick_band_font(focused, true, false);
            const i32 w = measure_320(fid, kChoices[static_cast<std::size_t>(i)], true);
            const i32 ty = prompt_y + 38 + i * 19;
            push_band(choice_x, ty, w, false, focused, true);
            captions_.push_back({choice_x, ty, fid,
                                 kChoices[static_cast<std::size_t>(i)]});
            const PixelRect full =
                to_fb_rect(choice_x - 14, ty - 2, choice_x + std::max<i32>(20, w) + 16, ty + 17);
            hit_rects_.push_back({i, full, full, {}, {}, {}, {}, false});
        }
    } else if (page) {
        const bool has_banner = !page->top_banner.empty();
        const bool has_items = !page->items.empty();
        const bool has_title = !page->title.empty();
        i32 base_y = 140;

        if (has_items) {
            const i32 n = static_cast<i32>(page->items.size());
            const i32 max_vis = menu.max_visible_rows();
            const i32 start = menu.current_subpage() * max_vis;
            const i32 end = std::min(n, start + max_vis);
            const i32 vis_count = end - start;
            const bool two_col = page->uses_two_columns();

            const i32 block_h = vis_count * 19;
            const i32 bot_limit = has_tooltip ? 282 : 330;
            if (page->custom_base_y > 0) {
                base_y = page->custom_base_y;
            } else if (opts.paused_race_overlay || !opts.show_logo) {
                const i32 min_top = has_banner ? 96 : (has_title ? 72 : 52);
                const i32 avail_h = bot_limit - min_top;
                base_y = min_top + std::max<i32>(0, (avail_h - block_h) / 2);
            } else {
                const i32 top_limit = has_banner ? 132 : (has_title ? 114 : 98);
                base_y = top_limit + std::max<i32>(0, (bot_limit - top_limit - block_h) / 3);
            }

            if (!has_banner && has_title) {
                const std::string title_u = caption_text(page->title);
                const i32 title_y = base_y - 24;
                captions_.push_back({kCenterX, title_y,
                                     has_lft ? UiFontId::lft_mini : UiFontId::ui_sans, title_u,
                                     true, 0, true, 1.0f, 0.88f, 0.35f, 1.0f});
            }

            auto format_value_text = [&](const MenuItem& item, bool focused) -> std::string {
                if (focused && menu.is_binding_key()) {
                    return cursor_on ? "PRESS KEY_" : "PRESS KEY";
                }
                if (focused && menu.is_editing() &&
                    (item.kind == MenuItemKind::number_field ||
                     item.kind == MenuItemKind::text_field)) {
                    return cursor_on ? (menu.edit_buffer() + "_") : menu.edit_buffer();
                }
                if (item.kind == MenuItemKind::text_field) {
                    return item.display_value();
                }
                return caption_text(item.display_value());
            };

            if (!two_col) {
                i32 max_lw = 20;
                for (i32 i = 0; i < n; ++i) {
                    const auto& item = page->items[static_cast<std::size_t>(i)];
                    const bool focused = (i == menu.selected_index());
                    const UiFontId fid = pick_band_font(focused, item.enabled, false);
                    max_lw = std::max(
                        max_lw,
                        std::max<i32>(20, measure_320(fid, caption_text(item.label), true)));
                }
                const i32 left_x = (page->custom_left_x > 0)
                                       ? page->custom_left_x
                                       : std::max<i32>(34, kCenterX - max_lw / 2);
                for (i32 i = start; i < end; ++i) {
                    const auto& item = page->items[static_cast<std::size_t>(i)];
                    const i32 vi = i - start;
                    const bool focused = (i == menu.selected_index());
                    const UiFontId fid = pick_band_font(focused, item.enabled, false);
                    const std::string lbl = caption_text(item.label);
                    const i32 lw = measure_320(fid, lbl, true);
                    const i32 band_w = std::max<i32>(20, lw);
                    const i32 ty = base_y + vi * 19;
                    push_band(left_x, ty, lw, false, focused, item.enabled);
                    captions_.push_back(
                        {left_x, ty, fid, lbl});
                    const PixelRect full =
                        to_fb_rect(left_x - 14, ty - 2, left_x + band_w + 16, ty + 17);
                    hit_rects_.push_back({i, full, full, {}, {}, {}, {}, false});
                }
            } else {
                // Measure across all items & options on the page so columns stay rock-steady and
                // never collide regardless of which cycler option is selected.
                i32 max_left_w = 0;
                i32 max_right_w = page->min_right_col_width;
                for (i32 i = 0; i < n; ++i) {
                    const auto& item = page->items[static_cast<std::size_t>(i)];
                    if (!item.has_value_band()) continue;
                    const bool focused = (i == menu.selected_index());
                    const UiFontId lfid = pick_band_font(focused, item.enabled, false);
                    const UiFontId rfid = pick_band_font(focused, item.enabled, true);
                    max_left_w = std::max(
                        max_left_w,
                        std::max<i32>(20, measure_320(lfid, caption_text(item.label), true)));

                    const bool val_raw_lft = (item.kind != MenuItemKind::text_field);
                    i32 rw = measure_320(rfid, format_value_text(item, focused), val_raw_lft);
                    if (item.kind == MenuItemKind::cycler) {
                        for (const auto& opt : item.options) {
                            rw = std::max(rw, measure_320(rfid, caption_text(opt), true));
                        }
                    } else if (item.kind == MenuItemKind::toggle ||
                               item.kind == MenuItemKind::reorderable_toggle) {
                        rw = std::max(rw, measure_320(rfid, caption_text(item.on_label), true));
                        rw = std::max(rw, measure_320(rfid, caption_text(item.off_label), true));
                    } else if (item.kind == MenuItemKind::number_field) {
                        rw = std::max(rw,
                                      measure_320(rfid, std::to_string(item.int_max) + "_", true));
                    } else if (item.kind == MenuItemKind::text_field) {
                        if (!item.placeholder.empty()) {
                            rw = std::max(rw, measure_320(rfid, item.placeholder, false));
                        }
                    } else if (item.kind == MenuItemKind::slider) {
                        const i32 max_lbl_w = measure_320(
                            rfid, std::to_string(item.int_max) + item.slider_suffix, true);
                        rw = std::max<i32>(std::max(rw, max_lbl_w) + 52, 86);
                    }
                    max_right_w = std::max(max_right_w, std::max<i32>(20, rw));
                }

                constexpr i32 kLeftCap = 16;
                constexpr i32 kRightCap = 18;
                constexpr i32 kColGap = 40;
                constexpr i32 kSideMargin = 18;
                const i32 block_w = kLeftCap + max_left_w + kColGap + max_right_w + kRightCap;
                const i32 block_x0 = std::max<i32>(kSideMargin, (kCanvasW - block_w) / 2);
                const i32 left_x = block_x0 + kLeftCap;
                const i32 right_x = left_x + max_left_w + kColGap;

                for (i32 i = start; i < end; ++i) {
                    const auto& item = page->items[static_cast<std::size_t>(i)];
                    const i32 vi = i - start;
                    const i32 ty = base_y + vi * 19;
                    const bool focused = (i == menu.selected_index());
                    const UiFontId lfid = pick_band_font(focused, item.enabled, false);
                    const std::string lbl = caption_text(item.label);
                    const i32 lw = measure_320(lfid, lbl, true);
                    const i32 left_band_w = std::max<i32>(20, lw);

                    if (!item.has_value_band()) {
                        const i32 tx = left_x;
                        push_band(tx, ty, lw, false, focused, item.enabled);
                        captions_.push_back(
                            {tx, ty, lfid, lbl});
                        const PixelRect full =
                            to_fb_rect(tx - 14, ty - 2, tx + left_band_w + 16, ty + 17);
                        hit_rects_.push_back({i, full, full, {}, {}, {}, {}, false});
                        continue;
                    }

                    push_band(left_x, ty, lw, false, focused, item.enabled);
                    captions_.push_back(
                        {left_x, ty, lfid, lbl});

                    const UiFontId rfid = pick_band_font(focused, item.enabled, true);
                    const std::string val = format_value_text(item, focused);
                    const bool val_raw_lft = (item.kind != MenuItemKind::text_field);
                    const i32 vw_text = measure_320(rfid, val, val_raw_lft);

                    MenuHitRect hit{};
                    hit.item_index = i;
                    hit.label_rect =
                        to_fb_rect(left_x - 14, ty - 2, left_x + left_band_w + 16, ty + 17);

                    if (item.kind == MenuItemKind::slider) {
                        const i32 bar_w = 46;
                        const i32 total_w = bar_w + 6 + vw_text;
                        const i32 val_band_w = std::max<i32>(20, total_w);
                        const i32 min_rx = left_x + left_band_w + kColGap;
                        const i32 max_rx = std::max(min_rx, kCanvasW - kRightCap - val_band_w);
                        const i32 rx = std::clamp(right_x, min_rx, max_rx);
                        push_band(rx, ty, total_w, true, focused, item.enabled);
                        sliders_.push_back({static_cast<f32>(rx), static_cast<f32>(ty + 3),
                                            static_cast<f32>(bar_w), 9.0f, item.slider_normalized(),
                                            focused, item.enabled});
                        captions_.push_back({rx + bar_w + 6, ty,
                                             rfid, val, false, 0, val_raw_lft});
                        hit.value_rect = to_fb_rect(rx - 14, ty - 2, rx + val_band_w + 16, ty + 17);
                        hit.slider_bar_rect = to_fb_rect(rx, ty, rx + bar_w, ty + 15);
                        hit.is_slider = true;
                    } else {
                        const i32 val_band_w = std::max<i32>(20, vw_text);
                        const i32 min_rx = left_x + left_band_w + kColGap;
                        const i32 max_rx = std::max(min_rx, kCanvasW - kRightCap - val_band_w);
                        const i32 rx = std::clamp(right_x, min_rx, max_rx);
                        push_band(rx, ty, vw_text, true, focused, item.enabled);
                        captions_.push_back({rx, ty, rfid, val, false, 0, val_raw_lft});
                        hit.value_rect = to_fb_rect(rx - 14, ty - 2, rx + val_band_w + 16, ty + 17);
                    }

                    const i32 mid_x = hit.value_rect.x + hit.value_rect.w / 2;
                    hit.value_left_half = {hit.value_rect.x, hit.value_rect.y,
                                           hit.value_rect.w / 2, hit.value_rect.h};
                    hit.value_right_half = {mid_x, hit.value_rect.y,
                                            hit.value_rect.x + hit.value_rect.w - mid_x,
                                            hit.value_rect.h};
                    hit.full_rect = {hit.label_rect.x, hit.label_rect.y,
                                     (hit.value_rect.x + hit.value_rect.w) - hit.label_rect.x,
                                     hit.label_rect.h};
                    hit_rects_.push_back(hit);
                }
            }
        } else if (!page->info_lines.empty()) {
            const i32 count = static_cast<i32>(page->info_lines.size());
            const i32 block_h = count * 19;
            const i32 top_limit = (opts.paused_race_overlay || !opts.show_logo) ? 64 : 104;
            const i32 info_base_y = top_limit + std::max<i32>(0, (320 - top_limit - block_h) / 3);
            for (i32 i = 0; i < count; ++i) {
                const std::string line_u =
                    caption_text(page->info_lines[static_cast<std::size_t>(i)]);
                if (line_u.empty()) continue;
                const i32 lw = measure_320(UiFontId::lft_blue_lite, line_u, true);
                const i32 band_w = std::max<i32>(20, lw);
                const i32 tx = kCenterX - lw / 2;
                const i32 ty = info_base_y + i * 19;
                banner_panels_.push_back({tx - 13, ty / 19, band_w, ty % 19 - 12, true});
                fallback_bands_.push_back({static_cast<f32>(tx - 10), static_cast<f32>(ty - 2),
                                           static_cast<f32>(band_w + 20), 17.0f, true, true, true});
                captions_.push_back({tx, ty,
                                     UiFontId::lft_blue_lite, line_u});
            }
        }

        if (has_banner) {
            const std::string banner_u = caption_text(page->top_banner);
            const i32 bw = measure_320(UiFontId::lft_blue_lite, banner_u, true);
            const i32 bx = kCenterX - bw / 2;
            const i32 by = (has_items && page->custom_base_y == 0) ? (base_y - 34)
                                                                   : (opts.show_logo ? 96 : 18);
            const i32 band_w = std::max<i32>(20, bw);
            banner_panels_.push_back({bx - 13, by / 19, band_w, by % 19 - 12, true});
            fallback_bands_.push_back({static_cast<f32>(bx - 10), static_cast<f32>(by - 2),
                                       static_cast<f32>(band_w + 20), 17.0f, true, true, true});
            captions_.push_back({bx, by,
                                 UiFontId::lft_blue_lite, banner_u});
        }

        if (!page->header_label.empty() || !page->header_value.empty()) {
            const i32 hy = opts.show_logo ? 124 : 50;
            const std::string hl = caption_text(page->header_label);
            const std::string hv = caption_text(page->header_value);
            const i32 lw = hl.empty() ? 0 : std::max<i32>(20, measure_320(UiFontId::lft_red_dark, hl, true));
            const i32 vw = hv.empty() ? 0 : std::max<i32>(20, measure_320(UiFontId::lft_blue_dark, hv, true));
            constexpr i32 kHdrGap = 38;
            if (!hl.empty() && !hv.empty()) {
                const i32 total_w = lw + kHdrGap + vw;
                const i32 lx = kCenterX - total_w / 2;
                const i32 vx = lx + lw + kHdrGap;
                header_left_panels_.push_back({lx - 13, hy / 19, lw, hy % 19 - 12, false});
                fallback_bands_.push_back({static_cast<f32>(lx - 10), static_cast<f32>(hy - 2),
                                           static_cast<f32>(lw + 20), 17.0f, false, false, true});
                captions_.push_back({lx, hy,
                                     UiFontId::lft_red_dark, hl});
                header_right_panels_.push_back({vx - 13, hy / 19, vw, hy % 19 - 12, true});
                fallback_bands_.push_back({static_cast<f32>(vx - 10), static_cast<f32>(hy - 2),
                                           static_cast<f32>(vw + 20), 17.0f, true, false, true});
                captions_.push_back({vx, hy,
                                     UiFontId::lft_blue_dark, hv});
            } else if (!hl.empty()) {
                const i32 lx = kCenterX - lw / 2;
                header_left_panels_.push_back({lx - 13, hy / 19, lw, hy % 19 - 12, false});
                captions_.push_back({lx, hy,
                                     UiFontId::lft_red_dark, hl});
            } else if (!hv.empty()) {
                const i32 vx = kCenterX - vw / 2;
                header_right_panels_.push_back({vx - 13, hy / 19, vw, hy % 19 - 12, true});
                captions_.push_back({vx, hy,
                                     UiFontId::lft_blue_dark, hv});
            }
        }

        if (!page->table_rows.empty()) {
            const i32 ty0 = (page->table_base_y > 0) ? page->table_base_y : 154;
            struct ColSpec {
                i32 band_x;
                i32 band_w;
                i32 center_x;
            };
            static constexpr std::array<ColSpec, 3> kCols = {{
                {64, 46, 87},
                {160, 80, 200},
                {290, 136, 358},
            }};
            for (std::size_t r = 0; r < page->table_rows.size(); ++r) {
                const i32 ry = ty0 + static_cast<i32>(r) * 19;
                for (std::size_t c = 0; c < 3; ++c) {
                    const auto& col = kCols[c];
                    const std::string txt = caption_text(page->table_rows[r].cells[c]);
                    table_col_panels_[c].push_back(
                        {col.band_x - 13, ry / 19, col.band_w, ry % 19 - 12, true});
                    fallback_bands_.push_back(
                        {static_cast<f32>(col.band_x - 10), static_cast<f32>(ry - 2),
                         static_cast<f32>(col.band_w + 20), 17.0f, true, false, true});
                    if (!txt.empty()) {
                        captions_.push_back({col.center_x, ry,
                                             UiFontId::lft_blue_dark, txt, true});
                    }
                }
            }
        }

        if (!page->bottom_banner.empty()) {
            const std::string bb_u = caption_text(page->bottom_banner);
            const i32 bw = std::max<i32>(20, measure_320(UiFontId::lft_red_lite, bb_u, true));
            const i32 bx = kCenterX - bw / 2;
            constexpr i32 kBotY = 294;
            bottom_banner_panels_.push_back({bx - 13, kBotY / 19, bw, kBotY % 19 - 12, false});
            fallback_bands_.push_back({static_cast<f32>(bx - 10), static_cast<f32>(kBotY - 2),
                                       static_cast<f32>(bw + 20), 17.0f, false, true, true});
            captions_.push_back({bx, kBotY,
                                 UiFontId::lft_red_lite, bb_u});
        }
    }

    // Only option descriptions and footer instructions use the larger HD size.
    // Measure at the display size so wrapping and the blue band follow the text.
    const UiFontId help_font = has_lft ? UiFontId::lft_mini : UiFontId::ui_sans;
    const bool hd_help = has_lft && opts.hd_fonts && fonts.has_beveled_fonts();
    constexpr f32 kHelpScale = 1.04f;
    auto help_width = [&](std::string_view text) {
        const i32 width = measure_320(help_font, text, true);
        return hd_help ? static_cast<i32>(std::ceil(width * kHelpScale)) : width;
    };
    auto add_help = [&](MenuText line, i32 max_width) {
        i32 width = help_width(line.text);
        if (hd_help && width > 0) {
            // Fit unusually long translations and the page number inside the canvas.
            const f32 row = fonts.menu_font_size(help_font);
            const f32 height = row * kHelpScale * std::min(1.0f, static_cast<f32>(max_width) / width);
            width = std::min(width, max_width);
            line.fit = {kCenterX - width * 0.5f, line.y + (row - height) * 0.5f,
                        static_cast<f32>(width), height};
        }
        captions_.push_back(std::move(line));
        return width;
    };

    if (has_tooltip) {
        const std::string tip_u = caption_text(raw_tooltip);
        constexpr i32 kMaxTooltipW = 396;
        std::vector<std::string> tip_lines;
        if (help_width(tip_u) <= kMaxTooltipW) {
            tip_lines.push_back(tip_u);
        } else {
            std::string cur;
            std::string rest;
            std::size_t pos = 0;
            while (pos < tip_u.size()) {
                while (pos < tip_u.size() && tip_u[pos] == ' ') ++pos;
                if (pos >= tip_u.size()) break;
                const std::size_t end_pos = tip_u.find(' ', pos);
                const std::string word = (end_pos == std::string::npos)
                                             ? tip_u.substr(pos)
                                             : tip_u.substr(pos, end_pos - pos);
                pos = (end_pos == std::string::npos) ? tip_u.size() : (end_pos + 1);
                if (tip_lines.empty()) {
                    const std::string cand = cur.empty() ? word : (cur + " " + word);
                    if (cur.empty() || help_width(cand) <= kMaxTooltipW) {
                        cur = cand;
                    } else {
                        tip_lines.push_back(cur);
                        rest = word;
                    }
                } else {
                    rest = rest.empty() ? word : (rest + " " + word);
                }
            }
            if (tip_lines.empty() && !cur.empty()) {
                tip_lines.push_back(cur);
            } else if (!rest.empty()) {
                tip_lines.push_back(rest);
            }
        }
        const i32 line_count = static_cast<i32>(tip_lines.size());
        const i32 first_band_y = (line_count > 1) ? 290 : 302;
        for (i32 li = 0; li < line_count; ++li) {
            const std::string& tl = tip_lines[static_cast<std::size_t>(li)];
            const i32 band_y = first_band_y + li * 19;
            const i32 tw = add_help({kCenterX, band_y + 4, help_font, tl, true, 0, true,
                                     1.0f, 0.96f, 0.82f, 1.0f}, kMaxTooltipW);
            const i32 band_w = std::max<i32>(20, tw + 8);
            const i32 band_x = kCenterX - band_w / 2;
            tooltip_panels_.push_back({band_x - 13, band_y / 19, band_w, band_y % 19 - 12, true});
            fallback_bands_.push_back({static_cast<f32>(band_x - 10), static_cast<f32>(band_y - 2),
                                       static_cast<f32>(band_w + 20), 17.0f, true, false, true});
        }
    }

    // Top-center red notice
    if (!opts.notice_text.empty()) {
        captions_.push_back({kCenterX, 8,
                             has_lft ? UiFontId::lft_red_dark : UiFontId::ui_sans,
                             caption_text(opts.notice_text), true, 0, true, 1.0f, 0.9f, 0.9f, 1.0f,
                             true});
    }

    // Bottom MINI.LFT contextual footer prompt
    std::string footer;
    if (!opts.footer_override.empty()) {
        footer = caption_text(opts.footer_override);
    } else if (page && !page->footer_hint.empty() && !menu.in_confirm_prompt() &&
               !menu.is_editing() && !menu.is_binding_key()) {
        footer = caption_text(page->footer_hint);
        if (menu.subpage_count() > 1) {
            footer += "   PG " + std::to_string(menu.current_subpage() + 1) + "/" +
                      std::to_string(menu.subpage_count());
        }
    } else {
        footer = default_footer_text(menu);
    }
    if (!footer.empty()) {
        constexpr i32 kFooterMargin = 18;
        add_help({kCenterX, kCanvasH - 18, help_font, std::move(footer), true, 0, true,
                  1.0f, 1.0f, 1.0f, 0.92f}, kCanvasW - 2 * kFooterMargin);
    }
}

void IgnitionMenuRenderer::ensure_layout(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                         const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                                         const IgnitionMenuRenderOptions& opts) {
    if (fb_w <= 0 || fb_h <= 0) return;
    compute_layout(fonts, assets, menu, fb_w, fb_h, opts);
}

bool IgnitionMenuRenderer::build_merged_band_layer(const MenuAssetBundle& assets) {
    const std::size_t pad_bytes = static_cast<std::size_t>(kScratchW) * kCanvasH;
    merged_layer_.assign(static_cast<std::size_t>(kCanvasW) * kCanvasH, 0u);
    if (left_panels_.empty() && right_panels_.empty() && banner_panels_.empty() &&
        header_left_panels_.empty() && header_right_panels_.empty() &&
        table_col_panels_[0].empty() && table_col_panels_[1].empty() &&
        table_col_panels_[2].empty() && bottom_banner_panels_.empty() &&
        tooltip_panels_.empty()) {
        return true;
    }

    auto render_col = [&](const std::vector<MenuBandRow>& col, std::vector<u8>& scratch) {
        if (col.empty()) return true;
        scratch.assign(pad_bytes, 0u);
        std::vector<gfx::MenuPanel> shifted;
        shifted.reserve(col.size());
        for (const auto& r : col) {
            shifted.push_back(
                gfx::MenuPanel{r.x + kScratchPad, r.cell, r.width, r.offset, r.alternate ? 1 : 0});
        }
        if (!gfx::draw_menu_panels(scratch, kScratchW, assets.panel_tiles(), shifted)) {
            return false;
        }
        for (i32 y = 0; y < kCanvasH; ++y) {
            const u8* src = scratch.data() + static_cast<std::size_t>(y) * kScratchW + kScratchPad;
            u8* dst = merged_layer_.data() + static_cast<std::size_t>(y) * kCanvasW;
            for (i32 x = 0; x < kCanvasW; ++x) {
                if (src[x] != 0u) dst[x] = src[x];
            }
        }
        return true;
    };

    return render_col(left_panels_, left_scratch_) && render_col(right_panels_, right_scratch_) &&
           render_col(banner_panels_, left_scratch_) &&
           render_col(header_left_panels_, left_scratch_) &&
           render_col(header_right_panels_, right_scratch_) &&
           render_col(table_col_panels_[0], left_scratch_) &&
           render_col(table_col_panels_[1], right_scratch_) &&
           render_col(table_col_panels_[2], left_scratch_) &&
           render_col(bottom_banner_panels_, right_scratch_) &&
           render_col(tooltip_panels_, right_scratch_);
}

void IgnitionMenuRenderer::ensure_rgba_sprites(const MenuAssetBundle& assets) {
    if (!gl_ || !assets.loaded() || sprites_uploaded_) return;
    const auto& pal = assets.menu_palette();

    auto upload_sprite = [&](GLuint tex, const IndexedSprite& sp) {
        if (sp.empty() || !tex) return;
        std::vector<u8> rgba(
            static_cast<std::size_t>(sp.width) * static_cast<std::size_t>(sp.height) * 4u, 0u);
        for (std::size_t i = 0; i < static_cast<std::size_t>(sp.width) * sp.height; ++i) {
            const u8 idx = sp.pixels[i];
            if (idx == 0) continue;
            rgba[i * 4 + 0] = pal[idx].r;
            rgba[i * 4 + 1] = pal[idx].g;
            rgba[i * 4 + 2] = pal[idx].b;
            rgba[i * 4 + 3] = 255u;
        }
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D, tex);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sp.width, sp.height, 0, GL_RGBA,
                        GL_UNSIGNED_BYTE, rgba.data());
    };

    upload_sprite(logo_rgba_tex_, assets.logo());
    for (std::size_t i = 0; i < 4; ++i) {
        upload_sprite(corner_rgba_tex_[i], assets.corners()[i]);
    }
    sprites_uploaded_ = true;
}

void IgnitionMenuRenderer::render_foreground_pass(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                                  i32 fb_w, i32 fb_h,
                                                  const IgnitionMenuRenderOptions& opts,
                                                  ForegroundOptions pass) {
    if (!gl_ || !prog_ || fb_w <= 0 || fb_h <= 0) return;

    const f32 sx = static_cast<f32>(ui_canvas_.w) / static_cast<f32>(kCanvasW);
    const f32 sy = static_cast<f32>(ui_canvas_.h) / static_cast<f32>(kCanvasH);
    const bool has_lft = (assets != nullptr && assets->loaded());

    batches_.clear();
    verts_.clear();

    // 1. Optional RGBA8 bands (overlay mode when assets are loaded)
    if (pass.draw_rgba_bands && has_lft && !merged_layer_.empty() && band_rgba_tex_) {
        const auto& pal = assets->menu_palette();
        band_rgba_.assign(static_cast<std::size_t>(kCanvasW) * kCanvasH * 4u, 0u);
        for (std::size_t i = 0; i < static_cast<std::size_t>(kCanvasW) * kCanvasH; ++i) {
            const u8 idx = merged_layer_[i];
            if (idx == 0) continue;
            band_rgba_[i * 4 + 0] = pal[idx].r;
            band_rgba_[i * 4 + 1] = pal[idx].g;
            band_rgba_[i * 4 + 2] = pal[idx].b;
            band_rgba_[i * 4 + 3] = band_rgba_alpha_for_index(idx);
        }
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D, band_rgba_tex_);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kCanvasW, kCanvasH, 0, GL_RGBA,
                        GL_UNSIGNED_BYTE, band_rgba_.data());

        begin_batch(band_rgba_tex_);
        push_quad(static_cast<f32>(ui_canvas_.x), static_cast<f32>(ui_canvas_.y),
                  static_cast<f32>(ui_canvas_.x + ui_canvas_.w),
                  static_cast<f32>(ui_canvas_.y + ui_canvas_.h), 0, 0, 1, 1, 1, 1, 1, 1, 1.0f);
        finish_quads();
    }

    // 2. Fallback beveled pill bands (pre-asset mode)
    if (pass.draw_fallback_bands && !fallback_bands_.empty()) {
        begin_batch(0);
        for (const auto& b : fallback_bands_) {
            const f32 x0 = static_cast<f32>(ui_canvas_.x) + b.x * sx;
            const f32 y0 = static_cast<f32>(ui_canvas_.y) + b.y * sy;
            const f32 x1 = x0 + b.w * sx;
            const f32 y1 = y0 + b.h * sy;
            const f32 r = b.blue ? (b.focused ? 0.14f : 0.08f) : (b.focused ? 0.78f : 0.56f);
            const f32 g = b.blue ? (b.focused ? 0.34f : 0.22f) : (b.focused ? 0.10f : 0.06f);
            const f32 bl = b.blue ? (b.focused ? 0.76f : 0.52f) : (b.focused ? 0.10f : 0.06f);
            const f32 a = b.enabled ? 0.86f : 0.55f;
            // Drop shadow
            push_quad(x0 + 2.0f, y0 + 2.0f, x1 + 2.0f, y1 + 2.0f, 0, 0, 1, 1, 0, 0, 0, 0.5f, 0.0f);
            // Outer white bevel
            push_quad(x0 - 1.5f, y0 - 1.5f, x1 + 1.5f, y1 + 1.5f, 0, 0, 1, 1, 0.92f, 0.92f, 0.92f,
                      a, 0.0f);
            // Body
            push_quad(x0, y0, x1, y1, 0, 0, 1, 1, r, g, bl, a, 0.0f);
        }
        finish_quads();
    }

    // 3. Optional RGBA logo & corners (overlay mode)
    if (pass.draw_rgba_logo && has_lft && opts.show_logo && logo_rgba_tex_) {
        ensure_rgba_sprites(*assets);
        const f32 x0 = static_cast<f32>(ui_canvas_.x) + static_cast<f32>(kLogoX) * sx;
        const f32 y0 = static_cast<f32>(ui_canvas_.y) + static_cast<f32>(kLogoY) * sy;
        const f32 x1 = x0 + static_cast<f32>(kLogoW) * sx;
        const f32 y1 = y0 + static_cast<f32>(kLogoH) * sy;
        begin_batch(logo_rgba_tex_);
        push_quad(x0, y0, x1, y1, 0, 0, 1, 1, 1, 1, 1, 1, 1.0f);
        finish_quads();
    }
    if (pass.draw_rgba_corners && has_lft && opts.show_corners) {
        ensure_rgba_sprites(*assets);
        const i32 cscale = std::max<i32>(1, static_cast<i32>(std::lround(fb_h / 240.0)));
        const f32 sz = static_cast<f32>(20 * cscale);
        const PixelRect box =
            (opts.backdrop_aspect == BackdropAspect::cover) ? PixelRect{0, 0, fb_w, fb_h} : ui_canvas_;
        for (int i = 0; i < 4; ++i) {
            if (!corner_rgba_tex_[i]) continue;
            const f32 cx = (i & 1) ? (static_cast<f32>(box.x + box.w) - sz) : static_cast<f32>(box.x);
            const f32 cy = (i & 2) ? (static_cast<f32>(box.y + box.h) - sz) : static_cast<f32>(box.y);
            begin_batch(corner_rgba_tex_[i]);
            push_quad(cx, cy, cx + sz, cy + sz, 0, 0, 1, 1, 1, 1, 1, 1, 1.0f);
            finish_quads();
        }
    }

    // 4. Stepped metallic/gold slider bars inside right blue bands
    if (pass.captions != Captions::notices && !sliders_.empty()) {
        begin_batch(0);
        for (const auto& sl : sliders_) {
            const f32 x0 = static_cast<f32>(ui_canvas_.x) + sl.x * sx;
            const f32 y0 = static_cast<f32>(ui_canvas_.y) + sl.y * sy;
            const f32 bw = sl.w * sx;
            const f32 bh = sl.h * sy;
            // Track frame
            push_quad(x0, y0, x0 + bw, y0 + bh, 0, 0, 1, 1, 0.05f, 0.07f, 0.12f, 0.92f, 0.0f);
            push_quad(x0 + 1.0f, y0 + 1.0f, x0 + bw - 1.0f, y0 + bh - 1.0f, 0, 0, 1, 1, 0.14f,
                      0.18f, 0.28f, 0.95f, 0.0f);
            // Stepped 10-segment fill bar
            constexpr int kSegs = 10;
            const f32 inner_w = bw - 4.0f;
            const f32 seg_gap = std::max(1.0f, std::floor(sx * 0.5f));
            const f32 seg_w = (inner_w - seg_gap * (kSegs - 1)) / kSegs;
            const int lit = static_cast<int>(std::lround(std::clamp(sl.value_t, 0.0f, 1.0f) * kSegs));
            for (int k = 0; k < kSegs; ++k) {
                const f32 sx0 = x0 + 2.0f + k * (seg_w + seg_gap);
                const bool on = (k < lit);
                const f32 r = on ? (sl.focused ? 1.0f : 0.85f) : 0.10f;
                const f32 g = on ? (sl.focused ? 0.82f : 0.62f) : 0.12f;
                const f32 b = on ? 0.16f : 0.18f;
                push_quad(sx0, y0 + 2.0f, sx0 + seg_w, y0 + bh - 2.0f, 0, 0, 1, 1, r, g, b,
                          sl.enabled ? 0.98f : 0.5f, 0.0f);
            }
        }
        finish_quads();
    }

    const MenuLayers frame{.canvas = ui_canvas_, .width = kCanvasW, .height = kCanvasH};
    for (const auto& cap : captions_) {
        if (cap.text.empty()) continue;
        if (pass.captions == Captions::body && cap.is_notice) continue;
        if (pass.captions == Captions::notices && !cap.is_notice) continue;
        if (pass.skip_indexed_lft && can_blit_lft_indexed(assets, cap.font, cap.text)) continue;
        append_text(fonts, frame, cap, opts.hd_fonts, opts.procedural_chrome ? assets : nullptr);
    }
    if (opts.extra_text && pass.captions != Captions::notices) {
        for (const auto& cap : *opts.extra_text) append_text(fonts, frame, cap, opts.hd_fonts);
    }
    draw_batches(fonts, fb_w, fb_h, opts.target_fbo, pass.indexed_wave);
}

void IgnitionMenuRenderer::begin_batch(GLuint tex) {
    if (batches_.empty() || batches_.back().tex != tex) {
        batches_.push_back({tex, verts_.size(), 0});
    }
}

void IgnitionMenuRenderer::finish_quads() {
    batches_.back().count = verts_.size() - batches_.back().first;
}

void IgnitionMenuRenderer::append_text(UiFontAtlas& fonts, const MenuLayers& frame,
                                       const MenuText& cap, bool beveled,
                                       const MenuAssetBundle* keyed) {
    const u16 px = fonts.menu_font_size(cap.font);
    const auto mode = cap.raw_lft ? frame.text_mode : TextMode::ui;
    f32 sx = static_cast<f32>(frame.canvas.w) / frame.width;
    f32 sy = static_cast<f32>(frame.canvas.h) / frame.height;
    f32 origin_x = static_cast<f32>(frame.canvas.x);
    f32 origin_y = static_cast<f32>(frame.canvas.y);
    f32 x = static_cast<f32>(cap.x);
    if (cap.centered && cap.fit.w <= 0) {
        const auto size = fonts.measure_text(cap.font, px, 0, 0, cap.text, mode);
        // Race and credits use integer division in the original indexed text pass.
        x -= beveled ? std::floor(size.width * 0.5f) : size.width * 0.5f;
    }
    glyph_scratch_.clear();
    fonts.layout_glyphs(cap.font, px, 0, x, static_cast<f32>(cap.y), cap.text,
                        glyph_scratch_, mode, beveled);
    if (cap.fit.w > 0 && cap.fit.h > 0 && !glyph_scratch_.empty()) {
        const auto& first = glyph_scratch_.front();
        // The fitted rectangle already specifies the final HD size on both axes.
        const f32 width = glyph_scratch_.back().x1 - first.x0;
        const f32 height = first.y1 - first.y0;
        if (width <= 0 || height <= 0) return;
        origin_x += cap.fit.x * sx;
        origin_y += cap.fit.y * sy;
        sx *= cap.fit.w / width;
        sy *= cap.fit.h / height;
        origin_x -= first.x0 * sx;
        origin_y -= first.y0 * sy;
    }
    for (auto q : glyph_scratch_) {
        if (!q.texture) continue;
        if (cap.clip_right > 0 && q.x1 > cap.clip_right) {
            if (q.x0 >= cap.clip_right) continue;
            q.u1 = std::lerp(q.u0, q.u1, (cap.clip_right - q.x0) / (q.x1 - q.x0));
            q.x1 = static_cast<f32>(cap.clip_right);
        }
        begin_batch(q.texture);
        const f32 gx0 = origin_x + q.x0 * sx;
        const f32 gy0 = origin_y + q.y0 * sy;
        const f32 gx1 = origin_x + q.x1 * sx;
        const f32 gy1 = origin_y + q.y1 * sy;
        if (keyed && q.texture == fonts.lft_texture() && !cap.is_notice &&
            cap.font <= UiFontId::lft_blue_grey) {
            // The retail glyphs include the band's solid fill. Keep the glass visible.
            const bool blue = cap.font >= UiFontId::lft_blue_lite;
            const auto& key = keyed->menu_palette()[blue ? 0xBC : 0xFD];
            push_quad(gx0, gy0, gx1, gy1, q.u0, q.v0, q.u1, q.v1, key.r / 255.0f,
                      key.g / 255.0f, key.b / 255.0f, 1.0f, 3.0f);
        } else {
            const bool is_bevel = (fonts.bevel_texture() != 0 && q.texture == fonts.bevel_texture());
            const f32 tr = is_bevel ? (cap.tint_r * cap.tint_a) : cap.tint_r;
            const f32 tg = is_bevel ? (cap.tint_g * cap.tint_a) : cap.tint_g;
            const f32 tb = is_bevel ? (cap.tint_b * cap.tint_a) : cap.tint_b;
            push_quad(gx0, gy0, gx1, gy1, q.u0, q.v0, q.u1, q.v1, tr, tg, tb, cap.tint_a,
                      q.is_rgba ? 1.0f : 2.0f);
        }
        finish_quads();
    }
}

void IgnitionMenuRenderer::render_text(const MenuLayers& frame, std::span<const MenuText> captions,
                                        GLuint indexed_wave) {
    if (!gl_ || !has_beveled_fonts() || frame.width <= 0 || frame.height <= 0 || captions.empty()) {
        return;
    }
    batches_.clear();
    verts_.clear();
    for (const auto& cap : captions) append_text(*text_fonts_, frame, cap, true);
    draw_batches(*text_fonts_, frame.fb_w, frame.fb_h, frame.target_fbo, indexed_wave);
}

void IgnitionMenuRenderer::render_premultiplied_sprites(const MenuLayers& frame,
                                                        std::span<const MenuSprite> sprites) {
    if (!gl_ || !prog_ || frame.fb_w <= 0 || frame.fb_h <= 0 || frame.width <= 0 ||
        frame.height <= 0 || frame.canvas.w <= 0 || frame.canvas.h <= 0 || sprites.empty()) {
        return;
    }
    batches_.clear();
    verts_.clear();
    const f32 sx = static_cast<f32>(frame.canvas.w) / static_cast<f32>(frame.width);
    const f32 sy = static_cast<f32>(frame.canvas.h) / static_cast<f32>(frame.height);
    const f32 canvas_h = static_cast<f32>(frame.height);
    for (const auto& sp : sprites) {
        if (!sp.texture || sp.w <= 0.0f || sp.h <= 0.0f) continue;
        const f32 clip_r = (sp.clip_right > 0)
                               ? std::min(static_cast<f32>(frame.width), static_cast<f32>(sp.clip_right))
                               : static_cast<f32>(frame.width);
        const f32 cx0 = std::max(sp.x, 0.0f);
        const f32 cx1 = std::min(sp.x + sp.w, clip_r);
        const f32 cy0 = std::max(sp.y, 0.0f);
        const f32 cy1 = std::min(sp.y + sp.h, canvas_h);
        if (cx1 <= cx0 || cy1 <= cy0) continue;
        const f32 u0 = (cx0 - sp.x) / sp.w;
        const f32 u1 = (cx1 - sp.x) / sp.w;
        const f32 v0 = (cy0 - sp.y) / sp.h;
        const f32 v1 = (cy1 - sp.y) / sp.h;
        const f32 gx0 = static_cast<f32>(frame.canvas.x) + cx0 * sx;
        const f32 gy0 = static_cast<f32>(frame.canvas.y) + cy0 * sy;
        const f32 gx1 = static_cast<f32>(frame.canvas.x) + cx1 * sx;
        const f32 gy1 = static_cast<f32>(frame.canvas.y) + cy1 * sy;
        begin_batch(sp.texture);
        push_quad(gx0, gy0, gx1, gy1, u0, v0, u1, v1, 1.0f, 1.0f, 1.0f, 1.0f, 4.0f);
        finish_quads();
    }
    if (verts_.empty() || batches_.empty()) return;

    gl_->BindFramebuffer(GL_FRAMEBUFFER, frame.target_fbo);
    gl_->Viewport(0, 0, frame.fb_w, frame.fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    gl_->UseProgram(prog_);
    gl_->Uniform2f(u_screen_, static_cast<f32>(frame.fb_w), static_cast<f32>(frame.fb_h));
    gl_->Uniform1i(u_tex_, 0);
    gl_->Uniform1i(u_wave_, 1);
    gl_->Uniform1i(u_has_wave_, 0);
    gl_->BindVertexArray(vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
                    verts_.data(), GL_STREAM_DRAW);
    for (const auto& b : batches_) draw_batch(b.tex, b.first, b.count);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    restore_gl_state();
}

void IgnitionMenuRenderer::draw_batches(UiFontAtlas& fonts, i32 fb_w, i32 fb_h,
                                         GLuint target_fbo, GLuint indexed_wave) {
    if (verts_.empty() || batches_.empty()) return;

    fonts.sync_gpu();
    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->UseProgram(prog_);
    gl_->Uniform2f(u_screen_, static_cast<f32>(fb_w), static_cast<f32>(fb_h));
    gl_->Uniform1i(u_tex_, 0);
    gl_->Uniform1i(u_wave_, 1);
    gl_->Uniform1i(u_has_wave_, indexed_wave != 0);
    if (indexed_wave) {
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D, indexed_wave);
        gl_->ActiveTexture(GL_TEXTURE0);
    }
    gl_->BindVertexArray(vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
                    verts_.data(), GL_STREAM_DRAW);

    const GLuint bevel_tex = fonts.bevel_texture();
    for (const auto& b : batches_) {
        const bool is_bevel = (bevel_tex != 0 && b.tex == bevel_tex);
        gl_->BlendFunc(is_bevel ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        draw_batch(b.tex, b.first, b.count);
    }
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (indexed_wave) {
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D, 0);
        gl_->ActiveTexture(GL_TEXTURE0);
    }
    restore_gl_state();
}

void IgnitionMenuRenderer::render_layers(const MenuLayers& frame) {
    const i32 fb_w = frame.fb_w, fb_h = frame.fb_h;
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    for (const auto& group : frame.groups) {
        if (group.rows.empty()) continue;
        capsules_.clear();
        for (const auto& row : group.rows) capsules_.push_back(SdfBandCapsule::from_row(row));
        proc_chrome_.draw_band_group(fb_w, fb_h, frame.canvas, frame.width, frame.height,
                                     capsules_, frame.target_fbo, 1.0f, group.clip_right);
    }
    if (frame.foreground) frame.foreground();
    if (frame.corners.w > 0 && frame.corners.h > 0) {
        f32 radius = frame.corners.h / 12.0f;
        if (frame.corner_radius_limit > 0) radius = std::min(radius, frame.corner_radius_limit);
        proc_chrome_.draw_corners(fb_w, fb_h, frame.corners, radius, frame.target_fbo);
    }
    for (const f32 progress : frame.waves) {
        proc_chrome_.draw_wave_mask(fb_w, fb_h, frame.wave_canvas, progress, frame.target_fbo);
    }
    if (frame.notices) frame.notices();
}

void IgnitionMenuRenderer::render_indexed_text(GlIndexedPipeline& pipeline, std::span<const u8> pixels,
                                                i32 width, i32 height, const PixelRect& canvas,
                                                i32 fb_w, i32 fb_h, GLuint target_fbo) {
    if (!gl_ || pixels.empty()) return;
    if (!text_slot_.tex) pipeline.init_overlay_slot(text_slot_);
    pipeline.upload_overlay_slot(text_slot_, pixels, width, height);
    pipeline.resolve({.dst_w = fb_w, .dst_h = fb_h, .canvas = canvas, .target_fbo = target_fbo,
                      .clear_target = false, .overlay = text_slot_});
}

void IgnitionMenuRenderer::render_procedural_menu(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                                  i32 fb_w, i32 fb_h,
                                                  const IgnitionMenuRenderOptions& opts,
                                                  const PixelRect& backdrop_canvas, bool overlay) {
    const MenuBandGroup groups[] = {
        {left_panels_}, {right_panels_}, {banner_panels_}, {header_left_panels_},
        {header_right_panels_}, {table_col_panels_[0]}, {table_col_panels_[1]},
        {table_col_panels_[2]}, {bottom_banner_panels_}, {tooltip_panels_},
    };
    const bool wave = opts.wave_active || opts.wave_progress > 0.0f;
    const bool corners = opts.show_corners && !(overlay && opts.paused_race_overlay);
    render_layers({
        .fb_w = fb_w, .fb_h = fb_h, .target_fbo = opts.target_fbo,
        .canvas = ui_canvas_, .width = kCanvasW, .height = kCanvasH,
        .groups = groups,
        .foreground = [&] {
            render_foreground_pass(fonts, assets, fb_w, fb_h, opts,
                                   {.draw_rgba_logo = overlay && !opts.paused_race_overlay,
                                    .captions = wave ? Captions::body : Captions::all});
        },
        .corners = corners ? backdrop_canvas : PixelRect{},
        .wave_canvas = backdrop_canvas,
        .waves = {&opts.wave_progress, wave ? 1u : 0u},
        .notices = [&] {
            if (wave && !opts.notice_text.empty()) {
                render_foreground_pass(fonts, assets, fb_w, fb_h, opts, {.captions = Captions::notices});
            }
        },
    });
}

bool IgnitionMenuRenderer::render_screen(GlIndexedPipeline& pipeline, HdMenuBackdrop& backdrop,
                                         MenuBandCompositor& bands, UiFontAtlas& fonts,
                                         const MenuAssetBundle* assets,
                                         const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                                         const IgnitionMenuRenderOptions& opts) {
    if (!gl_ || !prog_ || fb_w <= 0 || fb_h <= 0) return false;
    compute_layout(fonts, assets, menu, fb_w, fb_h, opts);

    const bool has_assets = (assets != nullptr && assets->loaded());
    if (!has_assets) {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, opts.target_fbo);
        gl_->Viewport(0, 0, fb_w, fb_h);
        gl_->Disable(GL_SCISSOR_TEST);
        gl_->Disable(GL_DEPTH_TEST);
        gl_->ClearColor(0.04f, 0.05f, 0.08f, 1.0f);
        gl_->Clear(GL_COLOR_BUFFER_BIT);
        backdrop.render_procedural_fallback(fb_w, fb_h, opts.target_fbo);
        if (opts.procedural_chrome) {
            render_procedural_menu(fonts, nullptr, fb_w, fb_h, opts, {0, 0, fb_w, fb_h}, false);
        } else {
            render_foreground_pass(fonts, nullptr, fb_w, fb_h, opts, {.draw_fallback_bands = true});
        }
        return true;
    }

    if (!opts.procedural_chrome && (!band_slot_valid_ || band_slot_owner_ != &pipeline)) {
        if (gl_) {
            if (band_slot_.tex) {
                gl_->DeleteTextures(1, &band_slot_.tex);
                band_slot_ = {};
            }
            if (text_slot_.tex) {
                gl_->DeleteTextures(1, &text_slot_.tex);
                text_slot_ = {};
            }
        }
        pipeline.init_overlay_slot(band_slot_);
        pipeline.init_overlay_slot(text_slot_);
        band_slot_owner_ = &pipeline;
        band_slot_valid_ = true;
    }

    const PixelRect backdrop_canvas = backdrop.compute_canvas(fb_w, fb_h, opts.backdrop_aspect);
    bool drew_backdrop = false;
    if (backdrop.assets_loaded()) {
        drew_backdrop = backdrop.render_indexed(pipeline, fb_w, fb_h, opts.backdrop_aspect,
                                                opts.backdrop_hd_pages, opts.glide);
    }
    if (!drew_backdrop) {
        if (!pipeline.begin_frame(fb_w, fb_h)) return false;
        pipeline.sync_palette(assets->menu_palette());
        pipeline.sync_luts({assets->menu_tab(), assets->canada_shd(), assets->menu_tab(),
                            assets->menu_tab()});
        pipeline.set_viewport_top_down({0, 0, fb_w, fb_h}, false);
        pipeline.clear_viewport(0, 0);
    }

    if (opts.show_logo) {
        const f32 sx = static_cast<f32>(ui_canvas_.w) / static_cast<f32>(kCanvasW);
        const f32 sy = static_cast<f32>(ui_canvas_.h) / static_cast<f32>(kCanvasH);
        const PixelRect logo_rect{
            ui_canvas_.x + static_cast<i32>(std::lround(static_cast<f32>(kLogoX) * sx)),
            ui_canvas_.y + static_cast<i32>(std::lround(static_cast<f32>(kLogoY) * sy)),
            static_cast<i32>(std::lround(static_cast<f32>(kLogoW) * sx)),
            static_cast<i32>(std::lround(static_cast<f32>(kLogoH) * sy)),
        };
        bands.composite_logo(pipeline, *assets, logo_rect, 3);
    }

    if (opts.before_bands_hook) {
        opts.before_bands_hook(pipeline, ui_canvas_);
    }

    GlIndexedPipeline::ResolveParams rparams{};
    rparams.dst_w = fb_w;
    rparams.dst_h = fb_h;
    rparams.canvas = backdrop_canvas;
    rparams.target_fbo = opts.target_fbo;
    rparams.clear_target = true;
    if (opts.procedural_chrome) {
        if (opts.after_captions_hook) opts.after_captions_hook(pipeline, ui_canvas_);
        pipeline.resolve(rparams);
        render_procedural_menu(fonts, assets, fb_w, fb_h, opts, backdrop_canvas, false);
        return true;
    }

    if (build_merged_band_layer(*assets) && !merged_layer_.empty()) {
        pipeline.draw_overlay_buffer(ui_canvas_, band_slot_, merged_layer_, kCanvasW, kCanvasH, 3);
    }

    // Composite all non-notice pure-.LFT captions via MENU.TAB BEFORE corners and iris wave.
    bool has_indexed_body_text = false;
    for (const auto& cap : captions_) {
        if (!cap.is_notice && !cap.text.empty() && can_blit_lft_indexed(assets, cap.font, cap.text)) {
            has_indexed_body_text = true;
            break;
        }
    }
    const bool hd_text = opts.hd_fonts && fonts.has_beveled_fonts();
    if (!hd_text && has_indexed_body_text) {
        text_layer_.assign(static_cast<std::size_t>(kCanvasW) * kCanvasH, 0u);
        for (const auto& cap : captions_) {
            if (!cap.is_notice && !cap.text.empty() &&
                can_blit_lft_indexed(assets, cap.font, cap.text)) {
                blit_lft_indexed(text_layer_, kCanvasW, kCanvasH,
                                 cap.x, cap.y, assets->lft_font(cap.font),
                                 cap.text, cap.centered);
            }
        }
        pipeline.draw_overlay_buffer(ui_canvas_, text_slot_, text_layer_, kCanvasW, kCanvasH, 3);
    }

    if (opts.after_captions_hook) {
        opts.after_captions_hook(pipeline, ui_canvas_);
    }

    if (opts.show_corners) {
        const PixelRect corner_box =
            (opts.backdrop_aspect == BackdropAspect::cover) ? PixelRect{0, 0, fb_w, fb_h} : ui_canvas_;
        const i32 cscale = std::max<i32>(1, static_cast<i32>(std::lround(fb_h / 240.0)));
        bands.composite_corners(pipeline, *assets, corner_box, cscale, 3);
    }

    const bool draw_wave = opts.wave_active || opts.wave_progress > 0.0f;
    const GLuint mask = draw_wave
        ? pipeline.draw_wave_overlay(backdrop_canvas, opts.wave_progress, hd_text) : 0;
    if (hd_text) {
        pipeline.resolve(rparams);
        render_foreground_pass(fonts, assets, fb_w, fb_h, opts,
                               {.captions = Captions::body, .indexed_wave = mask});
        if (!opts.notice_text.empty()) {
            render_foreground_pass(fonts, assets, fb_w, fb_h, opts, {.captions = Captions::notices});
        }
        return true;
    }

    // Notices draw over the completed wave transition (matching port/core/src/menu/draw.cpp).
    bool has_indexed_notice = false;
    for (const auto& cap : captions_) {
        if (cap.is_notice && !cap.text.empty() && can_blit_lft_indexed(assets, cap.font, cap.text)) {
            has_indexed_notice = true;
            break;
        }
    }
    if (has_indexed_notice) {
        text_layer_.assign(static_cast<std::size_t>(kCanvasW) * kCanvasH, 0u);
        for (const auto& cap : captions_) {
            if (cap.is_notice && !cap.text.empty() &&
                can_blit_lft_indexed(assets, cap.font, cap.text)) {
                blit_lft_indexed(text_layer_, kCanvasW, kCanvasH,
                                 cap.x, cap.y, assets->lft_font(cap.font),
                                 cap.text, cap.centered);
            }
        }
        pipeline.draw_overlay_buffer(ui_canvas_, text_slot_, text_layer_, kCanvasW, kCanvasH, 3);
    }

    pipeline.resolve(rparams);

    if (!(draw_wave && opts.wave_progress <= 0.01f)) {
        render_foreground_pass(fonts, assets, fb_w, fb_h, opts, {.skip_indexed_lft = true});
    }
    return true;
}

bool IgnitionMenuRenderer::render_overlay(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                          const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                                          const IgnitionMenuRenderOptions& opts) {
    if (!gl_ || !prog_ || fb_w <= 0 || fb_h <= 0) return false;
    compute_layout(fonts, assets, menu, fb_w, fb_h, opts);

    const bool has_assets = (assets != nullptr && assets->loaded());
    if (opts.procedural_chrome) {
        const PixelRect box =
            opts.backdrop_aspect == BackdropAspect::cover ? PixelRect{0, 0, fb_w, fb_h} : ui_canvas_;
        render_procedural_menu(fonts, assets, fb_w, fb_h, opts, box, true);
    } else if (has_assets) {
        (void)build_merged_band_layer(*assets);
        render_foreground_pass(fonts, assets, fb_w, fb_h, opts,
                               {.draw_rgba_bands = true,
                                .draw_rgba_logo = !opts.paused_race_overlay,
                                .draw_rgba_corners = !opts.paused_race_overlay});
    } else {
        render_foreground_pass(fonts, nullptr, fb_w, fb_h, opts, {.draw_fallback_bands = true});
    }
    return true;
}

MenuHitResult IgnitionMenuRenderer::hit_test(f32 fb_x, f32 fb_y) const noexcept {
    for (const auto& hr : hit_rects_) {
        if (hr.is_slider && point_in_rect(hr.slider_bar_rect, fb_x, fb_y)) {
            const f32 t = std::clamp(
                (fb_x - static_cast<f32>(hr.slider_bar_rect.x)) /
                    static_cast<f32>(std::max<i32>(1, hr.slider_bar_rect.w)),
                0.0f, 1.0f);
            return {hr.item_index, MenuHitZone::value_right, t};
        }
        if (hr.value_rect.w > 0 && point_in_rect(hr.value_left_half, fb_x, fb_y)) {
            return {hr.item_index, MenuHitZone::value_left, 0.0f};
        }
        if (hr.value_rect.w > 0 && point_in_rect(hr.value_right_half, fb_x, fb_y)) {
            return {hr.item_index, MenuHitZone::value_right, 0.0f};
        }
        if (hr.label_rect.w > 0 && point_in_rect(hr.label_rect, fb_x, fb_y)) {
            return {hr.item_index, MenuHitZone::label, 0.0f};
        }
        if (point_in_rect(hr.full_rect, fb_x, fb_y)) {
            return {hr.item_index, MenuHitZone::full, 0.0f};
        }
    }
    return {};
}

} // namespace rd::ui
