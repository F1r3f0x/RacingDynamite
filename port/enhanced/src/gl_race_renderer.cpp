#include <rd/enhanced/gl_race_renderer.hpp>

#include <rd/core/gfx/hud_layout.h>
#include <rd/core/gfx/hud_motion.h>
#include <rd/core/gfx/menu_panel.hpp>
#include <rd/core/gfx/transition.hpp>
#include <rd/core/results_c.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace rd::enhanced {
namespace {

constexpr std::array<u8, 7> kTrackBg = {189, 41, 121, 103, 114, 190, 229};
constexpr std::size_t kPauseLayerOffset = 0x25800;
constexpr std::size_t kPauseLayerBytes = 320 * 100;

u64 hash_sample(std::span<const u8> data) noexcept {
    u64 h = 14695981039346656037ull;
    h ^= static_cast<u64>(data.size());
    h *= 1099511628211ull;
    if (data.empty()) return h;
    const std::size_t step = std::max<std::size_t>(1, data.size() / 1024);
    for (std::size_t i = 0; i < data.size(); i += step) {
        h ^= data[i];
        h *= 1099511628211ull;
    }
    h ^= data.back();
    h *= 1099511628211ull;
    return h;
}

GLuint compile_shader(const GlApi& gl, GLenum type, const char* src, std::string* error) {
    const GLuint sh = gl.CreateShader(type);
    gl.ShaderSource(sh, 1, &src, nullptr);
    gl.CompileShader(sh);
    GLint ok = 0;
    gl.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetShaderInfoLog(sh, sizeof(log), nullptr, log);
            *error = std::string("GLSL compile error: ") + log;
        }
        gl.DeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint link_program(const GlApi& gl, const char* vs_src, const char* fs_src, std::string* error) {
    const GLuint vs = compile_shader(gl, GL_VERTEX_SHADER, vs_src, error);
    if (!vs) return 0;
    const GLuint fs = compile_shader(gl, GL_FRAGMENT_SHADER, fs_src, error);
    if (!fs) {
        gl.DeleteShader(vs);
        return 0;
    }
    const GLuint prog = gl.CreateProgram();
    gl.AttachShader(prog, vs);
    gl.AttachShader(prog, fs);
    gl.LinkProgram(prog);
    gl.DeleteShader(vs);
    gl.DeleteShader(fs);
    GLint ok = 0;
    gl.GetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetProgramInfoLog(prog, sizeof(log), nullptr, log);
            *error = std::string("GLSL link error: ") + log;
        }
        gl.DeleteProgram(prog);
        return 0;
    }
    return prog;
}

const char* kSceneVert = R"GLSL(#version 330 core
layout (location = 0) in vec4 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in int aMode;
layout (location = 3) in int aLutId;
layout (location = 4) in int aByteOffset;
layout (location = 5) in int aFlags;

out vec2 vUv;
flat out int vMode;
flat out int vLutId;
flat out int vByteOffset;
flat out int vFlags;

void main() {
    gl_Position = aPos;
    vUv = aUv;
    vMode = aMode;
    vLutId = aLutId;
    vByteOffset = aByteOffset;
    vFlags = aFlags;
}
)GLSL";

const char* kSceneFrag = R"GLSL(#version 330 core
in vec2 vUv;
flat in int vMode;
flat in int vLutId;
flat in int vByteOffset;
flat in int vFlags;

uniform usampler2DArray uSheets;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform int uTotalLayers;

layout (location = 0) out uvec2 FragOut;

uint sample_sheet_index(vec2 uv) {
    int tx = int(floor(uv.x)) & 255;
    int ty = int(floor(uv.y)) & 255;
    int addr = vByteOffset + (ty << 8) + tx;
    int layer = clamp(addr >> 16, 0, max(0, uTotalLayers - 1));
    return texelFetch(uSheets, ivec3(addr & 255, (addr >> 8) & 255, layer), 0).r;
}

void main() {
    if (vMode == 0) {
        uint colorIdx = uint(int(floor(vUv.y + 0.5)) & 255);
        FragOut = uvec2(colorIdx, uint(vFlags));
    } else if (vMode == 1) {
        int shadeIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        int colorIdx = int(floor(vUv.y + 0.5)) & 255;
        uint outIdx = texelFetch(uLuts, ivec3(shadeIdx, colorIdx, 0), 0).r;
        FragOut = uvec2(outIdx, uint(vFlags));
    } else if (vMode == 2) {
        uint idx = sample_sheet_index(vUv);
        FragOut = uvec2(idx, uint(vFlags));
    } else if (vMode == 3) {
        uint idx = sample_sheet_index(vUv);
        if (idx == 0u) discard;
        FragOut = uvec2(idx, uint(vFlags));
    } else if (vMode == 4) {
        uint srcIdx = sample_sheet_index(vUv);
        if (srcIdx == 0u) discard;
        uvec2 dst = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).rg;
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), int(srcIdx), clamp(vLutId, 0, 3)), 0).r;
        uint cov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragOut = uvec2(outIdx, cov);
    } else {
        int rowIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        uvec2 dst = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).rg;
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), rowIdx, clamp(vLutId, 0, 3)), 0).r;
        uint cov = (dst.g == 1u) ? 1u : (vFlags != 0 ? uint(vFlags) : dst.g);
        FragOut = uvec2(outIdx, cov);
    }
}
)GLSL";

const char* kQuadVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
out vec2 vUv;
void main() {
    vUv = aUv;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kSeamFrag = R"GLSL(#version 330 core
uniform usampler2D uSrcIdx;
uniform ivec4 uVpBounds;
uniform int uRadius;
layout (location = 0) out uvec2 FragOut;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    uvec2 cur = texelFetch(uSrcIdx, p, 0).rg;
    if (cur.g != 0u) {
        FragOut = cur;
        return;
    }
    const ivec2 dirs[4] = ivec2[4](ivec2(1, 0), ivec2(0, 1), ivec2(1, 1), ivec2(1, -1));
    int bestDist = 9999;
    uint bestIdx = cur.r;
    bool sealed = false;
    for (int a = 0; a < 4; ++a) {
        ivec2 d = dirs[a];
        int dPos = 0;
        uint idxPos = 0u;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p + d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dPos = s; idxPos = v.r; break; }
        }
        if (dPos == 0) continue;
        int dNeg = 0;
        uint idxNeg = 0u;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p - d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dNeg = s; idxNeg = v.r; break; }
        }
        if (dNeg == 0) continue;
        int total = dPos + dNeg;
        if (total < bestDist) {
            bestDist = total;
            bestIdx = (dPos <= dNeg) ? idxPos : idxNeg;
            sealed = true;
        }
    }
    FragOut = sealed ? uvec2(bestIdx, 1u) : cur;
}
)GLSL";

const char* kOverlayFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uTex;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform int uLutRow;
layout (location = 0) out uvec2 FragOut;
void main() {
    ivec2 sz = textureSize(uTex, 0);
    ivec2 p = clamp(ivec2(vUv * vec2(sz)), ivec2(0), sz - ivec2(1));
    uint srcIdx = texelFetch(uTex, p, 0).r;
    if (srcIdx == 0u) discard;
    uint dstIdx = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).r;
    uint outIdx = texelFetch(uLuts, ivec3(int(dstIdx), int(srcIdx), clamp(uLutRow, 0, 3)), 0).r;
    FragOut = uvec2(outIdx, 2u);
}
)GLSL";

const char* kWaveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uGrad;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform vec2 uCanvas;
uniform float uProgress;
layout (location = 0) out uvec2 FragOut;
void main() {
    float px = vUv.x * uCanvas.x;
    float py = (1.0 - vUv.y) * uCanvas.y;
    float scaleH = uCanvas.y / 200.0;
    float radius = 4.0 * uProgress * scaleH;
    float halfH = uCanvas.y * 0.5;
    float halfW = uCanvas.x * 0.5;
    float lower = halfH - radius;
    float shift = 0.0;
    if (radius > 0.001 && py > lower && py < halfH + radius) {
        float norm = clamp(((py - lower) / (2.0 * radius) - 0.5) * 2.0, -1.0, 1.0);
        float arc = asin(norm);
        shift = max(0.0, cos(arc) * 0.75 * radius * (uCanvas.x / max(1.0, uCanvas.y)));
    }
    if (shift > halfW + 4.0 * scaleH) discard;
    int rowIdx = clamp(int(shift * (400.0 / max(1.0, halfW))), 0, 404);
    int colIdx = clamp(int(400.0 + (px - halfW) * (400.0 / max(1.0, halfW))), 0, 799);
    uint lighting = texelFetch(uGrad, ivec2(colIdx, rowIdx), 0).r;
    uint dstIdx = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).r;
    uint outIdx = texelFetch(uLuts, ivec3(int(dstIdx), int(lighting), 3), 0).r;
    FragOut = uvec2(outIdx, 2u);
}
)GLSL";

const char* kResolveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uIdxTex;
uniform sampler2D uPalette;
uniform ivec2 uSrcSize;
uniform ivec4 uCanvasGl;
uniform ivec2 uDividerX;
uniform int uFilterLinear;
out vec4 FragColor;

vec3 sample_resolved(ivec2 p) {
    if (p.x < uCanvasGl.x || p.x >= uCanvasGl.z || p.y < uCanvasGl.y || p.y >= uCanvasGl.w) {
        return vec3(0.0);
    }
    if (p.x >= uDividerX.x && p.x < uDividerX.y) {
        return vec3(0.0);
    }
    uint idx = texelFetch(uIdxTex, p, 0).r;
    return texelFetch(uPalette, ivec2(int(idx), 0), 0).rgb;
}

void main() {
    if (uFilterLinear == 0) {
        ivec2 p = clamp(ivec2(floor(vUv * vec2(uSrcSize))), ivec2(0), uSrcSize - ivec2(1));
        FragColor = vec4(sample_resolved(p), 1.0);
    } else {
        vec2 tc = vUv * vec2(uSrcSize) - vec2(0.5);
        ivec2 p0 = clamp(ivec2(floor(tc)), ivec2(0), uSrcSize - ivec2(1));
        ivec2 p1 = min(p0 + ivec2(1), uSrcSize - ivec2(1));
        vec2 f = clamp(tc - floor(tc), vec2(0.0), vec2(1.0));
        vec3 c00 = sample_resolved(p0);
        vec3 c10 = sample_resolved(ivec2(p1.x, p0.y));
        vec3 c01 = sample_resolved(ivec2(p0.x, p1.y));
        vec3 c11 = sample_resolved(p1);
        FragColor = vec4(mix(mix(c00, c10, f.x), mix(c01, c11, f.x), f.y), 1.0);
    }
}
)GLSL";

i32 polygon_vertex_count(u8 opcode) noexcept {
    switch (opcode) {
    case 1:
    case 2:
    case 7:
    case 8: return 1;
    case 11:
    case 12:
    case 13: return 2;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23: return 3;
    default: return 0;
    }
}

void apply_primitive_material_bias(i32& depth, i16 material) noexcept {
    if (material >= 100) {
        depth -= (material == 210) ? 84 : 92;
    }
}

i32 select_hud_tier(const RaceRasterTables& r, i32 vw, i32 vh) noexcept {
    if (vw >= 640 && vh >= 480 && !r.wide_panel.empty() && !r.wide_gears.empty()) return 2;
    if (vw >= 400 && vh >= 300 && !r.normal_panel.empty()) return 1;
    return 0;
}

std::span<const u8> hud_sheet_for_tier(const RaceRasterTables& r, i32 tier) noexcept {
    if (tier == 2) return r.wide_panel;
    if (tier == 1) return r.normal_panel;
    return r.small_panel;
}

void blit_identity(i32 width, i32 height, std::span<u8> dst, std::span<const u8> sheet, i32 pitch,
                   i32 sx, i32 sy, i32 w, i32 h, i32 x, i32 y) noexcept {
    if (width <= 0 || height <= 0 || sx < 0 || sy < 0 || w <= 0 || h <= 0 || pitch <= 0 ||
        sx + w > pitch || static_cast<std::size_t>((sy + h - 1) * pitch + sx + w) > sheet.size() ||
        dst.size() < static_cast<std::size_t>(width) * height) {
        return;
    }
    const i32 j0 = std::max(0, -y);
    const i32 j1 = std::min(h, height - y);
    const i32 k0 = std::max(0, -x);
    const i32 k1 = std::min(w, width - x);
    for (i32 j = j0; j < j1; ++j) {
        const u8* src_row = sheet.data() + static_cast<std::size_t>(sy + j) * pitch + sx;
        u8* dst_row = dst.data() + static_cast<std::size_t>(y + j) * width + x;
        for (i32 k = k0; k < k1; ++k) {
            const u8 px = src_row[k];
            if (px != 0) dst_row[k] = px;
        }
    }
}

