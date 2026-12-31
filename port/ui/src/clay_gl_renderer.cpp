#include <rd/ui/clay_gl_renderer.hpp>

#include <rd/core/gfx/menu_panel.hpp>
#include <rd/ui/procedural_chrome.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace rd::ui {
namespace {

const char* kClayVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in vec4 aColor;
layout (location = 3) in vec2 aRectSize;
layout (location = 4) in vec4 aRadii;
layout (location = 5) in vec4 aBorder;
layout (location = 6) in float aMode;

uniform vec2 uLayoutSize;

out vec2 vUv;
out vec4 vColor;
out vec2 vRectSize;
out vec4 vRadii;
out vec4 vBorder;
out float vMode;

void main() {
    vec2 ndc = vec2(
        (aPos.x / uLayoutSize.x) * 2.0 - 1.0,
        1.0 - (aPos.y / uLayoutSize.y) * 2.0
    );
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
    vRectSize = aRectSize;
    vRadii = aRadii;
    vBorder = aBorder;
    vMode = aMode;
}
)GLSL";

const char* kClayFrag = R"GLSL(#version 330 core
in vec2 vUv;
in vec4 vColor;
in vec2 vRectSize;
in vec4 vRadii;
in vec4 vBorder;
in float vMode;

uniform sampler2D uTex;

out vec4 FragColor;

float sdRoundedBox(vec2 p, vec2 b, vec4 r) {
    // r: x=topLeft, y=topRight, z=bottomRight, w=bottomLeft
    float rad = (p.x > 0.0) ? ((p.y > 0.0) ? r.z : r.y) : ((p.y > 0.0) ? r.w : r.x);
    rad = min(rad, min(b.x, b.y));
    vec2 q = abs(p) - b + rad;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - rad;
}

void main() {
    if (vMode > 2.5) {
        float alpha = texture(uTex, vUv).r;
        FragColor = vec4(vColor.rgb, vColor.a * alpha);
        return;
    }
    if (vMode > 1.5) {
        vec4 texel = texture(uTex, vUv);
        FragColor = texel * vColor;
        return;
    }
    if (vMode > 0.5) {
        // Per-side border with optional rounded corners
        vec2 halfSize = vRectSize * 0.5;
        vec2 localPx = vUv * vRectSize;
        vec2 p = localPx - halfSize;
        float dOuter = sdRoundedBox(p, halfSize, vRadii);
        if (dOuter > 0.5) discard;

        bool inLeft = localPx.x < vBorder.x;
        bool inRight = (vRectSize.x - localPx.x) < vBorder.y;
        bool inTop = localPx.y < vBorder.z;
        bool inBottom = (vRectSize.y - localPx.y) < vBorder.w;
        float maxRad = max(max(vRadii.x, vRadii.y), max(vRadii.z, vRadii.w));
        if (maxRad > 0.5) {
            float avgBw = max(max(vBorder.x, vBorder.y), max(vBorder.z, vBorder.w));
            vec2 innerHalf = max(vec2(0.0), halfSize - vec2(avgBw));
            vec4 innerRad = max(vec4(0.0), vRadii - vec4(avgBw));
            float dInner = sdRoundedBox(p, innerHalf, innerRad);
            float outerCov = clamp(0.5 - dOuter, 0.0, 1.0);
            float innerCov = clamp(dInner + 0.5, 0.0, 1.0);
            float cov = outerCov * innerCov;
            if (cov <= 0.001) discard;
            FragColor = vec4(vColor.rgb, vColor.a * cov);
            return;
        }
        if (!(inLeft || inRight || inTop || inBottom)) discard;
        FragColor = vColor;
        return;
    }

    // Mode 0: Solid / SDF rounded rectangle
    float maxRad = max(max(vRadii.x, vRadii.y), max(vRadii.z, vRadii.w));
    if (maxRad <= 0.5) {
        FragColor = vColor;
        return;
    }
    vec2 halfSize = vRectSize * 0.5;
    vec2 p = vUv * vRectSize - halfSize;
    float d = sdRoundedBox(p, halfSize, vRadii);
    float cov = clamp(0.5 - d, 0.0, 1.0);
    if (cov <= 0.001) discard;
    FragColor = vec4(vColor.rgb, vColor.a * cov);
}
)GLSL";

PixelRect clay_box_to_fb(const Clay_BoundingBox& bb, f32 layout_w, f32 layout_h, i32 fb_w,
                         i32 fb_h) noexcept {
    const f32 sx = (layout_w > 0.0f) ? (static_cast<f32>(fb_w) / layout_w) : 1.0f;
    const f32 sy = (layout_h > 0.0f) ? (static_cast<f32>(fb_h) / layout_h) : 1.0f;
    const i32 x0 = static_cast<i32>(std::lround(bb.x * sx));
    const i32 y0 = static_cast<i32>(std::lround(bb.y * sy));
    const i32 x1 = static_cast<i32>(std::lround((bb.x + bb.width) * sx));
    const i32 y1 = static_cast<i32>(std::lround((bb.y + bb.height) * sy));
    return PixelRect{x0, y0, std::max<i32>(0, x1 - x0), std::max<i32>(0, y1 - y0)};
}

void draw_chrome_pill(ProceduralChromeRenderer& chrome, const CustomCommand& cc,
                      const PixelRect& box, const PixelRect& clip, i32 fb_w, i32 fb_h,
                      GLuint target_fbo) {
    if (box.w <= 0 || box.h <= 0 || clip.w <= 0 || clip.h <= 0) return;
    // Fit the 22-unit capsule to the Clay box. Use the clip as the canvas so
    // the drop shadow can extend beyond the box without leaving the viewport.
    const f32 scale = 22.0f / box.h;
    const i32 w = std::max(1, static_cast<i32>(std::lround(clip.w * scale)));
    const i32 h = std::max(1, static_cast<i32>(std::lround(clip.h * scale)));
    const f32 sx = static_cast<f32>(w) / clip.w;
    const f32 sy = static_cast<f32>(h) / clip.h;
    const SdfBandCapsule pill{(box.x - clip.x) * sx + 13.0f,
                              (box.x - clip.x + box.w) * sx - 13.0f,
                              (box.y - clip.y + box.h * 0.5f) * sy, cc.pill_blue};
    chrome.draw_band_group(fb_w, fb_h, clip, w, h, {&pill, 1}, target_fbo, cc.tint.a / 255.0f);
}

} // namespace

ClayGlRenderer::~ClayGlRenderer() {
    shutdown();
}

bool ClayGlRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    prog_ = link_gl_program(*gl_, kClayVert, kClayFrag, error);
    if (!prog_) {
        shutdown();
        return false;
    }
    u_layout_ = gl_->GetUniformLocation(prog_, "uLayoutSize");
    u_tex_ = gl_->GetUniformLocation(prog_, "uTex");

    gl_->GenVertexArrays(1, &vao_);
    gl_->GenBuffers(1, &vbo_);
    gl_->BindVertexArray(vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);

    const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
    gl_->EnableVertexAttribArray(0);
    gl_->VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, x)));
    gl_->EnableVertexAttribArray(1);
    gl_->VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, u)));
    gl_->EnableVertexAttribArray(2);
    gl_->VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, r)));
    gl_->EnableVertexAttribArray(3);
    gl_->VertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, rect_w)));
    gl_->EnableVertexAttribArray(4);
    gl_->VertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, rad_tl)));
    gl_->EnableVertexAttribArray(5);
    gl_->VertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, bw_l)));
    gl_->EnableVertexAttribArray(6);
    gl_->VertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(offsetof(Vertex, mode)));

    gl_->BindVertexArray(0);
    gl_->BindBuffer(GL_ARRAY_BUFFER, 0);

    gl_->GenTextures(1, &grad_tex_);
    gl_->GenTextures(1, &logo_rgba_tex_);
    gl_->GenTextures(4, corner_rgba_tex_.data());
    gl_->GenTextures(1, &band_rgba_tex_);

    grad_uploaded_ = false;
    sprites_uploaded_ = false;
    band_tex_w_ = 0;
    band_tex_h_ = 0;
    return true;
}

void ClayGlRenderer::shutdown() {
    if (gl_) {
        if (prog_) gl_->DeleteProgram(prog_);
        if (vbo_) gl_->DeleteBuffers(1, &vbo_);
        if (vao_) gl_->DeleteVertexArrays(1, &vao_);
        if (grad_tex_) gl_->DeleteTextures(1, &grad_tex_);
        if (logo_rgba_tex_) gl_->DeleteTextures(1, &logo_rgba_tex_);
        if (corner_rgba_tex_[0]) gl_->DeleteTextures(4, corner_rgba_tex_.data());
        if (band_rgba_tex_) gl_->DeleteTextures(1, &band_rgba_tex_);
        gl_ = nullptr;
    }
    prog_ = vao_ = vbo_ = 0;
    grad_tex_ = logo_rgba_tex_ = band_rgba_tex_ = 0;
    corner_rgba_tex_ = {};
    grad_uploaded_ = false;
    grad_is_retail_ = false;
    sprites_uploaded_ = false;
    band_tex_w_ = 0;
    band_tex_h_ = 0;
    verts_.clear();
    scissor_stack_.clear();
    glyph_scratch_.clear();
    text_slices_.clear();
}

void ClayGlRenderer::invalidate_asset_cache() noexcept {
    grad_uploaded_ = false;
    sprites_uploaded_ = false;
}