void blit_hud_rect(i32 width, i32 height, std::span<u8> dst, std::span<const u8> sheet,
                   const RdHudLayout& layout, i32 rect_idx, i32 x, i32 y) noexcept {
    const i32* r = layout.rectangles + 4 * rect_idx;
    blit_identity(width, height, dst, sheet, layout.pitch, r[0], r[1], r[2], r[3], x, y);
}

void draw_text_readonly(gfx::FontSystem& fonts, const gfx::SpriteAtlas& sprites,
                        gfx::Renderer2D& renderer, std::string_view text, i32 font_id, i32 x,
                        i32 y, i32 align) {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= fonts.fonts.size()) return;
    auto& slot = fonts.fonts[font_id];
    const auto saved = slot.alignment;
    slot.alignment = align;
    fonts.draw_text(sprites, renderer, text, font_id, x, y);
    slot.alignment = saved;
}

RectI fit_rect_centered(const RectI& outer, i32 src_w, i32 src_h) noexcept {
    if (outer.w <= 0 || outer.h <= 0 || src_w <= 0 || src_h <= 0) return outer;
    const i32 int_scale = std::min(outer.w / src_w, outer.h / src_h);
    i32 dw, dh;
    if (int_scale >= 1) {
        dw = src_w * int_scale;
        dh = src_h * int_scale;
    } else {
        const f64 s = std::min(static_cast<f64>(outer.w) / src_w,
                               static_cast<f64>(outer.h) / src_h);
        dw = std::max(1, static_cast<i32>(std::lround(src_w * s)));
        dh = std::max(1, static_cast<i32>(std::lround(src_h * s)));
    }
    return {outer.x + (outer.w - dw) / 2, outer.y + (outer.h - dh) / 2, dw, dh};
}

} // namespace

GlRaceRenderer::~GlRaceRenderer() {
    shutdown();
}

void GlRaceRenderer::shutdown() {
    if (!gl_) return;
    if (idx_fbo_) gl_->DeleteFramebuffers(1, &idx_fbo_);
    if (idx_tex_) gl_->DeleteTextures(1, &idx_tex_);
    if (snap_fbo_) gl_->DeleteFramebuffers(1, &snap_fbo_);
    if (snap_tex_) gl_->DeleteTextures(1, &snap_tex_);
    if (sheets_tex_) gl_->DeleteTextures(1, &sheets_tex_);
    if (palette_tex_) gl_->DeleteTextures(1, &palette_tex_);
    if (luts_tex_) gl_->DeleteTextures(1, &luts_tex_);
    for (auto& s : hud_bg_tex_) delete_overlay_slot(s);
    for (auto& s : hud_fg_tex_) delete_overlay_slot(s);
    for (auto& s : corner_tex_) delete_overlay_slot(s);
    delete_overlay_slot(misc_overlay_tex_);
    if (wave_tex_) gl_->DeleteTextures(1, &wave_tex_);

    if (scene_vbo_) gl_->DeleteBuffers(1, &scene_vbo_);
    if (scene_vao_) gl_->DeleteVertexArrays(1, &scene_vao_);
    if (scene_prog_) gl_->DeleteProgram(scene_prog_);

    if (seam_vbo_) gl_->DeleteBuffers(1, &seam_vbo_);
    if (seam_vao_) gl_->DeleteVertexArrays(1, &seam_vao_);
    if (seam_prog_) gl_->DeleteProgram(seam_prog_);

    if (overlay_vbo_) gl_->DeleteBuffers(1, &overlay_vbo_);
    if (overlay_vao_) gl_->DeleteVertexArrays(1, &overlay_vao_);
    if (overlay_prog_) gl_->DeleteProgram(overlay_prog_);

    if (wave_vbo_) gl_->DeleteBuffers(1, &wave_vbo_);
    if (wave_vao_) gl_->DeleteVertexArrays(1, &wave_vao_);
    if (wave_prog_) gl_->DeleteProgram(wave_prog_);

    if (resolve_vbo_) gl_->DeleteBuffers(1, &resolve_vbo_);
    if (resolve_vao_) gl_->DeleteVertexArrays(1, &resolve_vao_);
    if (resolve_prog_) gl_->DeleteProgram(resolve_prog_);

    idx_fbo_ = idx_tex_ = snap_fbo_ = snap_tex_ = 0;
    idx_w_ = idx_h_ = 0;
    sheets_tex_ = palette_tex_ = luts_tex_ = 0;
    wave_tex_ = 0;
    corners_cached_ = false;
    hud_bg_keys_ = {};
    hud_fg_keys_ = {};
    total_layers_ = 0;
    palette_valid_ = false;
    scissor_enabled_ = false;
    sheet_cache_.clear();
    sheet_base_bytes_.clear();
    lut_cache_ = {};
    scene_vbo_ = scene_vao_ = scene_prog_ = 0;
    seam_vbo_ = seam_vao_ = seam_prog_ = 0;
    overlay_vbo_ = overlay_vao_ = overlay_prog_ = 0;
    wave_vbo_ = wave_vao_ = wave_prog_ = 0;
    resolve_vbo_ = resolve_vao_ = resolve_prog_ = 0;
    gl_ = nullptr;
}

bool GlRaceRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    api.GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &max_array_layers_);
    if (max_array_layers_ < 4) max_array_layers_ = 256;

    // Scene 3D program
    scene_prog_ = link_program(api, kSceneVert, kSceneFrag, error);
    if (!scene_prog_) return false;
    scene_u_sheets_ = api.GetUniformLocation(scene_prog_, "uSheets");
    scene_u_luts_ = api.GetUniformLocation(scene_prog_, "uLuts");
    scene_u_dst_idx_ = api.GetUniformLocation(scene_prog_, "uDstIdx");
    scene_u_total_layers_ = api.GetUniformLocation(scene_prog_, "uTotalLayers");

    api.GenVertexArrays(1, &scene_vao_);
    api.GenBuffers(1, &scene_vbo_);
    api.BindVertexArray(scene_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, scene_vbo_);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(SceneVertex),
                            reinterpret_cast<const void*>(offsetof(SceneVertex, x)));
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SceneVertex),
                            reinterpret_cast<const void*>(offsetof(SceneVertex, u)));
    api.EnableVertexAttribArray(2);
    api.VertexAttribIPointer(2, 1, GL_INT, sizeof(SceneVertex),
                             reinterpret_cast<const void*>(offsetof(SceneVertex, mode)));
    api.EnableVertexAttribArray(3);
    api.VertexAttribIPointer(3, 1, GL_INT, sizeof(SceneVertex),
                             reinterpret_cast<const void*>(offsetof(SceneVertex, lut_id)));
    api.EnableVertexAttribArray(4);
    api.VertexAttribIPointer(4, 1, GL_INT, sizeof(SceneVertex),
                             reinterpret_cast<const void*>(offsetof(SceneVertex, byte_offset)));
    api.EnableVertexAttribArray(5);
    api.VertexAttribIPointer(5, 1, GL_INT, sizeof(SceneVertex),
                             reinterpret_cast<const void*>(offsetof(SceneVertex, flags)));

    auto make_quad_vao = [&](GLuint& vao, GLuint& vbo) {
        api.GenVertexArrays(1, &vao);
        api.GenBuffers(1, &vbo);
        api.BindVertexArray(vao);
        api.BindBuffer(GL_ARRAY_BUFFER, vbo);
        api.BufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(f32), nullptr, GL_DYNAMIC_DRAW);
        api.EnableVertexAttribArray(0);
        api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32), nullptr);
        api.EnableVertexAttribArray(1);
        api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32),
                                reinterpret_cast<const void*>(2 * sizeof(f32)));
    };

    // Enclosed-crack seam-seal program
    seam_prog_ = link_program(api, kQuadVert, kSeamFrag, error);
    if (!seam_prog_) return false;
    seam_u_src_idx_ = api.GetUniformLocation(seam_prog_, "uSrcIdx");
    seam_u_vp_bounds_ = api.GetUniformLocation(seam_prog_, "uVpBounds");
    seam_u_radius_ = api.GetUniformLocation(seam_prog_, "uRadius");
    make_quad_vao(seam_vao_, seam_vbo_);

    // Indexed 2D overlay program
    overlay_prog_ = link_program(api, kQuadVert, kOverlayFrag, error);
    if (!overlay_prog_) return false;
    overlay_u_tex_ = api.GetUniformLocation(overlay_prog_, "uTex");
    overlay_u_luts_ = api.GetUniformLocation(overlay_prog_, "uLuts");
    overlay_u_dst_idx_ = api.GetUniformLocation(overlay_prog_, "uDstIdx");
    overlay_u_lut_row_ = api.GetUniformLocation(overlay_prog_, "uLutRow");
    make_quad_vao(overlay_vao_, overlay_vbo_);

    // Wave transition program
    wave_prog_ = link_program(api, kQuadVert, kWaveFrag, error);
    if (!wave_prog_) return false;
    wave_u_grad_ = api.GetUniformLocation(wave_prog_, "uGrad");
    wave_u_luts_ = api.GetUniformLocation(wave_prog_, "uLuts");
    wave_u_dst_idx_ = api.GetUniformLocation(wave_prog_, "uDstIdx");
    wave_u_canvas_ = api.GetUniformLocation(wave_prog_, "uCanvas");
    wave_u_progress_ = api.GetUniformLocation(wave_prog_, "uProgress");
    make_quad_vao(wave_vao_, wave_vbo_);

    // Final resolve + aspect-fit blit program
    resolve_prog_ = link_program(api, kQuadVert, kResolveFrag, error);
    if (!resolve_prog_) return false;
    resolve_u_idx_tex_ = api.GetUniformLocation(resolve_prog_, "uIdxTex");
    resolve_u_palette_ = api.GetUniformLocation(resolve_prog_, "uPalette");
    resolve_u_src_size_ = api.GetUniformLocation(resolve_prog_, "uSrcSize");
    resolve_u_canvas_gl_ = api.GetUniformLocation(resolve_prog_, "uCanvasGl");
    resolve_u_divider_x_ = api.GetUniformLocation(resolve_prog_, "uDividerX");
    resolve_u_filter_linear_ = api.GetUniformLocation(resolve_prog_, "uFilterLinear");
    make_quad_vao(resolve_vao_, resolve_vbo_);

    // Create textures
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);

    api.GenTextures(1, &sheets_tex_);
    api.BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    std::vector<u8> zero_layer(65536, 0);
    api.TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, 1, 0, GL_RED_INTEGER,
                   GL_UNSIGNED_BYTE, zero_layer.data());
    total_layers_ = 1;

    api.GenTextures(1, &palette_tex_);
    api.BindTexture(GL_TEXTURE_2D, palette_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   palette_rgba_.data());

    // Precompute identity fallback LUT: lut[(s << 8) | d] = d
    lut_identity_.resize(65536);
    for (u32 s = 0; s < 256; ++s) {
        for (u32 d = 0; d < 256; ++d) {
            lut_identity_[(s << 8) | d] = static_cast<u8>(d);
        }
    }

    api.GenTextures(1, &luts_tex_);
    api.BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, 4, 0, GL_RED_INTEGER,
                   GL_UNSIGNED_BYTE, nullptr);
    for (GLint layer = 0; layer < 4; ++layer) {
        api.TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, 256, 256, 1, GL_RED_INTEGER,
                          GL_UNSIGNED_BYTE, lut_identity_.data());
    }

    for (auto& s : hud_bg_tex_) init_overlay_slot(s);
    for (auto& s : hud_fg_tex_) init_overlay_slot(s);
    for (auto& s : corner_tex_) init_overlay_slot(s);
    init_overlay_slot(misc_overlay_tex_);
    corners_cached_ = false;
    hud_bg_keys_ = {};
    hud_fg_keys_ = {};

    api.GenTextures(1, &wave_tex_);
    api.BindTexture(GL_TEXTURE_2D, wave_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    const auto grad = gfx::wave_gradient();
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, 800, 405, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                   grad.data());

    // Identity lookup table for read-only software sprite/text composition:
    // source index 0 leaves destination untouched; non-zero writes exact source index.
    id_lut_.resize(65536);
    for (u32 s = 0; s < 256; ++s) {
        for (u32 d = 0; d < 256; ++d) {
            id_lut_[(s << 8) | d] = static_cast<u8>(s ? s : d);
        }
    }

    api.BindVertexArray(0);
    return true;
}