void ClayGlRenderer::ensure_gradient_texture(const MenuAssetBundle* assets) {
    const bool want_retail = (assets != nullptr && assets->loaded());
    if (grad_uploaded_ && grad_is_retail_ == want_retail) return;

    MenuAssetBundle fallback_bundle;
    const auto& stops = assets ? assets->panel_fill_rgb() : fallback_bundle.panel_fill_rgb();
    std::array<u8, 24 * 4> rgba{};
    for (std::size_t i = 0; i < 24; ++i) {
        rgba[i * 4 + 0] = stops[i].r;
        rgba[i * 4 + 1] = stops[i].g;
        rgba[i * 4 + 2] = stops[i].b;
        rgba[i * 4 + 3] = 255u;
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, grad_tex_);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 24, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    bound_tex_ = grad_tex_;
    grad_uploaded_ = true;
    grad_is_retail_ = want_retail;
}

void ClayGlRenderer::ensure_rgba_sprites(const MenuAssetBundle* assets) {
    if (!assets || !assets->loaded() || sprites_uploaded_) return;
    const auto& pal = assets->menu_palette();

    auto upload_indexed_sprite = [&](GLuint tex, const IndexedSprite& sp) {
        if (sp.empty()) return;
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
        bound_tex_ = tex;
    };

    upload_indexed_sprite(logo_rgba_tex_, assets->logo());
    for (std::size_t i = 0; i < 4; ++i) {
        upload_indexed_sprite(corner_rgba_tex_[i], assets->corners()[i]);
    }
    sprites_uploaded_ = true;
}

GLuint ClayGlRenderer::upload_band_rgba(const CustomCommand& cc, const MenuAssetBundle& assets) {
    if (!cc.rows || cc.row_count == 0 || cc.logical_w <= 0 || cc.logical_h <= 0 ||
        cc.logical_w > 4096) {
        return 0;
    }
    const std::size_t n_px =
        static_cast<std::size_t>(cc.logical_w) * static_cast<std::size_t>(cc.logical_h);
    band_idx_scratch_.assign(n_px, 0u);
    std::vector<gfx::MenuPanel> panels;
    panels.reserve(cc.row_count);
    for (u32 i = 0; i < cc.row_count; ++i) {
        const auto& r = cc.rows[i];
        panels.push_back(gfx::MenuPanel{r.x, r.cell, r.width, r.offset, r.alternate ? 1 : 0});
    }
    if (!gfx::draw_menu_panels(band_idx_scratch_, cc.logical_w, assets.panel_tiles(), panels)) {
        return 0;
    }
    band_rgba_scratch_.assign(n_px * 4u, 0u);
    const auto& pal = assets.menu_palette();
    for (std::size_t i = 0; i < n_px; ++i) {
        const u8 idx = band_idx_scratch_[i];
        if (idx == 0) continue;
        band_rgba_scratch_[i * 4 + 0] = pal[idx].r;
        band_rgba_scratch_[i * 4 + 1] = pal[idx].g;
        band_rgba_scratch_[i * 4 + 2] = pal[idx].b;
        band_rgba_scratch_[i * 4 + 3] = 224u;
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, band_rgba_tex_);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (band_tex_w_ != cc.logical_w || band_tex_h_ != cc.logical_h) {
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cc.logical_w, cc.logical_h, 0, GL_RGBA,
                        GL_UNSIGNED_BYTE, band_rgba_scratch_.data());
        band_tex_w_ = cc.logical_w;
        band_tex_h_ = cc.logical_h;
    } else {
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cc.logical_w, cc.logical_h, GL_RGBA,
                           GL_UNSIGNED_BYTE, band_rgba_scratch_.data());
    }
    bound_tex_ = band_rgba_tex_;
    return band_rgba_tex_;
}

bool ClayGlRenderer::render_indexed_pass(Clay_RenderCommandArray cmds, GlIndexedPipeline& pipeline,
                                         MenuBandCompositor& bands, const MenuAssetBundle& assets,
                                         f32 layout_w, f32 layout_h, i32 fb_w, i32 fb_h) {
    if (!assets.loaded() || fb_w <= 0 || fb_h <= 0 || layout_w <= 0.0f || layout_h <= 0.0f) {
        return false;
    }

    for (int32_t i = 0; i < cmds.length; ++i) {
        const Clay_RenderCommand& cmd = cmds.internalArray[i];
        if (cmd.commandType != CLAY_RENDER_COMMAND_TYPE_CUSTOM || !cmd.renderData.custom.customData) {
            continue;
        }
        const auto* cc = static_cast<const CustomCommand*>(cmd.renderData.custom.customData);
        const PixelRect dst = clay_box_to_fb(cmd.boundingBox, layout_w, layout_h, fb_w, fb_h);
        switch (cc->kind) {
        case CustomKind::ignition_band_group:
            if (cc->rows && cc->row_count > 0) {
                bands.composite_bands(pipeline, assets, dst, cc->logical_w, cc->logical_h,
                                      std::span<const MenuBandRow>(cc->rows, cc->row_count),
                                      cc->lut_row);
            }
            break;
        case CustomKind::ignition_logo:
            bands.composite_logo(pipeline, assets, dst, cc->lut_row);
            break;
        case CustomKind::ignition_corners: {
            const i32 auto_scale =
                (cc->scale > 0) ? cc->scale
                                : std::max<i32>(1, static_cast<i32>(std::lround(fb_h / 240.0f)));
            bands.composite_corners(pipeline, assets, dst, auto_scale, cc->lut_row);
            break;
        }
        default:
            break;
        }
    }

    pipeline.disable_scissor();
    return true;
}

void ClayGlRenderer::flush_batch(f32 layout_w, f32 layout_h) {
    if (verts_.empty() || !gl_ || !prog_) return;
    gl_->UseProgram(prog_);
    gl_->Uniform2f(u_layout_, layout_w, layout_h);
    gl_->Uniform1i(u_tex_, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, bound_tex_);
    gl_->BindVertexArray(vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
                    verts_.data(), GL_STREAM_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size()));
    verts_.clear();
}

void ClayGlRenderer::set_batch_texture(GLuint tex, f32 layout_w, f32 layout_h) {
    if (tex != bound_tex_) {
        flush_batch(layout_w, layout_h);
        bound_tex_ = tex;
    }
}

void ClayGlRenderer::push_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1, f32 v1,
                               const Clay_Color& col, f32 mode, const Clay_CornerRadius& radii,
                               const Clay_BorderWidth& border) {
    const f32 r = col.r / 255.0f;
    const f32 g = col.g / 255.0f;
    const f32 b = col.b / 255.0f;
    const f32 a = col.a / 255.0f;
    const f32 rw = std::max(0.0f, x1 - x0);
    const f32 rh = std::max(0.0f, y1 - y0);
    const f32 bwl = static_cast<f32>(border.left);
    const f32 bwr = static_cast<f32>(border.right);
    const f32 bwt = static_cast<f32>(border.top);
    const f32 bwb = static_cast<f32>(border.bottom);

    const Vertex v_tl{x0, y0, u0, v0, r, g, b, a, rw, rh, radii.topLeft, radii.topRight,
                      radii.bottomRight, radii.bottomLeft, bwl, bwr, bwt, bwb, mode};
    const Vertex v_tr{x1, y0, u1, v0, r, g, b, a, rw, rh, radii.topLeft, radii.topRight,
                      radii.bottomRight, radii.bottomLeft, bwl, bwr, bwt, bwb, mode};
    const Vertex v_br{x1, y1, u1, v1, r, g, b, a, rw, rh, radii.topLeft, radii.topRight,
                      radii.bottomRight, radii.bottomLeft, bwl, bwr, bwt, bwb, mode};
    const Vertex v_bl{x0, y1, u0, v1, r, g, b, a, rw, rh, radii.topLeft, radii.topRight,
                      radii.bottomRight, radii.bottomLeft, bwl, bwr, bwt, bwb, mode};

    verts_.push_back(v_tl);
    verts_.push_back(v_tr);
    verts_.push_back(v_br);
    verts_.push_back(v_tl);
    verts_.push_back(v_br);
    verts_.push_back(v_bl);
}

void ClayGlRenderer::draw_ignition_card(const Clay_BoundingBox& bb, const CustomCommand& cc,
                                        const MenuAssetBundle* assets, f32 layout_w, f32 layout_h) {
    flush_batch(layout_w, layout_h);
    ensure_gradient_texture(assets);
    bound_tex_ = grad_tex_;

    // Base metallic vertical gradient fill (darkened for readable card contrast)
    Clay_Color fill = cc.tint;
    if (!cc.highlighted) {
        fill.r *= 0.32f;
        fill.g *= 0.34f;
        fill.b *= 0.42f;
    } else {
        fill.r *= 0.65f;
        fill.g *= 0.28f;
        fill.b *= 0.28f;
    }
    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f, fill, 2.0f);

    // Metallic bevel edges
    const f32 bv = std::max(1.0f, cc.bevel_px);
    const f32 alpha_scale = std::clamp(cc.tint.a / 255.0f, 0.0f, 1.0f);
    const Clay_Color hi{158.0f, 168.0f, 192.0f, 180.0f * alpha_scale};
    const Clay_Color lo{10.0f, 12.0f, 18.0f, 210.0f * alpha_scale};
    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bv, 0, 0, 1, 1, hi, 0.0f);
    push_quad(bb.x, bb.y, bb.x + bv, bb.y + bb.height, 0, 0, 1, 1, hi, 0.0f);
    push_quad(bb.x, bb.y + bb.height - bv, bb.x + bb.width, bb.y + bb.height, 0, 0, 1, 1, lo, 0.0f);
    push_quad(bb.x + bb.width - bv, bb.y, bb.x + bb.width, bb.y + bb.height, 0, 0, 1, 1, lo, 0.0f);

    if (cc.accent_left_bar) {
        const f32 bar_w = std::max(4.0f, bv * 2.5f);
        push_quad(bb.x, bb.y, bb.x + bar_w, bb.y + bb.height, 0, 0, 1, 1, cc.accent_color, 0.0f);
    }
}