void GlRaceRenderer::sync_sheets(const gfx::LisaTextures& textures) {
    const std::size_t count = textures.sheets.size();
    bool needs_realloc = (count != sheet_cache_.size());
    i32 needed_layers = 0;

    if (!needs_realloc) {
        for (std::size_t i = 0; i < count; ++i) {
            const auto span = textures.sheets[i].mip_level(0);
            const i32 layers = span.empty() ? 0 : static_cast<i32>((span.size() + 65535) / 65536);
            if (layers != sheet_cache_[i].layer_count) {
                needs_realloc = true;
                break;
            }
            needed_layers += layers;
        }
    }
    if (needs_realloc) {
        sheet_cache_.assign(count, {});
        sheet_base_bytes_.assign(count, 0);
        needed_layers = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const auto span = textures.sheets[i].mip_level(0);
            const i32 layers = span.empty() ? 0 : static_cast<i32>((span.size() + 65535) / 65536);
            sheet_cache_[i].base_layer = needed_layers;
            sheet_cache_[i].layer_count = layers;
            sheet_base_bytes_[i] = needed_layers * 65536;
            needed_layers += layers;
        }
        const i32 alloc_layers = std::clamp<i32>(needed_layers, 1, max_array_layers_);
        sheet_staging_.assign(static_cast<std::size_t>(alloc_layers) * 65536, 0);
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
        gl_->TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, alloc_layers, 0, GL_RED_INTEGER,
                        GL_UNSIGNED_BYTE, sheet_staging_.data());
        total_layers_ = alloc_layers;
    }

    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    for (std::size_t i = 0; i < count; ++i) {
        const auto span = textures.sheets[i].mip_level(0);
        auto& entry = sheet_cache_[i];
        if (span.empty() || entry.layer_count <= 0) continue;
        if (entry.base_layer >= total_layers_) continue;
        const i32 upload_layers = std::min(entry.layer_count, total_layers_ - entry.base_layer);
        const u64 h = hash_sample(span);
        if (!needs_realloc && entry.ptr == span.data() && entry.size == span.size() &&
            entry.hash == h) {
            continue;
        }
        const std::size_t bytes = static_cast<std::size_t>(upload_layers) * 65536;
        if (sheet_staging_.size() < bytes) sheet_staging_.resize(bytes, 0);
        const std::size_t copy_bytes = std::min(span.size(), bytes);
        std::memcpy(sheet_staging_.data(), span.data(), copy_bytes);
        if (copy_bytes < bytes) {
            std::memset(sheet_staging_.data() + copy_bytes, 0, bytes - copy_bytes);
        }
        gl_->TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, entry.base_layer, 256, 256, upload_layers,
                           GL_RED_INTEGER, GL_UNSIGNED_BYTE, sheet_staging_.data());
        ++last_stats_.sheet_uploads;
        entry.ptr = span.data();
        entry.size = span.size();
        entry.hash = h;
    }
}

void GlRaceRenderer::sync_palette_and_luts(const EngineContext& ctx) {
    const auto& pal = ctx.primary_surface.palette;
    const bool pal_changed =
        !palette_valid_ || (std::memcmp(pal.data(), cached_palette_.data(), 768) != 0);
    if (pal_changed) {
        cached_palette_ = pal;
        palette_valid_ = true;
        for (std::size_t i = 0; i < 256; ++i) {
            palette_rgba_[i * 4 + 0] = pal[i].r;
            palette_rgba_[i * 4 + 1] = pal[i].g;
            palette_rgba_[i * 4 + 2] = pal[i].b;
            palette_rgba_[i * 4 + 3] = 255u;
        }
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                           palette_rgba_.data());
    }

    const auto& r = ctx.world.raster;
    const std::array<std::span<const u8>, 4> luts = {
        r.table,        // Layer 0: .TAB (LisaLookup::none: op 1, 11, 12, 15, 16)
        r.shade,        // Layer 1: .SHD (LisaLookup::active_shade: op 2, 7, 13, 19, 20, 23)
        r.transparency, // Layer 2: transparency (LisaLookup::transparency: op 18, 22)
        r.panel_lookup, // Layer 3: .PAN (LisaLookup::shade: op 8 & HUD/wave/results/pause)
    };

    bool bound = false;
    for (std::size_t layer = 0; layer < 4; ++layer) {
        const auto lut = luts[layer];
        const u8* src_ptr = (lut.size() >= 65536) ? lut.data() : lut_identity_.data();
        const std::size_t src_sz = (lut.size() >= 65536) ? lut.size() : lut_identity_.size();
        const u64 h = (lut.size() >= 65536) ? hash_sample(lut) : 0ull;
        auto& entry = lut_cache_[layer];
        if (entry.valid && entry.ptr == src_ptr && entry.size == src_sz && entry.hash == h) {
            continue;
        }
        if (!bound) {
            gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
            gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
            bound = true;
        }
        gl_->TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, static_cast<GLint>(layer), 256, 256, 1,
                           GL_RED_INTEGER, GL_UNSIGNED_BYTE, src_ptr);
        ++last_stats_.lut_uploads;
        entry.ptr = src_ptr;
        entry.size = src_sz;
        entry.hash = h;
        entry.valid = true;
    }
}

bool GlRaceRenderer::ensure_idx_fbos(i32 w, i32 h) {
    if (idx_fbo_ && snap_fbo_ && idx_w_ == w && idx_h_ == h) return true;
    if (idx_fbo_) {
        gl_->DeleteFramebuffers(1, &idx_fbo_);
        idx_fbo_ = 0;
    }
    if (idx_tex_) {
        gl_->DeleteTextures(1, &idx_tex_);
        idx_tex_ = 0;
    }
    if (snap_fbo_) {
        gl_->DeleteFramebuffers(1, &snap_fbo_);
        snap_fbo_ = 0;
    }
    if (snap_tex_) {
        gl_->DeleteTextures(1, &snap_tex_);
        snap_tex_ = 0;
    }

    auto make_rg8ui_fbo = [&](GLuint& fbo, GLuint& tex) -> bool {
        gl_->GenTextures(1, &tex);
        gl_->BindTexture(GL_TEXTURE_2D, tex);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RG8UI, w, h, 0, GL_RG_INTEGER, GL_UNSIGNED_BYTE,
                        nullptr);

        gl_->GenFramebuffers(1, &fbo);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        const bool ok = (gl_->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return ok;
    };

    if (!make_rg8ui_fbo(idx_fbo_, idx_tex_) || !make_rg8ui_fbo(snap_fbo_, snap_tex_)) {
        if (idx_fbo_) gl_->DeleteFramebuffers(1, &idx_fbo_);
        if (idx_tex_) gl_->DeleteTextures(1, &idx_tex_);
        if (snap_fbo_) gl_->DeleteFramebuffers(1, &snap_fbo_);
        if (snap_tex_) gl_->DeleteTextures(1, &snap_tex_);
        idx_fbo_ = idx_tex_ = snap_fbo_ = snap_tex_ = 0;
        idx_w_ = idx_h_ = 0;
        return false;
    }
    idx_w_ = w;
    idx_h_ = h;
    return true;
}

GLuint GlRaceRenderer::dst_read_tex() const noexcept {
    return (gl_ && gl_->has_texture_barrier) ? idx_tex_ : snap_tex_;
}

void GlRaceRenderer::sync_dst_for_blend(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1) {
    if (gl_->has_texture_barrier) {
        gl_->TextureBarrier();
        ++last_stats_.texture_barriers;
    } else {
        snapshot_rect(gl_x0, gl_y0, gl_x1, gl_y1);
    }
}