void ClayGlRenderer::draw_ignition_pill(const Clay_BoundingBox& bb, const CustomCommand& cc,
                                        const MenuAssetBundle* assets, f32 layout_w, f32 layout_h) {
    if (bb.width <= 0.0f || bb.height <= 0.0f) return;

    if (assets && assets->loaded() && band_rgba_tex_) {
        flush_batch(layout_w, layout_h);
        const i32 s = std::max<i32>(1, cc.pill_scale);
        const i32 w = std::clamp<i32>(
            static_cast<i32>(std::lround(bb.width / static_cast<f32>(s))) - 30, 12, 640);
        const i32 pad_w = w + 96;
        constexpr i32 kPadH = 44;
        band_idx_scratch_.assign(static_cast<std::size_t>(pad_w) * kPadH, 0u);
        const gfx::MenuPanel panel{32, 0, w, 0, cc.pill_blue ? 1 : 0};
        if (gfx::draw_menu_panels(band_idx_scratch_, pad_w, assets->panel_tiles(),
                                  std::span<const gfx::MenuPanel>(&panel, 1))) {
            i32 min_x = pad_w, max_x = -1, min_y = kPadH, max_y = -1;
            for (i32 y = 0; y < kPadH; ++y) {
                const u8* row = band_idx_scratch_.data() + static_cast<std::size_t>(y) * pad_w;
                for (i32 x = 0; x < pad_w; ++x) {
                    if (row[x] != 0u) {
                        if (x < min_x) min_x = x;
                        if (x > max_x) max_x = x;
                        if (y < min_y) min_y = y;
                        if (y > max_y) max_y = y;
                    }
                }
            }
            if (max_x >= min_x && max_y >= min_y) {
                const i32 crop_w = max_x - min_x + 1;
                const i32 crop_h = max_y - min_y + 1;
                band_rgba_scratch_.assign(
                    static_cast<std::size_t>(crop_w) * static_cast<std::size_t>(crop_h) * 4u, 0u);
                const auto& pal = assets->menu_palette();
                for (i32 y = 0; y < crop_h; ++y) {
                    const u8* src =
                        band_idx_scratch_.data() +
                        static_cast<std::size_t>(min_y + y) * pad_w + min_x;
                    u8* dst = band_rgba_scratch_.data() +
                              static_cast<std::size_t>(y) * static_cast<std::size_t>(crop_w) * 4u;
                    for (i32 x = 0; x < crop_w; ++x) {
                        const u8 idx = src[x];
                        if (idx == 0u) continue;
                        u8 a = 228u;
                        if (idx >= 240u || idx == 229u) a = 250u;
                        else if (idx <= 5u) a = 150u;
                        dst[x * 4 + 0] = pal[idx].r;
                        dst[x * 4 + 1] = pal[idx].g;
                        dst[x * 4 + 2] = pal[idx].b;
                        dst[x * 4 + 3] = a;
                    }
                }
                gl_->ActiveTexture(GL_TEXTURE0);
                gl_->BindTexture(GL_TEXTURE_2D, band_rgba_tex_);
                gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
                gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, crop_w, crop_h, 0, GL_RGBA,
                                GL_UNSIGNED_BYTE, band_rgba_scratch_.data());
                band_tex_w_ = crop_w;
                band_tex_h_ = crop_h;
                bound_tex_ = band_rgba_tex_;
                push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f,
                          cc.tint, 2.0f);
                return;
            }
        }
    }

    // Pre-asset rounded Ignition chrome pill fallback
    const f32 alpha_scale = std::clamp(cc.tint.a / 255.0f, 0.0f, 1.0f);
    const f32 r_outer = bb.height * 0.5f;
    const f32 r_mid = std::max(1.0f, r_outer - 2.0f);
    const f32 r_in = std::max(1.0f, r_outer - 3.5f);
    const Clay_CornerRadius rad_outer{r_outer, r_outer, r_outer, r_outer};
    const Clay_CornerRadius rad_mid{r_mid, r_mid, r_mid, r_mid};
    const Clay_CornerRadius rad_in{r_in, r_in, r_in, r_in};
    push_quad(bb.x + 2.0f, bb.y + 2.0f, bb.x + bb.width + 2.0f, bb.y + bb.height + 2.0f, 0, 0, 1, 1,
              Clay_Color{0.0f, 0.0f, 0.0f, 140.0f * alpha_scale}, 0.0f, rad_outer);
    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0, 0, 1, 1,
              Clay_Color{245.0f, 245.0f, 245.0f, 245.0f * alpha_scale}, 0.0f, rad_outer);
    push_quad(bb.x + 2.0f, bb.y + 2.0f, bb.x + bb.width - 2.0f, bb.y + bb.height - 2.0f, 0, 0, 1, 1,
              Clay_Color{8.0f, 8.0f, 10.0f, 245.0f * alpha_scale}, 0.0f, rad_mid);
    const Clay_Color body = cc.pill_blue
                                ? Clay_Color{24.0f, 88.0f, 200.0f, 228.0f * alpha_scale}
                                : Clay_Color{181.0f, 16.0f, 16.0f, 228.0f * alpha_scale};
    push_quad(bb.x + 3.5f, bb.y + 3.5f, bb.x + bb.width - 3.5f, bb.y + bb.height - 3.5f, 0, 0, 1, 1,
              body, 0.0f, rad_in);
}

void ClayGlRenderer::draw_ignition_progress(const Clay_BoundingBox& bb, const CustomCommand& cc,
                                            f32 layout_w, f32 layout_h) {
    (void)layout_w;
    (void)layout_h;
    const Clay_CornerRadius rad{3.0f, 3.0f, 3.0f, 3.0f};
    const Clay_Color trough{12.0f, 15.0f, 22.0f, 236.0f};
    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0, 0, 1, 1, trough, 0.0f, rad);

    const f32 pad = 2.0f;
    const f32 inner_w = std::max(0.0f, bb.width - pad * 2.0f);
    const f32 inner_h = std::max(0.0f, bb.height - pad * 2.0f);
    if (inner_w > 0.0f && inner_h > 0.0f) {
        f32 fx0 = bb.x + pad;
        f32 fx1 = fx0 + inner_w * std::clamp(cc.fraction, 0.0f, 1.0f);
        if (cc.indeterminate) {
            const f32 seg_w = inner_w * 0.30f;
            const f32 t = std::fmod(std::max(0.0f, cc.phase), 1.0f);
            fx0 = bb.x + pad + t * (inner_w - seg_w);
            fx1 = fx0 + seg_w;
        }
        if (fx1 > fx0 + 0.5f) {
            const Clay_Color fill{192.0f, 38.0f, 38.0f, 255.0f};
            const Clay_Color gloss{255.0f, 208.0f, 42.0f, 128.0f};
            push_quad(fx0, bb.y + pad, fx1, bb.y + pad + inner_h, 0, 0, 1, 1, fill, 0.0f);
            push_quad(fx0, bb.y + pad, fx1, bb.y + pad + inner_h * 0.35f, 0, 0, 1, 1, gloss, 0.0f);
        }
    }

    const Clay_BorderWidth bw{1, 1, 1, 1, 0};
    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0, 0, 1, 1,
              Clay_Color{120.0f, 132.0f, 156.0f, 220.0f}, 1.0f, rad, bw);
}

void ClayGlRenderer::draw_band_group_rgba(const Clay_BoundingBox& bb, const CustomCommand& cc,
                                          const MenuAssetBundle* assets, f32 layout_w,
                                          f32 layout_h) {
    if (assets && assets->loaded()) {
        flush_batch(layout_w, layout_h);
        const GLuint tex = upload_band_rgba(cc, *assets);
        if (tex != 0) {
            bound_tex_ = tex;
            push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f,
                      Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}, 2.0f);
            return;
        }
    }

    // Pre-asset procedural fallback: stacked metallic Ignition bars
    if (cc.row_count == 0 || cc.logical_w <= 0 || cc.logical_h <= 0) return;
    flush_batch(layout_w, layout_h);
    ensure_gradient_texture(assets);
    bound_tex_ = grad_tex_;

    const f32 sx = bb.width / static_cast<f32>(cc.logical_w);
    const f32 sy = bb.height / static_cast<f32>(cc.logical_h);
    for (u32 i = 0; i < cc.row_count; ++i) {
        const auto& r = cc.rows[i];
        const f32 rx0 = bb.x + static_cast<f32>(r.x + 13) * sx;
        const f32 rx1 = rx0 + static_cast<f32>(r.width) * sx;
        const f32 ry0 = bb.y + static_cast<f32>(r.cell * 19 + r.offset + 10) * sy;
        const f32 ry1 = ry0 + 18.0f * sy;
        const bool is_focus = r.alternate || (static_cast<i32>(i) == cc.focused_row);
        const Clay_Color col = is_focus ? Clay_Color{215.0f, 52.0f, 52.0f, 224.0f}
                                        : Clay_Color{62.0f, 70.0f, 92.0f, 208.0f};
        push_quad(rx0, ry0, rx1, ry1, 0.0f, 0.0f, 1.0f, 1.0f, col, 2.0f);
        if (is_focus) {
            push_quad(rx0, ry0, rx0 + 5.0f, ry1, 0.0f, 0.0f, 1.0f, 1.0f,
                      Clay_Color{255.0f, 208.0f, 42.0f, 255.0f}, 0.0f);
        }
    }
}

void ClayGlRenderer::apply_scissor_top(i32 fb_w, i32 fb_h) {
    if (scissor_stack_.empty()) {
        gl_->Disable(GL_SCISSOR_TEST);
        return;
    }
    const PixelRect& r = scissor_stack_.back();
    const i32 gx = std::clamp(r.x, 0, fb_w);
    const i32 gy_top = std::clamp(r.y, 0, fb_h);
    const i32 gx1 = std::clamp(r.x + r.w, gx, fb_w);
    const i32 gy1 = std::clamp(r.y + r.h, gy_top, fb_h);
    const i32 gw = std::max<i32>(0, gx1 - gx);
    const i32 gh = std::max<i32>(0, gy1 - gy_top);
    const i32 gl_y = fb_h - gy1;
    gl_->Enable(GL_SCISSOR_TEST);
    gl_->Scissor(gx, gl_y, gw, gh);
}