void GlRaceRenderer::snapshot_rect(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1) {
    const i32 x0 = std::clamp(gl_x0, 0, idx_w_);
    const i32 y0 = std::clamp(gl_y0, 0, idx_h_);
    const i32 x1 = std::clamp(gl_x1, 0, idx_w_);
    const i32 y1 = std::clamp(gl_y1, 0, idx_h_);
    if (x0 >= x1 || y0 >= y1) return;

    // glBlitFramebuffer is clipped by GL_SCISSOR_TEST; disable temporarily and restore.
    if (scissor_enabled_) gl_->Disable(GL_SCISSOR_TEST);
    gl_->BindFramebuffer(GL_READ_FRAMEBUFFER, idx_fbo_);
    gl_->BindFramebuffer(GL_DRAW_FRAMEBUFFER, snap_fbo_);
    gl_->BlitFramebuffer(x0, y0, x1, y1, x0, y0, x1, y1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    ++last_stats_.snapshot_blits;
    last_stats_.snapshot_mpix +=
        static_cast<f64>(x1 - x0) * static_cast<f64>(y1 - y0) * 1e-6;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    if (scissor_enabled_) gl_->Enable(GL_SCISSOR_TEST);
}

void GlRaceRenderer::resolve_to_screen(i32 fb_w, i32 fb_h, const EnhancedViewportLayout& layout) {
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);

    const f64 s = std::min(static_cast<f64>(fb_w) / std::max(1, idx_w_),
                           static_cast<f64>(fb_h) / std::max(1, idx_h_));
    const i32 dw = std::max(1, static_cast<i32>(std::lround(idx_w_ * s)));
    const i32 dh = std::max(1, static_cast<i32>(std::lround(idx_h_ * s)));
    const i32 ox = (fb_w - dw) / 2;
    const i32 oy = (fb_h - dh) / 2;
    const f32 x0 = (static_cast<f32>(ox) / fb_w) * 2.0f - 1.0f;
    const f32 x1 = (static_cast<f32>(ox + dw) / fb_w) * 2.0f - 1.0f;
    const f32 y0 = (static_cast<f32>(oy) / fb_h) * 2.0f - 1.0f;
    const f32 y1 = (static_cast<f32>(oy + dh) / fb_h) * 2.0f - 1.0f;
    const f32 quad[24] = {
        x0, y0, 0.0f, 0.0f,
        x1, y0, 1.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y0, 0.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y1, 0.0f, 1.0f,
    };

    const bool exact_int = (dw >= idx_w_) && (dw % idx_w_ == 0) && (dh % idx_h_ == 0);
    const i32 c_gl_x0 = layout.canvas.x;
    const i32 c_gl_y0 = idx_h_ - (layout.canvas.y + layout.canvas.h);
    const i32 c_gl_x1 = layout.canvas.x + layout.canvas.w;
    const i32 c_gl_y1 = idx_h_ - layout.canvas.y;
    const i32 div_x0 = (layout.view_count == 2 && layout.divider_w > 0) ? layout.divider_x : 0;
    const i32 div_x1 =
        (layout.view_count == 2 && layout.divider_w > 0) ? (layout.divider_x + layout.divider_w) : 0;

    gl_->UseProgram(resolve_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
    gl_->Uniform1i(resolve_u_idx_tex_, 0);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
    gl_->Uniform1i(resolve_u_palette_, 1);
    gl_->Uniform2i(resolve_u_src_size_, idx_w_, idx_h_);
    gl_->Uniform4i(resolve_u_canvas_gl_, c_gl_x0, c_gl_y0, c_gl_x1, c_gl_y1);
    gl_->Uniform2i(resolve_u_divider_x_, div_x0, div_x1);
    gl_->Uniform1i(resolve_u_filter_linear_, exact_int ? 0 : 1);

    gl_->BindVertexArray(resolve_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, resolve_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++last_stats_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlRaceRenderer::set_viewport_top_down(i32 target_h, const RectI& r, bool scissor) {
    const i32 gl_y = target_h - (r.y + r.h);
    gl_->Viewport(r.x, gl_y, r.w, r.h);
    scissor_enabled_ = scissor;
    if (scissor) {
        gl_->Enable(GL_SCISSOR_TEST);
        gl_->Scissor(r.x, gl_y, r.w, r.h);
    } else {
        gl_->Disable(GL_SCISSOR_TEST);
    }
}

void GlRaceRenderer::draw_scene_batch(const std::vector<SceneVertex>& verts, bool bind_snapshot) {
    if (verts.empty()) return;
    gl_->Disable(GL_BLEND);
    gl_->UseProgram(scene_prog_);

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    gl_->Uniform1i(scene_u_sheets_, 0);

    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
    gl_->Uniform1i(scene_u_luts_, 1);

    gl_->ActiveTexture(GL_TEXTURE2);
    gl_->BindTexture(GL_TEXTURE_2D, bind_snapshot ? dst_read_tex() : snap_tex_);
    gl_->Uniform1i(scene_u_dst_idx_, 2);

    gl_->Uniform1i(scene_u_total_layers_, total_layers_);

    gl_->BindVertexArray(scene_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, scene_vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(verts.size() * sizeof(SceneVertex)),
                    verts.data(), GL_STREAM_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
    ++last_stats_.draw_calls;
    if (bind_snapshot) {
        ++last_stats_.blend_batches;
        last_stats_.blend_tris += static_cast<u32>(verts.size() / 3);
    } else {
        last_stats_.opaque_tris += static_cast<u32>(verts.size() / 3);
    }
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlRaceRenderer::flush_opaque() {
    if (opaque_verts_.empty()) return;
    draw_scene_batch(opaque_verts_, false);
    opaque_verts_.clear();
}

void GlRaceRenderer::push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0,
                                  f32 u1, f32 v1, i32 mode, i32 lut_id, i32 byte_offset,
                                  i32 flags) {
    const f32 nx0 = (x0 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 nx1 = (x1 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 ny0 = 1.0f - (y0 / static_cast<f32>(vp.h)) * 2.0f;
    const f32 ny1 = 1.0f - (y1 / static_cast<f32>(vp.h)) * 2.0f;
    const SceneVertex a{nx0, ny0, 0.0f, 1.0f, u0, v0, mode, lut_id, byte_offset, flags};
    const SceneVertex b{nx1, ny0, 0.0f, 1.0f, u1, v0, mode, lut_id, byte_offset, flags};
    const SceneVertex c{nx1, ny1, 0.0f, 1.0f, u1, v1, mode, lut_id, byte_offset, flags};
    const SceneVertex d{nx0, ny1, 0.0f, 1.0f, u0, v1, mode, lut_id, byte_offset, flags};
    opaque_verts_.push_back(a);
    opaque_verts_.push_back(b);
    opaque_verts_.push_back(c);
    opaque_verts_.push_back(a);
    opaque_verts_.push_back(c);
    opaque_verts_.push_back(d);
}

void GlRaceRenderer::push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                                     const SceneVertex& c, u32 group_id) {
    const i32 bi = std::clamp<i32>(bucket, 0, kNumBuckets - 1);
    const i32 idx = static_cast<i32>(bucket_items_.size());
    bucket_items_.push_back({bucket_heads_[bi], a, b, c, group_id});
    bucket_heads_[bi] = idx;
}

void GlRaceRenderer::run_seam_seal_pass(i32 target_h, const EnhancedViewportLayout& layout) {
    if (layout.view_count <= 0) return;

    // Zero-blit ping-pong: read directly from idx_tex_, render sealed result into snap_fbo_,
    // then swap (idx_fbo_, idx_tex_) <-> (snap_fbo_, snap_tex_).
    gl_->BindFramebuffer(GL_FRAMEBUFFER, snap_fbo_);
    gl_->Disable(GL_BLEND);

    const bool full_cover = (layout.view_count == 1) && (layout.views[0].x == 0) &&
                            (layout.views[0].y == 0) && (layout.views[0].w == idx_w_) &&
                            (layout.views[0].h == idx_h_);
    if (!full_cover) {
        gl_->Disable(GL_SCISSOR_TEST);
        scissor_enabled_ = false;
        gl_->Viewport(0, 0, idx_w_, idx_h_);
        const GLuint zero_px[4] = {0u, 0u, 0u, 0u};
        gl_->ClearBufferuiv(GL_COLOR, 0, zero_px);
    }

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };

    gl_->UseProgram(seam_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
    gl_->Uniform1i(seam_u_src_idx_, 0);
    gl_->BindVertexArray(seam_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, seam_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);

    for (i32 v = 0; v < layout.view_count; ++v) {
        const RectI& vp = layout.views[v];
        if (vp.w <= 0 || vp.h <= 0) continue;
        set_viewport_top_down(target_h, vp, true);
        const i32 gl_x0 = vp.x;
        const i32 gl_y0 = target_h - (vp.y + vp.h);
        const i32 gl_x1 = vp.x + vp.w;
        const i32 gl_y1 = target_h - vp.y;
        const i32 radius = std::clamp<i32>(static_cast<i32>(std::lround(vp.h / 240.0)), 2, 8);
        gl_->Uniform4i(seam_u_vp_bounds_, gl_x0, gl_y0, gl_x1 - 1, gl_y1 - 1);
        gl_->Uniform1i(seam_u_radius_, radius);
        gl_->DrawArrays(GL_TRIANGLES, 0, 6);
        ++last_stats_.draw_calls;
    }

    gl_->BindVertexArray(0);
    std::swap(idx_fbo_, snap_fbo_);
    std::swap(idx_tex_, snap_tex_);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
}

void GlRaceRenderer::render_scene_viewport(const EngineContext& ctx, std::size_t view_idx,
                                           i32 target_h, const RectI& vp, f64 scale_x, f64 scale_y,
                                           f64 depth_bias, const InterpolationState* interp,
                                           f64 alpha) {
    const auto& w = ctx.world;
    const auto& lisa = ctx.lisa;
    if (w.racers.empty() || w.cameras.empty()) return;

    // Sky/background fill for this viewport: r = kTrackBg, g = 0 (uncovered sky/crack)
    const i32 track_idx = std::clamp(w.track.index, 0, 6);
    const GLuint bg_clear[4] = {static_cast<GLuint>(kTrackBg[track_idx]), 0u, 0u, 0u};
    gl_->ClearBufferuiv(GL_COLOR, 0, bg_clear);

    opaque_verts_.clear();
    blend_verts_.clear();
    if (track_idx == 2) {
        // CARIB special horizon sky band generalized cleanly for arbitrary viewport height (g = 0)
        const f32 band_h = static_cast<f32>(std::lround(vp.h * 25.0 / 200.0));
        push_2d_quad(vp, 0.0f, 0.0f, static_cast<f32>(vp.w), band_h, 0.0f, 114.0f, 0.0f, 114.0f,
                     0, 0, 0, 0);
        flush_opaque();
    }

    // Read-only camera setup (interpolated when available)
    const bool use_interp = (interp != nullptr) && interp->ready();
    gfx::LisaCamera cam = lisa.camera;
    if (use_interp) {
        cam = interp->interpolated_camera(view_idx, alpha);
    } else {
        w.set_race_view(cam, view_idx);
    }

    const CameraBasis basis = build_camera_basis(cam, vp.w, vp.h, scale_x, scale_y, depth_bias);
    const auto ref_proj = rd_race_projection(800, 600);
    const f64 proj_norm_w =
        (w.scene.projection.width > 0)
            ? (static_cast<f64>(ref_proj.width) / w.scene.projection.width) * (scale_x / 550.0)
            : (scale_x / 550.0);
    const f64 proj_norm_h =
        (w.scene.projection.height > 0)
            ? (static_cast<f64>(ref_proj.height) / w.scene.projection.height) * (scale_y / 550.0)
            : (scale_y / 550.0);

    // Collect all frustum-visible objects without legacy vis_region far-side culling
    const u64 t_cull_start = SDL_GetTicksNS();
    candidates_.clear();
    const auto& objs = lisa.spatial_objects;
    for (u32 i = 0; i < objs.size(); ++i) {
        const auto& obj = objs[i];
        if (!obj.linked || obj.released || obj.binding.mesh.empty()) continue;
        ++last_stats_.total_objects;
        const f64 rad =
            std::max<f64>(obj.binding.radius ? static_cast<f64>(obj.binding.radius) : 500.0, 500.0) +
            256.0;
        if (use_interp) {
            const auto pose = interp->interpolated_object(i, alpha);
            if (!is_object_in_frustum_f64(basis, pose.position, rad)) continue;
        } else {
            if (!is_object_in_frustum(basis, obj.position, rad)) continue;
        }
        candidates_.push_back(i);
    }

    // Starting-grid countdown arrow (temporarily linked only in rd_core's render_viewport)
    if (view_idx < w.scene.arrows.size() && w.timing.countdown >= 60.0 &&
        w.timing.countdown < 130.0 && (static_cast<i32>(w.timing.countdown * 0.125) % 2) == 0) {
        const u32 h = w.scene.arrows[view_idx].object.value;
        if (h < objs.size() && !objs[h].released && !objs[h].binding.mesh.empty()) {
            const f64 rad =
                std::max<f64>(
                    objs[h].binding.radius ? static_cast<f64>(objs[h].binding.radius) : 500.0,
                    500.0) +
                256.0;
            if (is_object_in_frustum(basis, objs[h].position, rad) &&
                std::find(candidates_.begin(), candidates_.end(), h) == candidates_.end()) {
                candidates_.push_back(h);
            }
        }
    }

    bucket_heads_.fill(-1);
    bucket_items_.clear();
    bucket_items_.reserve(candidates_.size() * 12 + 256);

    const bool adaptive_batches = lisa.textures.adaptive_batches();
    const f32 pt_half = std::max(0.75f, static_cast<f32>(vp.h) / 800.0f);
    const f32 line_half = std::max(0.65f, static_cast<f32>(vp.h) / 1080.0f);

    auto make_screen_vert = [&](f64 sx, f64 sy, f32 u, f32 v, i32 mode, i32 lut_id,
                                i32 byte_offset, i32 flags) -> SceneVertex {
        return {
            static_cast<f32>((sx / vp.w) * 2.0 - 1.0),
            static_cast<f32>(1.0 - (sy / vp.h) * 2.0),
            0.0f,
            1.0f,
            u,
            v,
            mode,
            lut_id,
            byte_offset,
            flags,
        };
    };

    auto make_clip_vert = [&](const ProjectedVertex& pv, f32 u, f32 v, i32 mode, i32 lut_id,
                              i32 byte_offset, i32 flags) -> SceneVertex {
        const ClipPos cp = to_clip_space(basis, pv);
        return {cp.x, cp.y, cp.z, cp.w, u, v, mode, lut_id, byte_offset, flags};
    };

    u32 next_group_id = 1;
    const auto& vm = basis.view_mat;
    for (u32 obj_idx : candidates_) {
        const auto& obj = objs[obj_idx];
        const i32 sheet_idx = static_cast<i32>(obj.binding.texture_sheet);
        const i32 sheet_base =
            (sheet_idx >= 0 && static_cast<std::size_t>(sheet_idx) < sheet_base_bytes_.size())
                ? sheet_base_bytes_[sheet_idx]
                : 0;
        const bool has_sheet = (sheet_idx >= 0 &&
                                static_cast<std::size_t>(sheet_idx) < sheet_cache_.size() &&
                                sheet_cache_[sheet_idx].layer_count > 0);
        const i16 material = static_cast<i16>(obj.binding.option_a);

        BinaryReader reader(obj.binding.mesh);
        u32 vcount = 0, pcount = 0;
        if (!reader.read_u32_le(vcount) || !reader.read_u32_le(pcount) ||
            vcount > reader.remaining() / 12) {
            continue;
        }

        f64 obj_pos_x, obj_pos_y, obj_pos_z;
        bool has_rot = false;
        std::array<f64, 9> om{};
        if (use_interp) {
            const auto pose = interp->interpolated_object(obj_idx, alpha);
            obj_pos_x = pose.position[0];
            obj_pos_y = pose.position[1];
            obj_pos_z = pose.position[2];
            has_rot = pose.has_rotation;
            if (has_rot) {
                om = build_object_matrix_f64(basis, pose.angles_tenths, true);
            }
        } else {
            obj_pos_x = static_cast<f64>(obj.position[0]);
            obj_pos_y = static_cast<f64>(obj.position[1]);
            obj_pos_z = static_cast<f64>(obj.position[2]);
            has_rot = (obj.parameter[0] != 0 || obj.parameter[1] != 0 || obj.parameter[2] != 0);
            if (has_rot) {
                om = build_object_matrix(basis, obj.parameter, lisa.sine);
            }
        }

        proj_verts_.resize(vcount);
        if (!has_rot) {
            // Watertight shared-vertex transform: add local offset in world space before vm multiply
            for (u32 vi = 0; vi < vcount; ++vi) {
                i32 vx = 0, vy = 0, vz = 0;
                reader.read_i32_le(vx);
                reader.read_i32_le(vy);
                reader.read_i32_le(vz);
                const f64 wx = (obj_pos_x + static_cast<f64>(vx)) - basis.cam_pos[0];
                const f64 wy = (obj_pos_y - static_cast<f64>(vy)) - basis.cam_pos[1];
                const f64 wz = (obj_pos_z + static_cast<f64>(vz)) - basis.cam_pos[2];
                const f64 xc = vm[0] * wx + vm[1] * wy + vm[2] * wz;
                const f64 yc = vm[3] * wx + vm[4] * wy + vm[5] * wz;
                const f64 zc = vm[6] * wx + vm[7] * wy + vm[8] * wz;
                proj_verts_[vi] = project_vertex(basis, xc, yc, zc);
            }
        } else {
            const f64 rx = obj_pos_x - basis.cam_pos[0];
            const f64 ry = obj_pos_y - basis.cam_pos[1];
            const f64 rz = obj_pos_z - basis.cam_pos[2];
            const f64 bx = vm[0] * rx + vm[1] * ry + vm[2] * rz;
            const f64 by = vm[3] * rx + vm[4] * ry + vm[5] * rz;
            const f64 bz = vm[6] * rx + vm[7] * ry + vm[8] * rz;
            for (u32 vi = 0; vi < vcount; ++vi) {
                i32 vx = 0, vy = 0, vz = 0;
                reader.read_i32_le(vx);
                reader.read_i32_le(vy);
                reader.read_i32_le(vz);
                const f64 fx = static_cast<f64>(vx);
                const f64 fy = static_cast<f64>(vy);
                const f64 fz = static_cast<f64>(vz);
                const f64 xc = bx + om[0] * fx + om[1] * fy + om[2] * fz;
                const f64 yc = by + om[3] * fx + om[4] * fy + om[5] * fz;
                const f64 zc = bz + om[6] * fx + om[7] * fy + om[8] * fz;
                proj_verts_[vi] = project_vertex(basis, xc, yc, zc);
            }
        }

        bool extended_run = false;
        u8 prev_blend_op = 0;
        i32 prev_blend_bucket = -1;
        u32 prev_blend_vi[3]{};
        u32 prev_blend_gid = 0;
        auto alloc_3d_blend_gid = [&](u8 op, i32 bucket, const u32 v[3]) -> u32 {
            if (prev_blend_gid != 0 && op == prev_blend_op && bucket == prev_blend_bucket) {
                int shared = 0;
                for (int a = 0; a < 3; ++a) {
                    if (v[a] == prev_blend_vi[0] || v[a] == prev_blend_vi[1] ||
                        v[a] == prev_blend_vi[2]) {
                        ++shared;
                    }
                }
                if (shared >= 2) {
                    const u32 gid = prev_blend_gid;
                    prev_blend_gid = 0; // Pair at most 2 triangles per planar quad
                    return gid;
                }
            }
            const u32 gid = next_group_id++;
            prev_blend_op = op;
            prev_blend_bucket = bucket;
            prev_blend_vi[0] = v[0];
            prev_blend_vi[1] = v[1];
            prev_blend_vi[2] = v[2];
            prev_blend_gid = gid;
            return gid;
        };

        for (u32 pi = 0; pi < pcount; ++pi) {
            u32 header = 0;
            if (!reader.read_u32_le(header)) break;
            const u8 op = static_cast<u8>(header);
            const i32 nverts = polygon_vertex_count(op);
            if (nverts == 0) break;

            u32 vi[3]{};
            bool valid_indices = true;
            for (i32 j = 0; j < nverts; ++j) {
                if (!reader.read_u32_le(vi[j]) || vi[j] >= vcount) {
                    valid_indices = false;
                    break;
                }
            }
            if (!valid_indices) break;

            if (op != 17) extended_run = (op == 21 && adaptive_batches);

            if (op == 1 || op == 2) {
                u32 color = 0;
                if (!reader.read_u32_le(color)) break;
                const auto& pv = proj_verts_[vi[0]];
                if (pv.depth_lisa <= 200.0 || pv.w <= kLisaNearW) continue;
                i32 d = (static_cast<i32>(pv.depth_lisa) * 3) >> 4;
                apply_primitive_material_bias(d, material);
                const i32 mode = (op == 1) ? 1 : 5;
                const i32 lut_id = (op == 1) ? 0 : 1; // .TAB vs .SHD
                const i32 flags = (op == 1) ? 2 : 0;
                const f32 u = (op == 1) ? 0.0f : static_cast<f32>(color & 255u);
                const f32 v = (op == 1) ? static_cast<f32>(color & 255u) : 0.0f;
                const SceneVertex a =
                    make_screen_vert(pv.screen_x - pt_half, pv.screen_y - pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex b =
                    make_screen_vert(pv.screen_x + pt_half, pv.screen_y - pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex c =
                    make_screen_vert(pv.screen_x + pt_half, pv.screen_y + pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex e =
                    make_screen_vert(pv.screen_x - pt_half, pv.screen_y + pt_half, u, v, mode, lut_id, 0, flags);
                const u32 gid = (mode >= 4) ? next_group_id++ : 0u;
                prev_blend_gid = 0;
                push_bucket_tri(d, a, b, c, gid);
                push_bucket_tri(d, a, c, e, gid);
            } else if (op == 11 || op == 12 || op == 13) {
                u32 payload[3]{};
                const i32 pwords = (op == 13) ? 3 : 1;
                bool ok = true;
                for (i32 j = 0; j < pwords; ++j) {
                    if (!reader.read_u32_le(payload[j])) ok = false;
                }
                if (!ok) break;
                ProjectedVertex a = proj_verts_[vi[0]];
                ProjectedVertex b = proj_verts_[vi[1]];
                if (a.depth_lisa + b.depth_lisa <= 400.0) continue;
                if (a.w <= kLisaNearW && b.w <= kLisaNearW) continue;
                if (a.w < kLisaNearW) {
                    const f64 t = (kLisaNearW - a.w) / (b.w - a.w);
                    a = project_vertex(basis, a.xc + (b.xc - a.xc) * t,
                                       a.yc + (b.yc - a.yc) * t, a.zc + (b.zc - a.zc) * t);
                } else if (b.w < kLisaNearW) {
                    const f64 t = (kLisaNearW - b.w) / (a.w - b.w);
                    b = project_vertex(basis, b.xc + (a.xc - b.xc) * t,
                                       b.yc + (a.yc - b.yc) * t, b.zc + (a.zc - b.zc) * t);
                }
                const f64 dx = b.screen_x - a.screen_x;
                const f64 dy = b.screen_y - a.screen_y;
                const f64 len = std::hypot(dx, dy);
                if (len < 1e-4) continue;
                const f64 nx = (-dy / len) * line_half;
                const f64 ny = (dx / len) * line_half;
                i32 d = (static_cast<i32>(a.depth_lisa) + 2 * static_cast<i32>(b.depth_lisa)) >> 4;
                apply_primitive_material_bias(d, material);
                const i32 mode = (op == 13) ? 5 : 1;
                const i32 lut_id = (op == 13) ? 1 : 0; // .SHD vs .TAB
                const i32 flags = (op == 13) ? 0 : 2;
                const f32 s0 = (op == 13) ? static_cast<f32>((payload[0] >> 8) & 255u) : 0.0f;
                const f32 s1 = (op == 13) ? static_cast<f32>((payload[1] >> 8) & 255u) : 0.0f;
                const f32 col = (op == 13) ? 0.0f : static_cast<f32>(payload[0] & 255u);
                const SceneVertex v0 =
                    make_screen_vert(a.screen_x + nx, a.screen_y + ny, s0, col, mode, lut_id, 0, flags);
                const SceneVertex v1 =
                    make_screen_vert(b.screen_x + nx, b.screen_y + ny, s1, col, mode, lut_id, 0, flags);
                const SceneVertex v2 =
                    make_screen_vert(b.screen_x - nx, b.screen_y - ny, s1, col, mode, lut_id, 0, flags);
                const SceneVertex v3 =
                    make_screen_vert(a.screen_x - nx, a.screen_y - ny, s0, col, mode, lut_id, 0, flags);
                const u32 gid = (mode >= 4) ? next_group_id++ : 0u;
                prev_blend_gid = 0;
                push_bucket_tri(d, v0, v1, v2, gid);
                push_bucket_tri(d, v0, v2, v3, gid);
            } else if (op == 7 || op == 8) {
                u32 pl[7]{};
                bool ok = true;
                for (int j = 0; j < 7; ++j) {
                    if (!reader.read_u32_le(pl[j])) ok = false;
                }
                if (!ok) break;
                if (!has_sheet) continue;
                const auto& pv = proj_verts_[vi[0]];
                if (pv.depth_lisa <= 200.0 || pv.w <= kLisaNearW) continue;
                const f64 u0 = static_cast<f64>(static_cast<i32>(pl[0])) / 256.0;
                const f64 v0 = static_cast<f64>(static_cast<i32>(pl[1])) / 256.0;
                const f64 u1 = static_cast<f64>(static_cast<i32>(pl[2])) / 256.0;
                const f64 v1 = static_cast<f64>(static_cast<i32>(pl[3])) / 256.0;
                const f64 du = u1 - u0;
                const f64 dv = v1 - v0;
                const i32 page_offset = static_cast<i32>(pl[4]);
                const f64 w_in = static_cast<f64>(static_cast<i32>(pl[5]));
                const f64 h_in = static_cast<f64>(static_cast<i32>(pl[6]));
                f64 w_fp16, h_fp16;
                i32 lut_id;
                if (op == 7) {
                    const f64 factor = 4.0 / pv.depth_lisa;
                    w_fp16 = factor * (w_in * proj_norm_w);
                    h_fp16 = factor * (h_in * proj_norm_h);
                    lut_id = 1; // .SHD (active_shade)
                } else {
                    w_fp16 = 0.003952569328248501 * basis.scale_y * w_in;
                    h_fp16 = 0.004820206304829848 * basis.scale_y * h_in;
                    lut_id = 3; // .PAN (shade)
                }
                const f64 half_w = std::abs(du * (w_fp16 / 65536.0)) * 0.5;
                const f64 half_h = std::abs(dv * (h_fp16 / 65536.0)) * 0.5;
                if (half_w < 0.1 || half_h < 0.1) continue;
                i32 d = static_cast<i32>(pv.depth_lisa * 2.8) >> 4;
                if (material >= 100) d -= 92;
                const i32 byte_off = sheet_base + page_offset;
                const f32 fu0 = static_cast<f32>(u0), fv0 = static_cast<f32>(v0);
                const f32 fu1 = static_cast<f32>(u1), fv1 = static_cast<f32>(v1);
                const SceneVertex a =
                    make_screen_vert(pv.screen_x - half_w, pv.screen_y - half_h, fu0, fv0, 4, lut_id, byte_off, 2);
                const SceneVertex b =
                    make_screen_vert(pv.screen_x + half_w, pv.screen_y - half_h, fu1, fv0, 4, lut_id, byte_off, 2);
                const SceneVertex c =
                    make_screen_vert(pv.screen_x + half_w, pv.screen_y + half_h, fu1, fv1, 4, lut_id, byte_off, 2);
                const SceneVertex e =
                    make_screen_vert(pv.screen_x - half_w, pv.screen_y + half_h, fu0, fv1, 4, lut_id, byte_off, 2);
                const u32 gid = next_group_id++;
                prev_blend_gid = 0;
                push_bucket_tri(d, a, b, c, gid);
                push_bucket_tri(d, a, c, e, gid);
            } else if (op == 15 || op == 16 || op == 20) {
                u32 payload = 0;
                if (!reader.read_u32_le(payload)) break;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 depth_sum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (depth_sum <= 600.0) continue;
                if (p0.w <= kLisaNearW && p1.w <= kLisaNearW && p2.w <= kLisaNearW) continue;
                if (!is_front_facing(basis, p0, p1, p2)) continue;
                i32 d = static_cast<i32>(depth_sum) >> 4;
                i32 mode, lut_id, flags;
                f32 u, v;
                if (op == 20) {
                    if (material >= 100) d -= 76;
                    mode = 5;
                    lut_id = 1; // .SHD (tiremarks & car shadows)
                    flags = 2;
                    u = static_cast<f32>(payload & 255u);
                    v = 0.0f;
                } else {
                    apply_primitive_material_bias(d, material);
                    mode = 1;
                    lut_id = 0; // .TAB
                    flags = 1;
                    u = 0.0f;
                    v = static_cast<f32>(payload & 255u);
                }
                const u32 gid = (mode >= 4) ? alloc_3d_blend_gid(op, d, vi) : 0u;
                if (mode < 4) prev_blend_gid = 0;
                push_bucket_tri(d, make_clip_vert(p0, u, v, mode, lut_id, 0, flags),
                                make_clip_vert(p1, u, v, mode, lut_id, 0, flags),
                                make_clip_vert(p2, u, v, mode, lut_id, 0, flags), gid);
            } else {
                // Opcodes 17, 18, 19, 21, 22, 23: textured triangles
                i32 uv[6]{};
                u32 page_offset = 0;
                bool ok = true;
                for (int j = 0; j < 6; ++j) {
                    if (!reader.read_i32_le(uv[j])) ok = false;
                }
                if (!ok || !reader.read_u32_le(page_offset)) break;
                if (!has_sheet) continue;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 depth_sum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (depth_sum <= 600.0) continue;
                if (p0.w <= kLisaNearW && p1.w <= kLisaNearW && p2.w <= kLisaNearW) continue;
                if (!is_front_facing(basis, p0, p1, p2)) continue;
                i32 d = static_cast<i32>(depth_sum) >> 4;
                const bool opaque = (op == 17 || op == 21);
                const bool cutout = (op == 18 || op == 22);
                if (opaque) {
                    if (op == 21 || extended_run) d -= 80;
                    apply_primitive_material_bias(d, material);
                } else {
                    if (op == 22 || op == 23) d -= 80;
                    if (material >= 100) d -= 92;
                }
                const i32 mode = opaque ? 2 : (cutout ? 3 : 4);
                const i32 lut_id = opaque ? 0 : (cutout ? 2 : 1); // .SHD for op 19/23
                const i32 flags = opaque ? 1 : 2;
                const i32 byte_off = sheet_base + static_cast<i32>(page_offset);
                const u32 gid = (mode >= 4) ? alloc_3d_blend_gid(op, d, vi) : 0u;
                if (mode < 4) prev_blend_gid = 0;
                push_bucket_tri(
                    d,
                    make_clip_vert(p0, uv[0] / 256.0f, uv[1] / 256.0f, mode, lut_id, byte_off, flags),
                    make_clip_vert(p1, uv[2] / 256.0f, uv[3] / 256.0f, mode, lut_id, byte_off, flags),
                    make_clip_vert(p2, uv[4] / 256.0f, uv[5] / 256.0f, mode, lut_id, byte_off, flags),
                    gid);
            }
        }
    }

    // Exact painter's-order pixel-AABB batcher for RG8UI LUT compositing
    last_stats_.candidate_objects += static_cast<u32>(candidates_.size());
    const u64 t_draw_start = SDL_GetTicksNS();
    last_stats_.cull_xform_ms += static_cast<f64>(t_draw_start - t_cull_start) * 1e-6;
    const i32 vp_gl_x0 = vp.x;
    const i32 vp_gl_y0 = target_h - (vp.y + vp.h);
    const i32 vp_gl_x1 = vp.x + vp.w;
    const i32 vp_gl_y1 = target_h - vp.y;
    const f32 f_vp_w = static_cast<f32>(std::max(1, vp.w));
    const f32 f_vp_h = static_cast<f32>(std::max(1, vp.h));
    constexpr f32 kMinClipW = 0.01f;

    blend_rects_.clear();
    i32 dirty_x0 = vp_gl_x1, dirty_y0 = vp_gl_y1, dirty_x1 = vp_gl_x0, dirty_y1 = vp_gl_y0;

    auto flush_blend = [&]() {
        if (blend_verts_.empty()) return;
        flush_opaque();
        sync_dst_for_blend(dirty_x0, dirty_y0, dirty_x1, dirty_y1);
        draw_scene_batch(blend_verts_, true);
        blend_verts_.clear();
        blend_rects_.clear();
        dirty_x0 = vp_gl_x1;
        dirty_y0 = vp_gl_y1;
        dirty_x1 = vp_gl_x0;
        dirty_y1 = vp_gl_y0;
    };

    opaque_verts_.reserve(bucket_items_.size() * 3);
    for (i32 b = kNumBuckets - 1; b >= 0; --b) {
        for (i32 idx = bucket_heads_[b]; idx >= 0; idx = bucket_items_[idx].next) {
            const auto& item = bucket_items_[idx];
            const bool is_blended = (item.v0.mode >= 4);

            i32 gx0, gy0, gx1, gy1;
            const bool all_front = (item.v0.w > kMinClipW) && (item.v1.w > kMinClipW) &&
                                   (item.v2.w > kMinClipW);
            if (all_front) {
                const f32 nx0 = item.v0.x / item.v0.w, ny0 = item.v0.y / item.v0.w;
                const f32 nx1 = item.v1.x / item.v1.w, ny1 = item.v1.y / item.v1.w;
                const f32 nx2 = item.v2.x / item.v2.w, ny2 = item.v2.y / item.v2.w;
                const f32 min_nx = std::min({nx0, nx1, nx2});
                const f32 max_nx = std::max({nx0, nx1, nx2});
                const f32 min_ny = std::min({ny0, ny1, ny2});
                const f32 max_ny = std::max({ny0, ny1, ny2});
                if (max_nx < -1.0f || min_nx > 1.0f || max_ny < -1.0f || min_ny > 1.0f) continue;

                gx0 = vp_gl_x0 + static_cast<i32>(std::floor((min_nx * 0.5f + 0.5f) * f_vp_w)) - 1;
                gx1 = vp_gl_x0 + static_cast<i32>(std::ceil((max_nx * 0.5f + 0.5f) * f_vp_w)) + 1;
                gy0 = vp_gl_y0 + static_cast<i32>(std::floor((min_ny * 0.5f + 0.5f) * f_vp_h)) - 1;
                gy1 = vp_gl_y0 + static_cast<i32>(std::ceil((max_ny * 0.5f + 0.5f) * f_vp_h)) + 1;
                gx0 = std::clamp(gx0, vp_gl_x0, vp_gl_x1);
                gx1 = std::clamp(gx1, vp_gl_x0, vp_gl_x1);
                gy0 = std::clamp(gy0, vp_gl_y0, vp_gl_y1);
                gy1 = std::clamp(gy1, vp_gl_y0, vp_gl_y1);
                if (gx0 >= gx1 || gy0 >= gy1) continue;
            } else {
                // Near-plane clipped triangle: conservatively cover full viewport
                gx0 = vp_gl_x0;
                gy0 = vp_gl_y0;
                gx1 = vp_gl_x1;
                gy1 = vp_gl_y1;
            }

            if (!blend_verts_.empty()) {
                // O(1) union-bbox fast reject before exact per-rect check
                if (gx0 < dirty_x1 && gx1 > dirty_x0 && gy0 < dirty_y1 && gy1 > dirty_y0) {
                    bool overlaps = false;
                    for (const auto& r : blend_rects_) {
                        if (item.group_id != 0 && item.group_id == r.group_id) continue;
                        if (gx0 < r.x1 && gx1 > r.x0 && gy0 < r.y1 && gy1 > r.y0) {
                            overlaps = true;
                            break;
                        }
                    }
                    if (overlaps) flush_blend();
                }
            }

            if (is_blended) {
                blend_verts_.push_back(item.v0);
                blend_verts_.push_back(item.v1);
                blend_verts_.push_back(item.v2);
                blend_rects_.push_back({gx0, gy0, gx1, gy1, item.group_id});
                dirty_x0 = std::min(dirty_x0, gx0);
                dirty_y0 = std::min(dirty_y0, gy0);
                dirty_x1 = std::max(dirty_x1, gx1);
                dirty_y1 = std::max(dirty_y1, gy1);
                continue;
            }

            opaque_verts_.push_back(item.v0);
            opaque_verts_.push_back(item.v1);
            opaque_verts_.push_back(item.v2);
        }
    }

    flush_blend();
    flush_opaque();
    last_stats_.scene_draw_ms += static_cast<f64>(SDL_GetTicksNS() - t_draw_start) * 1e-6;
}

void GlRaceRenderer::init_overlay_slot(OverlayTexSlot& slot) {
    gl_->GenTextures(1, &slot.tex);
    gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    slot.w = 0;
    slot.h = 0;
}

void GlRaceRenderer::delete_overlay_slot(OverlayTexSlot& slot) {
    if (slot.tex) gl_->DeleteTextures(1, &slot.tex);
    slot.tex = 0;
    slot.w = 0;
    slot.h = 0;
}

void GlRaceRenderer::upload_overlay_slot(OverlayTexSlot& slot, std::span<const u8> pixels,
                                         i32 tex_w, i32 tex_h) {
    if (tex_w <= 0 || tex_h <= 0 || pixels.size() < static_cast<std::size_t>(tex_w) * tex_h) {
        return;
    }
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->ActiveTexture(GL_TEXTURE4);
    gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
    if (tex_w != slot.w || tex_h != slot.h) {
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, tex_w, tex_h, 0, GL_RED_INTEGER,
                        GL_UNSIGNED_BYTE, pixels.data());
        slot.w = tex_w;
        slot.h = tex_h;
    } else {
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tex_w, tex_h, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                           pixels.data());
    }
    ++last_stats_.overlay_uploads;
}

void GlRaceRenderer::draw_overlay_slot(i32 target_h, const RectI& dst, const OverlayTexSlot& slot,
                                       i32 lut_row) {
    if (!slot.tex || slot.w <= 0 || slot.h <= 0 || dst.w <= 0 || dst.h <= 0) return;
    const i32 gl_x0 = dst.x;
    const i32 gl_y0 = target_h - (dst.y + dst.h);
    const i32 gl_x1 = dst.x + dst.w;
    const i32 gl_y1 = target_h - dst.y;
    sync_dst_for_blend(gl_x0, gl_y0, gl_x1, gl_y1);

    set_viewport_top_down(target_h, dst, false);

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 1.0f,
    };

    gl_->Disable(GL_BLEND);
    gl_->UseProgram(overlay_prog_);
    gl_->ActiveTexture(GL_TEXTURE4);
    gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
    gl_->Uniform1i(overlay_u_tex_, 4);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
    gl_->Uniform1i(overlay_u_luts_, 1);
    gl_->ActiveTexture(GL_TEXTURE2);
    gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
    gl_->Uniform1i(overlay_u_dst_idx_, 2);
    gl_->Uniform1i(overlay_u_lut_row_, lut_row);

    gl_->BindVertexArray(overlay_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++last_stats_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlRaceRenderer::draw_overlay_buffer(i32 target_h, const RectI& dst, OverlayTexSlot& slot,
                                         std::span<const u8> pixels, i32 tex_w, i32 tex_h,
                                         i32 lut_row) {
    if (tex_w <= 0 || tex_h <= 0 || dst.w <= 0 || dst.h <= 0 ||
        pixels.size() < static_cast<std::size_t>(tex_w) * tex_h) {
        return;
    }
    upload_overlay_slot(slot, pixels, tex_w, tex_h);
    draw_overlay_slot(target_h, dst, slot, lut_row);
}

void GlRaceRenderer::draw_wave_overlay(i32 target_h, const RectI& canvas, f32 progress) {
    const i32 gl_x0 = canvas.x;
    const i32 gl_y0 = target_h - (canvas.y + canvas.h);
    const i32 gl_x1 = canvas.x + canvas.w;
    const i32 gl_y1 = target_h - canvas.y;
    sync_dst_for_blend(gl_x0, gl_y0, gl_x1, gl_y1);

    set_viewport_top_down(target_h, canvas, false);
    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };
    gl_->Disable(GL_BLEND);
    gl_->UseProgram(wave_prog_);
    gl_->ActiveTexture(GL_TEXTURE5);
    gl_->BindTexture(GL_TEXTURE_2D, wave_tex_);
    gl_->Uniform1i(wave_u_grad_, 5);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
    gl_->Uniform1i(wave_u_luts_, 1);
    gl_->ActiveTexture(GL_TEXTURE2);
    gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
    gl_->Uniform1i(wave_u_dst_idx_, 2);
    gl_->Uniform2f(wave_u_canvas_, static_cast<f32>(canvas.w), static_cast<f32>(canvas.h));
    gl_->Uniform1f(wave_u_progress_, progress);

    gl_->BindVertexArray(wave_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, wave_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++last_stats_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlRaceRenderer::draw_hud_viewport(EngineContext& ctx, std::size_t view_idx, i32 target_h,
                                       const RectI& vp, HudScale hud_scale_setting,
                                       const InterpolationState* interp, f64 alpha) {
    const auto& w = ctx.world;
    if (!w.replay.ghost.records.empty()) return;
    if (view_idx >= w.racers.size() || view_idx >= w.cameras.size() || view_idx >= w.physics.size()) {
        return;
    }
    const auto& r = w.racers[view_idx];
    if (r.has_quit_or_finished && w.timing.finish > 120.0) return;

    const i32 S = compute_hud_scale(vp.h, hud_scale_setting);
    const i32 vw = std::max(1, vp.w / S);
    const i32 vh = std::max(1, vp.h / S);
    const i32 tier = select_hud_tier(w.raster, vw, vh);
    const auto sheet = hud_sheet_for_tier(w.raster, tier);
    if (sheet.empty() || w.raster.panel_lookup.size() < 65536) return;
    const auto& h = rd_hud_layouts[tier];
    const auto* coords = h.coordinates;

    const std::size_t slot_idx = std::min<std::size_t>(view_idx, 1);
    const std::size_t buf_size = static_cast<std::size_t>(vw) * vh;
    const RectI hud_dst = {vp.x, vp.y, vw * S, vh * S};

    gfx::Renderer2D renderer;
    u32 local_seed = w.ai_random;
    const auto bounds = rd_hud_bounds(0, 0, vw, vh, w.cameras[view_idx].height_offset,
                                      ctx.platform.race_paused, &local_seed);

    const auto& inst = w.instruments[tier];
    const auto& sys = ctx.fonts.system_fonts;
    const std::array<i32, 9> hud_fonts = {
        inst[0], inst[1], inst[2], sys[0], sys[1], sys[4], sys[3], sys[6], sys[7],
    };

    const i32 gear = static_cast<i32>(r.gear_frame);
    const HudBgCacheKey bg_key{
        true,
        w.track.index,
        sheet.data(),
        vw,
        vh,
        tier,
        ctx.platform.race_paused != 0,
        w.cameras[view_idx].height_offset,
        w.ai_random,
        r.completed_laps,
        r.current_standing_rank,
        r.has_quit_or_finished != 0,
        r.finish_position,
        r.race_time_snapshot,
        r.lap_elapsed,
        {r.splits[0], r.splits[1], r.splits[2]},
        w.settings.game_mode,
        static_cast<i32>(w.racers.size()),
        w.replay.opponent_pose() != nullptr,
        w.pursuit.remaining,
        w.timing.countdown,
        gear,
    };

    // Background HUD layer: readouts, speedometer dial, gear (rect 27 boost bezel goes in hud_fg_!)
    if (!(bg_key == hud_bg_keys_[slot_idx]) || hud_bg_tex_[slot_idx].w != vw ||
        hud_bg_tex_[slot_idx].h != vh) {
        hud_bg_.assign(buf_size, 0);
        if (!renderer.configure(hud_bg_.data(), vw, vw, vh, 8) || !renderer.set_clip(0, 0, vw, vh)) {
            return;
        }
        renderer.set_render_lookup(id_lut_.data());

        const RdHudTimes times{r.completed_laps, r.current_standing_rank, r.has_quit_or_finished,
                               r.finish_position, r.race_time_snapshot, r.lap_elapsed,
                               {r.splits[0], r.splits[1], r.splits[2]}};
        RdHudReadout draws[8]{};
        const i32 readout_count = rd_hud_readouts(
            draws, &times, tier, bounds.left, bounds.top, bounds.bottom, w.settings.game_mode,
            static_cast<i32>(w.racers.size()), w.replay.opponent_pose() != nullptr,
            w.pursuit.remaining, w.timing.countdown);
        for (i32 i = 0; i < readout_count; ++i) {
            const auto& d = draws[i];
            if (d.handle < 3) {
                blit_hud_rect(vw, vh, hud_bg_, sheet, h, d.handle, d.x, d.y);
            } else {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, d.label,
                                   hud_fonts[d.handle >= 23 ? 1 : 0], d.x, d.y, 0);
            }
        }

        blit_hud_rect(vw, vh, hud_bg_, sheet, h, 3, bounds.dial_right + coords[5],
                      bounds.dial_bottom + coords[6]);
        if (gear >= 0 && gear <= 8) {
            blit_hud_rect(vw, vh, hud_bg_, tier == 2 ? w.raster.wide_gears : sheet, h, 4 + gear,
                          bounds.right + coords[3], bounds.bottom + coords[4]);
        }
        upload_overlay_slot(hud_bg_tex_[slot_idx], hud_bg_, vw, vh);
        hud_bg_keys_[slot_idx] = bg_key;
    }
    draw_overlay_slot(target_h, hud_dst, hud_bg_tex_[slot_idx], 3);

    // Vector speedometer needle & turbo bar rendered directly at native viewport resolution
    set_viewport_top_down(target_h, vp, true);
    opaque_verts_.clear();
    auto push_hud_tri = [&](f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, u8 pal_idx) {
        const f32 c = static_cast<f32>(pal_idx);
        auto vtx = [&](f32 px, f32 py) -> SceneVertex {
            return {
                (px * S / static_cast<f32>(vp.w)) * 2.0f - 1.0f,
                1.0f - (py * S / static_cast<f32>(vp.h)) * 2.0f,
                0.0f,
                1.0f,
                0.0f,
                c,
                0,
                0,
                0,
                2,
            };
        };
        opaque_verts_.push_back(vtx(x0, y0));
        opaque_verts_.push_back(vtx(x1, y1));
        opaque_verts_.push_back(vtx(x2, y2));
    };

    // Compute needle triangle directly from current/interpolated angle without double-stepping
    const f64 local_angle = (interp && interp->ready())
                                ? interp->interpolated_needle(view_idx, alpha)
                                : r.needle_angle;
    const f64 angle = std::min(local_angle, 270.0);
    constexpr f64 kDegToRad = 0.017453292519943334;
    const f64 cx = static_cast<f64>(bounds.dial_right + coords[9]);
    const f64 cy = static_cast<f64>(bounds.dial_bottom + coords[10]);
    const f64 r1 = static_cast<f64>(coords[11]);
    const f64 r2 = static_cast<f64>(coords[12]);
    const f64 a1 = (angle + 180.0) * kDegToRad;
    const f64 a2 = (angle + 90.0) * kDegToRad;
    const f64 a3 = angle * kDegToRad;
    const u8 needle_col = w.raster.panel_lookup[196u << 8];
    push_hud_tri(static_cast<f32>(static_cast<i32>(std::cos(a1) * r1 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a1) * r1 + cy)),
                 static_cast<f32>(static_cast<i32>(std::cos(a2) * r2 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a2) * r2 + cy)),
                 static_cast<f32>(static_cast<i32>(std::cos(a3) * r1 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a3) * r1 + cy)), needle_col);

    u32 bar_packets[24]{};
    rd_hud_bar(bar_packets, coords, tier, bounds.right, bounds.bottom, r.turbo_charge);
    for (int i = 0; i < 2; ++i) {
        const u32* pkt = bar_packets + 12 * i;
        const u8 bar_col = w.raster.panel_lookup[(pkt[10] & 255u) << 8];
        push_hud_tri(static_cast<i32>(pkt[1]) / 256.0f, static_cast<i32>(pkt[2]) / 256.0f,
                     static_cast<i32>(pkt[4]) / 256.0f, static_cast<i32>(pkt[5]) / 256.0f,
                     static_cast<i32>(pkt[7]) / 256.0f, static_cast<i32>(pkt[8]) / 256.0f,
                     bar_col);
    }
    flush_opaque();

    // Foreground HUD layer: dial hub, speed digits, boost bezel (rect 27), turbo icon, road sign,
    // pursue bar, start lights, finish panel, notices (matches port/core/src/race/hud.cpp order)
    const i32 nlayout = tier ? 7 : 6;
    const RdNoticeView nviews[2] = {{0, vw, vh}, {0, vw, vh}};
    RdRaceTextPosition npos[5]{};
    rd_notice_draw(w.notifications.data(), nviews, vw, nlayout, npos);
    u64 notices_hash = 14695981039346656037ull;
    for (std::size_t i = 0; i < w.notifications.size(); ++i) {
        if (!npos[i].visible) continue;
        notices_hash = (notices_hash ^ static_cast<u64>(i + 1)) * 1099511628211ull;
        notices_hash = (notices_hash ^ static_cast<u64>(npos[i].x)) * 1099511628211ull;
        notices_hash = (notices_hash ^ static_cast<u64>(npos[i].y)) * 1099511628211ull;
        for (char ch : w.notifications[i].text) {
            if (!ch) break;
            notices_hash = (notices_hash ^ static_cast<u8>(ch)) * 1099511628211ull;
        }
    }

    const HudFgCacheKey fg_key{
        true,
        w.track.index,
        sheet.data(),
        vw,
        vh,
        tier,
        ctx.platform.race_paused != 0,
        w.cameras[view_idx].height_offset,
        w.ai_random,
        w.physics[view_idx].speed,
        r.turbo_icon,
        r.sign_tile,
        r.start_panel,
        w.settings.game_mode,
        static_cast<i32>(w.racers.size()),
        r.finish_position,
        r.has_quit_or_finished != 0,
        w.timing.finish,
        (w.settings.game_mode == 3) ? w.timing.elapsed : 0.0,
        notices_hash,
    };

    if (!(fg_key == hud_fg_keys_[slot_idx]) || hud_fg_tex_[slot_idx].w != vw ||
        hud_fg_tex_[slot_idx].h != vh) {
        hud_fg_.assign(buf_size, 0);
        if (!renderer.configure(hud_fg_.data(), vw, vw, vh, 8) || !renderer.set_clip(0, 0, vw, vh)) {
            return;
        }
        renderer.set_render_lookup(id_lut_.data());

        blit_hud_rect(vw, vh, hud_fg_, sheet, h, 26, bounds.dial_right + coords[7],
                      bounds.dial_bottom + coords[8]);
        draw_text_readonly(ctx.fonts, ctx.sprites, renderer,
                           RacerState::speed_text(w.physics[view_idx].speed), hud_fonts[2],
                           vw + h.text[6], vh + h.text[7], 0);
        blit_hud_rect(vw, vh, hud_fg_, sheet, h, 27, bounds.right + coords[13],
                      bounds.bottom + coords[14]);
        if (r.turbo_icon == 0 || r.turbo_icon == 1) {
            blit_hud_rect(vw, vh, hud_fg_, sheet, h, 28 + r.turbo_icon, bounds.right + coords[15],
                          bounds.bottom + coords[16]);
        }
        if (r.sign_tile >= 0 && r.sign_tile < 16 && tier >= 0 && tier < 3 &&
            !w.raster.signs[tier].empty()) {
            const i32* srect = h.rectangles + 136;
            blit_identity(vw, vh, hud_fg_, w.raster.signs[tier], h.sign_pitch,
                          srect[0] + (r.sign_tile % 4) * srect[2],
                          srect[1] + (r.sign_tile / 4) * srect[3], srect[2], srect[3],
                          vw / 2 - srect[2] / 2, bounds.top + coords[27]);
        }

        if (w.settings.game_mode == 3 && w.raster.result_sprites && w.racers.size() <= 8) {
            RdProgressCar cars[8]{};
            for (std::size_t i = 0; i < w.racers.size(); ++i) {
                const auto& car = w.racers[i];
                cars[i] = {static_cast<i32>(w.players[i].car_model_id), car.road_section_index,
                           car.current_standing_rank, car.has_quit_or_finished, car.finish_position,
                           car.elimination_frame};
            }
            RdProgressDraw pdraws[18]{};
            const i32 pcount = rd_progress_draw(&w.raster.progress, cars,
                                                static_cast<i32>(w.racers.size()),
                                                static_cast<i32>(view_idx), 0, 0, tier,
                                                static_cast<i32>(w.track.splines.size()),
                                                w.timing.elapsed, pdraws);
            for (i32 i = 0; i < pcount; ++i) {
                renderer.draw_sprite(*w.raster.result_sprites, pdraws[i].sprite,
                                     {pdraws[i].x, pdraws[i].y});
            }
        }

        if (r.start_panel >= 0 && r.start_panel < 4 && !w.raster.normal_panel.empty()) {
            const i32* srect = h.rectangles + 132;
            blit_identity(vw, vh, hud_fg_, w.raster.normal_panel, rd_hud_layouts[1].pitch, srect[0],
                          srect[1] + r.start_panel * srect[3], srect[2], srect[3],
                          vw / 2 - coords[24] / 2, bounds.top + coords[25]);
        }

        if (w.raster.result_sprites) {
            RdFinishHud local_fh = w.finish_hud;
            const auto finish = rd_finish_draw(&local_fh, static_cast<i32>(view_idx),
                                               w.settings.game_mode,
                                               static_cast<i32>(w.racers.size()), r.finish_position,
                                               r.has_quit_or_finished, w.timing.finish, 0, vw,
                                               bounds.top, bounds.bottom, &local_seed);
            if (finish.place >= 1 && finish.place <= 3) {
                const gfx::SpriteTransform tf{finish.scale, 0.0f};
                renderer.draw_sprite(*w.raster.result_sprites,
                                     w.raster.finish_panels[finish.place - 1],
                                     {finish.x, finish.y}, finish.scale ? &tf : nullptr);
            }
        }

        for (std::size_t i = 0; i < w.notifications.size(); ++i) {
            if (!npos[i].visible) continue;
            draw_text_readonly(ctx.fonts, ctx.sprites, renderer, w.notifications[i].text,
                               hud_fonts[nlayout + 1], npos[i].x, npos[i].y, 1);
        }

        upload_overlay_slot(hud_fg_tex_[slot_idx], hud_fg_, vw, vh);
        hud_fg_keys_[slot_idx] = fg_key;
    }
    draw_overlay_slot(target_h, hud_dst, hud_fg_tex_[slot_idx], 3);
}

void GlRaceRenderer::draw_results_overlay(EngineContext& ctx, i32 target_h, const RectI& canvas) {
    const auto& w = ctx.world;
    const auto& res = w.results;
    if (!res.page || w.results_fading()) return;

    const u32 lang = std::min(5u, w.settings.language_id);
    const auto labels = rd_board_text(lang, res.page, w.settings.game_mode,
                                      w.settings.multiplayer_mode,
                                      res.page == 5 && w.qualified(), w.last_track());

    if (res.page == 8) {
        const i32 sh = ctx.primary_surface.height > 0 ? ctx.primary_surface.height : 200;
        if (w.raster.result_layer.size() >= static_cast<std::size_t>(320) * sh) {
            const RectI dst = fit_rect_centered(canvas, 320, sh);
            draw_overlay_buffer(target_h, dst, misc_overlay_tex_,
                                std::span<const u8>(w.raster.result_layer).first(320 * sh), 320, sh,
                                3);
        }
        return;
    }

    if (res.page == 7 && res.award_tier >= 0) {
        overlay_scratch_.assign(640 * 480, 0);
        gfx::Renderer2D renderer;
        if (renderer.configure(overlay_scratch_.data(), 640, 640, 480, 8) &&
            renderer.set_clip(0, 0, 640, 480)) {
            renderer.set_render_lookup(id_lut_.data());
            const i32 place = w.championship_place(0);
            if (place >= 1 && place <= 3 && w.raster.result_sprites) {
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[place - 1],
                                     {(320 - 108) * 256, static_cast<i32>(480 * 102.4)});
            }
            for (const auto& l : w.award_lines(640, 480)) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, l.text, w.hud_fonts[l.slot],
                                   l.x < 0 ? 320 : l.x, l.y, l.x < 0 ? 1 : 0);
            }
            const i32 font = w.hud_fonts[8];
            const std::string_view prompt = labels.prompt ? labels.prompt : "";
            if (!prompt.empty()) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, prompt, font, 320, 460, 1);
            }
            draw_overlay_buffer(target_h, fit_rect_centered(canvas, 640, 480), misc_overlay_tex_,
                                overlay_scratch_, 640, 480, 3);
        }
        return;
    }

    if (res.page == 7 && !w.qualified()) {
        const i32 credits = ctx.game.championship_credits;
        if (credits <= 0 && res.exit == RaceWorldState::Results::none && !w.timing.trial_limit) {
            overlay_scratch_.assign(320 * 200, 0);
            gfx::Renderer2D renderer;
            if (w.raster.result_sprites &&
                renderer.configure(overlay_scratch_.data(), 320, 320, 200, 8) &&
                renderer.set_clip(0, 0, 320, 200)) {
                renderer.set_render_lookup(id_lut_.data());
                const i32 y =
                    static_cast<i32>((std::sin(res.reject_phase) * 200.0 * 0.6 - 51.0) * 256.0);
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.game_over,
                                     {(160 - 76) * 256, y});
                draw_overlay_buffer(target_h, fit_rect_centered(canvas, 320, 200),
                                    misc_overlay_tex_, overlay_scratch_, 320, 200, 3);
            }
        } else if (ctx.menu_graphics.panel_layer.size() >= 320 * 200) {
            const auto slice =
                std::span<const u8>(ctx.menu_graphics.panel_layer).subspan(30 * 320, 140 * 320);
            draw_overlay_buffer(target_h, fit_rect_centered(canvas, 320, 140), misc_overlay_tex_,
                                slice, 320, 140, 3);
        }
        return;
    }

    if (!res.visible || w.raster.result_layer.size() < 320 * 480) return;
    const bool total = (res.page == 5);
    const bool pursue = (w.settings.game_mode == 3);
    const auto& ghost = w.replay.opponent;
    const bool rival = (w.racers.size() == 1 && !ghost.records.empty());

    unsigned row_mask = 0;
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        const auto& r = w.racers[i];
        if (!r.has_quit_or_finished || r.finish_position <= 0) continue;
        if (total) {
            row_mask |= 1u << (r.finish_position - 1);
        } else if (rival) {
            const i32 rank = (ghost.centiseconds * 0.01 <= r.race_time_snapshot) ? 1 : 0;
            row_mask |= (1u << (1 - rank)) | (1u << rank);
        } else {
            row_mask |= 1u << (r.finish_position - 1);
        }
    }
    if (rival) row_mask &= rd_ghost_rows(ghost.centiseconds, w.timing.seconds);

    overlay_scratch_.assign(640 * 480, 0);
    rd_results_blit(w.raster.result_layer.data(), overlay_scratch_.data(), id_lut_.data(), 640, 480,
                    res.page, w.settings.game_mode, row_mask,
                    pursue ? 5 - res.revealed : res.revealed, res.reveal_width);
    draw_overlay_buffer(target_h, fit_rect_centered(canvas, 640, 480), misc_overlay_tex_,
                        overlay_scratch_, 640, 480, 3);
}

void GlRaceRenderer::draw_corners_overlay(EngineContext& ctx, i32 target_h, const RectI& canvas,
                                          HudScale hud_scale_setting) {
    const auto& w = ctx.world;
    const bool border = (!w.settings.screen_size || w.results.page) &&
                        (!w.settings.game_splitscreen || w.timing.merged_view);
    if (!border) return;
    if (!corners_cached_) {
        gfx::Renderer2D renderer;
        for (int i = 0; i < 4; ++i) {
            overlay_scratch_.assign(20 * 20, 0);
            if (!renderer.configure(overlay_scratch_.data(), 20, 20, 20, 8) ||
                !renderer.set_clip(0, 0, 20, 20)) {
                continue;
            }
            renderer.set_render_lookup(id_lut_.data());
            renderer.draw_sprite(ctx.sprites, ctx.menu_graphics.corners[i], {0, 0});
            upload_overlay_slot(corner_tex_[i], overlay_scratch_, 20, 20);
        }
        corners_cached_ = true;
    }
    const i32 S = compute_hud_scale(canvas.h, hud_scale_setting);
    const i32 sz = 20 * S;
    for (int i = 0; i < 4; ++i) {
        const RectI dst = {
            (i & 1) ? (canvas.x + canvas.w - sz) : canvas.x,
            (i & 2) ? (canvas.y + canvas.h - sz) : canvas.y,
            sz,
            sz,
        };
        draw_overlay_slot(target_h, dst, corner_tex_[i], 3);
    }
}