void ClayGlRenderer::render_rgba_pass(Clay_RenderCommandArray cmds, UiFontAtlas& font_atlas,
                                      const MenuAssetBundle* assets, f32 layout_w, f32 layout_h,
                                      i32 fb_w, i32 fb_h, bool indexed_pass_done,
                                      GLuint target_fbo, ProceduralChromeRenderer* pill_chrome,
                                      bool hd_fonts) {
    if (!gl_ || !prog_ || fb_w <= 0 || fb_h <= 0 || layout_w <= 0.0f || layout_h <= 0.0f) {
        return;
    }

    // Pre-layout all text commands and sync GPU font atlases ONCE before issuing draw calls.
    // If the FreeType R8 atlas wrapped mid-pass, re-run once so all glyph UVs belong to the live page.
    for (int pass = 0; pass < 2; ++pass) {
        const u64 gen_before = font_atlas.ft_atlas_generation();
        glyph_scratch_.clear();
        text_slices_.assign(static_cast<std::size_t>(std::max<int32_t>(0, cmds.length)),
                            TextSlice{});
        for (int32_t i = 0; i < cmds.length; ++i) {
            const Clay_RenderCommand& cmd = cmds.internalArray[i];
            if (cmd.commandType != CLAY_RENDER_COMMAND_TYPE_TEXT) continue;
            const auto& td = cmd.renderData.text;
            const std::string_view sv =
                (td.stringContents.chars && td.stringContents.length > 0)
                    ? std::string_view(td.stringContents.chars,
                                       static_cast<std::size_t>(td.stringContents.length))
                    : std::string_view{};
            const UiFontId fid =
                (td.fontId < static_cast<u16>(UiFontId::count))
                    ? static_cast<UiFontId>(td.fontId)
                    : UiFontId::ui_sans;
            const std::size_t first = glyph_scratch_.size();
            font_atlas.layout_glyphs(fid, td.fontSize, td.letterSpacing, cmd.boundingBox.x,
                                     cmd.boundingBox.y, sv, glyph_scratch_, TextMode::ui, hd_fonts);
            text_slices_[static_cast<std::size_t>(i)] =
                TextSlice{first, glyph_scratch_.size() - first};
        }
        if (font_atlas.ft_atlas_generation() == gen_before) break;
    }
    font_atlas.sync_gpu();

    // Strict GL state hygiene on entry.
    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->ActiveTexture(GL_TEXTURE0);

    verts_.clear();
    scissor_stack_.clear();
    bound_tex_ = 0;

    for (int32_t i = 0; i < cmds.length; ++i) {
        const Clay_RenderCommand& cmd = cmds.internalArray[i];
        const Clay_BoundingBox& bb = cmd.boundingBox;

        switch (cmd.commandType) {
        case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
            const auto& rd_rect = cmd.renderData.rectangle;
            if (rd_rect.backgroundColor.a > 0.0f && bb.width > 0.0f && bb.height > 0.0f) {
                push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f,
                          rd_rect.backgroundColor, 0.0f, rd_rect.cornerRadius);
            }
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_BORDER: {
            const auto& bd = cmd.renderData.border;
            if (bd.color.a > 0.0f && bb.width > 0.0f && bb.height > 0.0f) {
                push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f,
                          bd.color, 1.0f, bd.cornerRadius, bd.width);
            }
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_TEXT: {
            const auto& td = cmd.renderData.text;
            const GLuint bevel_tex = font_atlas.bevel_texture();
            const TextSlice slice = text_slices_[static_cast<std::size_t>(i)];
            for (std::size_t k = 0; k < slice.count; ++k) {
                const GlyphQuad& gq = glyph_scratch_[slice.first + k];
                if (gq.texture == 0) continue;
                const bool is_bevel = (bevel_tex != 0 && gq.texture == bevel_tex);
                if (gq.texture != bound_tex_) {
                    flush_batch(layout_w, layout_h);
                    bound_tex_ = gq.texture;
                }
                gl_->BlendFunc(is_bevel ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                Clay_Color col = td.textColor;
                if (is_bevel) {
                    const f32 a = col.a / 255.0f;
                    col.r *= a;
                    col.g *= a;
                    col.b *= a;
                }
                push_quad(gq.x0, gq.y0, gq.x1, gq.y1, gq.u0, gq.v0, gq.u1, gq.v1, col,
                          gq.is_rgba ? 2.0f : 3.0f);
                if (is_bevel) {
                    flush_batch(layout_w, layout_h);
                    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                }
            }
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
            const auto& img = cmd.renderData.image;
            if (!img.imageData || bb.width <= 0.0f || bb.height <= 0.0f) break;
            const auto* ref = static_cast<const UiImageRef*>(img.imageData);
            if (ref->gl_texture == 0) break;
            Clay_Color tint = img.backgroundColor;
            if (tint.r == 0.0f && tint.g == 0.0f && tint.b == 0.0f && tint.a == 0.0f) {
                tint = Clay_Color{255.0f, 255.0f, 255.0f, 255.0f};
            }
            set_batch_texture(static_cast<GLuint>(ref->gl_texture), layout_w, layout_h);
            const f32 v0 = ref->flip_y ? ref->v1 : ref->v0;
            const f32 v1 = ref->flip_y ? ref->v0 : ref->v1;
            push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, ref->u0, v0, ref->u1, v1,
                      tint, 2.0f);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
            flush_batch(layout_w, layout_h);
            PixelRect next = clay_box_to_fb(bb, layout_w, layout_h, fb_w, fb_h);
            if (!scissor_stack_.empty()) {
                const PixelRect& cur = scissor_stack_.back();
                const i32 ix0 = std::max(cur.x, next.x);
                const i32 iy0 = std::max(cur.y, next.y);
                const i32 ix1 = std::min(cur.x + cur.w, next.x + next.w);
                const i32 iy1 = std::min(cur.y + cur.h, next.y + next.h);
                next = PixelRect{ix0, iy0, std::max<i32>(0, ix1 - ix0),
                                 std::max<i32>(0, iy1 - iy0)};
            }
            scissor_stack_.push_back(next);
            apply_scissor_top(fb_w, fb_h);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END: {
            flush_batch(layout_w, layout_h);
            if (!scissor_stack_.empty()) {
                scissor_stack_.pop_back();
            }
            apply_scissor_top(fb_w, fb_h);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_CUSTOM: {
            if (!cmd.renderData.custom.customData || bb.width <= 0.0f || bb.height <= 0.0f) break;
            const auto* cc = static_cast<const CustomCommand*>(cmd.renderData.custom.customData);
            switch (cc->kind) {
            case CustomKind::ignition_card:
                draw_ignition_card(bb, *cc, assets, layout_w, layout_h);
                break;
            case CustomKind::ignition_pill:
                if (pill_chrome) {
                    flush_batch(layout_w, layout_h);
                    const auto box = clay_box_to_fb(bb, layout_w, layout_h, fb_w, fb_h);
                    const auto clip = scissor_stack_.empty() ? PixelRect{0, 0, fb_w, fb_h}
                                                             : scissor_stack_.back();
                    draw_chrome_pill(*pill_chrome, *cc, box, clip, fb_w, fb_h, target_fbo);
                    // The chrome pass resets the target, blending and scissor.
                    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
                    gl_->Enable(GL_BLEND);
                    apply_scissor_top(fb_w, fb_h);
                } else {
                    draw_ignition_pill(bb, *cc, assets, layout_w, layout_h);
                }
                break;
            case CustomKind::ignition_progress:
                draw_ignition_progress(bb, *cc, layout_w, layout_h);
                break;
            case CustomKind::ignition_band_group:
                if (!indexed_pass_done) {
                    draw_band_group_rgba(bb, *cc, assets, layout_w, layout_h);
                }
                break;
            case CustomKind::ignition_logo:
                if (!indexed_pass_done && assets && assets->loaded() && !assets->logo().empty()) {
                    flush_batch(layout_w, layout_h);
                    ensure_rgba_sprites(assets);
                    bound_tex_ = logo_rgba_tex_;
                    push_quad(bb.x, bb.y, bb.x + bb.width, bb.y + bb.height, 0.0f, 0.0f, 1.0f, 1.0f,
                              Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}, 2.0f);
                }
                break;
            case CustomKind::ignition_corners:
                if (!indexed_pass_done && assets && assets->loaded()) {
                    flush_batch(layout_w, layout_h);
                    ensure_rgba_sprites(assets);
                    const f32 s =
                        (cc->scale > 0)
                            ? static_cast<f32>(cc->scale)
                            : std::max(1.0f, std::floor(layout_h / 240.0f));
                    const f32 sz = 20.0f * s;
                    for (int c = 0; c < 4; ++c) {
                        const f32 cx = (c & 1) ? (bb.x + bb.width - sz) : bb.x;
                        const f32 cy = (c & 2) ? (bb.y + bb.height - sz) : bb.y;
                        set_batch_texture(corner_rgba_tex_[static_cast<std::size_t>(c)], layout_w,
                                          layout_h);
                        push_quad(cx, cy, cx + sz, cy + sz, 0.0f, 0.0f, 1.0f, 1.0f,
                                  Clay_Color{255.0f, 255.0f, 255.0f, 255.0f}, 2.0f);
                    }
                }
                break;
            }
            break;
        }
        default:
            break;
        }
    }

    flush_batch(layout_w, layout_h);

    // Strict GL state hygiene on exit.
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_BLEND);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace rd::ui