void GlRaceRenderer::draw_pause_overlay(const EngineContext& ctx, i32 target_h,
                                        const RectI& canvas) {
    if (!ctx.platform.race_paused) return;
    const auto& scratch = ctx.world.pause.scratch;
    if (scratch.size() < kPauseLayerOffset + kPauseLayerBytes) return;
    const u8* layer = scratch.data() + kPauseLayerOffset;

    i32 top_row = 100, bot_row = -1;
    for (i32 y = 0; y < 100; ++y) {
        const u8* row = layer + y * 320;
        for (i32 x = 0; x < 320; ++x) {
            if (row[x] != 0) {
                if (y < top_row) top_row = y;
                bot_row = y;
                break;
            }
        }
    }
    if (bot_row < top_row) {
        top_row = 0;
        bot_row = 99;
    }
    const i32 h = bot_row - top_row + 1;
    const i32 scale = std::clamp(std::min(canvas.w / 360, canvas.h / 220), 1, 6);
    const i32 dw = 320 * scale;
    const i32 dh = h * scale;
    const RectI dst = {canvas.x + (canvas.w - dw) / 2, canvas.y + (canvas.h - dh) / 2, dw, dh};
    draw_overlay_buffer(target_h, dst, misc_overlay_tex_,
                        std::span<const u8>(layer + top_row * 320, h * 320), 320, h, 3);
}

void GlRaceRenderer::render_race(EngineContext& ctx, int fb_w, int fb_h, const EnhancedConfig& cfg,
                                 const InterpolationState* interp, f64 alpha) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;

    const u64 t_render_start = SDL_GetTicksNS();
    last_stats_ = RaceRenderStats{};

    const auto& w = ctx.world;
    const bool split = (w.settings.game_splitscreen != 0) && !w.timing.merged_view &&
                       w.racers.size() >= 2 && w.cameras.size() >= 2;
    const auto layout = compute_viewport_layout(fb_w, fb_h, cfg, split);

    if (!ensure_idx_fbos(layout.render_w, layout.render_h)) return;
    const i32 target_w = idx_w_;
    const i32 target_h = idx_h_;

    last_stats_.render_w = target_w;
    last_stats_.render_h = target_h;
    last_stats_.view_count = layout.view_count;
    last_stats_.hud_scale = compute_hud_scale(layout.canvas.h, cfg.hud_scale);

    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;
    gl_->Viewport(0, 0, target_w, target_h);
    const GLuint zero_px[4] = {0u, 0u, 0u, 0u};
    gl_->ClearBufferuiv(GL_COLOR, 0, zero_px);

    const u64 t_sync_start = SDL_GetTicksNS();
    sync_sheets(ctx.lisa.textures);
    sync_palette_and_luts(ctx);
    last_stats_.sync_ms = static_cast<f64>(SDL_GetTicksNS() - t_sync_start) * 1e-6;

    for (i32 v = 0; v < layout.view_count; ++v) {
        const RectI& vp = layout.views[v];
        set_viewport_top_down(target_h, vp, true);
        render_scene_viewport(ctx, static_cast<std::size_t>(v), target_h, vp, layout.scale_x,
                              layout.scale_y, layout.depth_bias, interp, alpha);
    }

    // Seal enclosed 1..R px T-junction cracks across all viewports via zero-blit ping-pong
    const u64 t_seam_start = SDL_GetTicksNS();
    run_seam_seal_pass(target_h, layout);
    last_stats_.seam_ms += static_cast<f64>(SDL_GetTicksNS() - t_seam_start) * 1e-6;

    for (i32 v = 0; v < layout.view_count; ++v) {
        const RectI& vp = layout.views[v];
        const u64 t_hud_vp = SDL_GetTicksNS();
        draw_hud_viewport(ctx, static_cast<std::size_t>(v), target_h, vp, cfg.hud_scale, interp,
                          alpha);
        last_stats_.hud_overlay_ms += static_cast<f64>(SDL_GetTicksNS() - t_hud_vp) * 1e-6;
    }

    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;

    const u64 t_ov_start = SDL_GetTicksNS();
    const bool use_interp = (interp != nullptr) && interp->ready();
    const f64 cd = use_interp ? interp->interpolated_countdown(alpha) : w.timing.countdown;
    if (cd >= 0.0 && cd < 100.0) {
        draw_wave_overlay(target_h, layout.canvas, static_cast<f32>(cd));
    }

    const bool fading = w.results_fading();
    if (w.results.page && !fading) {
        draw_results_overlay(ctx, target_h, layout.canvas);
    }

    draw_corners_overlay(ctx, target_h, layout.canvas, cfg.hud_scale);

    if (fading) {
        const f64 fade = use_interp ? interp->interpolated_results_fade(alpha)
                                    : static_cast<f64>(w.results.fade);
        draw_wave_overlay(target_h, layout.canvas, static_cast<f32>(fade));
    }

    draw_pause_overlay(ctx, target_h, layout.canvas);
    last_stats_.hud_overlay_ms += static_cast<f64>(SDL_GetTicksNS() - t_ov_start) * 1e-6;

    // Resolve RG8UI palette indices -> RGBA8 default framebuffer 0 (with black pillarbox/divider)
    const u64 t_res_start = SDL_GetTicksNS();
    resolve_to_screen(fb_w, fb_h, layout);
    const u64 t_render_end = SDL_GetTicksNS();
    last_stats_.resolve_ms = static_cast<f64>(t_render_end - t_res_start) * 1e-6;
    last_stats_.total_ms = static_cast<f64>(t_render_end - t_render_start) * 1e-6;
}

} // namespace rd::enhanced
