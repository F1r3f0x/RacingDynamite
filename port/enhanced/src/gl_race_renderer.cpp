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
uniform sampler2D uPalette;
uniform usampler2D uActiveShadeRaw;
uniform sampler2D uLutBlend;
uniform int uTotalLayers;

out vec4 FragColor;

uint sample_sheet_index(vec2 uv) {
    int tx = int(floor(uv.x)) & 255;
    int ty = int(floor(uv.y)) & 255;
    int addr = vByteOffset + (ty << 8) + tx;
    int layer = clamp(addr >> 16, 0, max(0, uTotalLayers - 1));
    return texelFetch(uSheets, ivec3(addr & 255, (addr >> 8) & 255, layer), 0).r;
}

void main() {
    if (vMode == 0) {
        int colorIdx = int(floor(vUv.y + 0.5)) & 255;
        vec3 rgb = texelFetch(uPalette, ivec2(colorIdx, 0), 0).rgb;
        FragColor = vec4(rgb, 0.0);
    } else if (vMode == 1) {
        int shadeIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        int colorIdx = int(floor(vUv.y + 0.5)) & 255;
        uint idx = texelFetch(uActiveShadeRaw, ivec2(shadeIdx, colorIdx), 0).r;
        vec3 rgb = texelFetch(uPalette, ivec2(int(idx), 0), 0).rgb;
        FragColor = vec4(rgb, 0.0);
    } else if (vMode == 2) {
        uint idx = sample_sheet_index(vUv);
        vec3 rgb = texelFetch(uPalette, ivec2(int(idx), 0), 0).rgb;
        FragColor = vec4(rgb, 0.0);
    } else if (vMode == 3) {
        uint idx = sample_sheet_index(vUv);
        vec4 bm = texelFetch(uLutBlend, ivec2(int(idx), clamp(vLutId, 0, 3)), 0);
        if (bm.a >= 0.999 && dot(bm.rgb, bm.rgb) < 1e-6) discard;
        FragColor = bm;
    } else {
        int rowIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        vec4 bm = texelFetch(uLutBlend, ivec2(rowIdx, clamp(vLutId, 0, 3)), 0);
        if (bm.a >= 0.999 && dot(bm.rgb, bm.rgb) < 1e-6) discard;
        FragColor = bm;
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

const char* kOverlayFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uTex;
uniform sampler2D uLutBlend;
uniform int uLutRow;
out vec4 FragColor;
void main() {
    ivec2 sz = textureSize(uTex, 0);
    ivec2 p = clamp(ivec2(vUv * vec2(sz)), ivec2(0), sz - ivec2(1));
    uint idx = texelFetch(uTex, p, 0).r;
    if (idx == 0u) discard;
    vec4 bm = texelFetch(uLutBlend, ivec2(int(idx), clamp(uLutRow, 0, 3)), 0);
    if (bm.a >= 0.999 && dot(bm.rgb, bm.rgb) < 1e-6) discard;
    FragColor = bm;
}
)GLSL";

const char* kWaveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uGrad;
uniform sampler2D uLutBlend;
uniform vec2 uCanvas;
uniform float uProgress;
out vec4 FragColor;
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
    vec4 bm = texelFetch(uLutBlend, ivec2(int(lighting), 3), 0);
    if (bm.a >= 0.999 && dot(bm.rgb, bm.rgb) < 1e-6) discard;
    FragColor = bm;
}
)GLSL";

const char* kBlitFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    FragColor = vec4(texture(uTex, vUv).rgb, 1.0);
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

i32 clamp_bucket(i32 d) noexcept {
    return std::clamp<i32>(d, 0, 5999);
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
    if (fbo_) gl_->DeleteFramebuffers(1, &fbo_);
    if (fbo_tex_) gl_->DeleteTextures(1, &fbo_tex_);
    if (sheets_tex_) gl_->DeleteTextures(1, &sheets_tex_);
    if (palette_tex_) gl_->DeleteTextures(1, &palette_tex_);
    if (active_shade_raw_tex_) gl_->DeleteTextures(1, &active_shade_raw_tex_);
    if (lut_blend_tex_) gl_->DeleteTextures(1, &lut_blend_tex_);
    if (overlay_tex_) gl_->DeleteTextures(1, &overlay_tex_);
    if (wave_tex_) gl_->DeleteTextures(1, &wave_tex_);

    if (scene_vbo_) gl_->DeleteBuffers(1, &scene_vbo_);
    if (scene_vao_) gl_->DeleteVertexArrays(1, &scene_vao_);
    if (scene_prog_) gl_->DeleteProgram(scene_prog_);

    if (overlay_vbo_) gl_->DeleteBuffers(1, &overlay_vbo_);
    if (overlay_vao_) gl_->DeleteVertexArrays(1, &overlay_vao_);
    if (overlay_prog_) gl_->DeleteProgram(overlay_prog_);

    if (wave_vbo_) gl_->DeleteBuffers(1, &wave_vbo_);
    if (wave_vao_) gl_->DeleteVertexArrays(1, &wave_vao_);
    if (wave_prog_) gl_->DeleteProgram(wave_prog_);

    if (blit_vbo_) gl_->DeleteBuffers(1, &blit_vbo_);
    if (blit_vao_) gl_->DeleteVertexArrays(1, &blit_vao_);
    if (blit_prog_) gl_->DeleteProgram(blit_prog_);

    fbo_ = fbo_tex_ = 0;
    fbo_w_ = fbo_h_ = 0;
    sheets_tex_ = palette_tex_ = active_shade_raw_tex_ = lut_blend_tex_ = 0;
    overlay_tex_ = wave_tex_ = 0;
    overlay_tex_w_ = overlay_tex_h_ = 0;
    total_layers_ = 0;
    palette_valid_ = false;
    active_shade_raw_hash_ = 0;
    active_shade_raw_ptr_ = nullptr;
    active_shade_raw_size_ = 0;
    sheet_cache_.clear();
    sheet_base_bytes_.clear();
    lut_cache_ = {};
    scene_vbo_ = scene_vao_ = scene_prog_ = 0;
    overlay_vbo_ = overlay_vao_ = overlay_prog_ = 0;
    wave_vbo_ = wave_vao_ = wave_prog_ = 0;
    blit_vbo_ = blit_vao_ = blit_prog_ = 0;
    gl_ = nullptr;
}

bool GlRaceRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    api.GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &max_array_layers_);
    if (max_array_layers_ < 1) max_array_layers_ = 256;

    // Scene 3D program
    scene_prog_ = link_program(api, kSceneVert, kSceneFrag, error);
    if (!scene_prog_) return false;
    scene_u_sheets_ = api.GetUniformLocation(scene_prog_, "uSheets");
    scene_u_palette_ = api.GetUniformLocation(scene_prog_, "uPalette");
    scene_u_active_shade_ = api.GetUniformLocation(scene_prog_, "uActiveShadeRaw");
    scene_u_lut_blend_ = api.GetUniformLocation(scene_prog_, "uLutBlend");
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

    // Indexed 2D overlay program
    overlay_prog_ = link_program(api, kQuadVert, kOverlayFrag, error);
    if (!overlay_prog_) return false;
    overlay_u_tex_ = api.GetUniformLocation(overlay_prog_, "uTex");
    overlay_u_lut_blend_ = api.GetUniformLocation(overlay_prog_, "uLutBlend");
    overlay_u_lut_row_ = api.GetUniformLocation(overlay_prog_, "uLutRow");
    make_quad_vao(overlay_vao_, overlay_vbo_);

    // Wave transition program
    wave_prog_ = link_program(api, kQuadVert, kWaveFrag, error);
    if (!wave_prog_) return false;
    wave_u_grad_ = api.GetUniformLocation(wave_prog_, "uGrad");
    wave_u_lut_blend_ = api.GetUniformLocation(wave_prog_, "uLutBlend");
    wave_u_canvas_ = api.GetUniformLocation(wave_prog_, "uCanvas");
    wave_u_progress_ = api.GetUniformLocation(wave_prog_, "uProgress");
    make_quad_vao(wave_vao_, wave_vbo_);

    // FBO blit program
    blit_prog_ = link_program(api, kQuadVert, kBlitFrag, error);
    if (!blit_prog_) return false;
    blit_u_tex_ = api.GetUniformLocation(blit_prog_, "uTex");
    make_quad_vao(blit_vao_, blit_vbo_);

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

    api.GenTextures(1, &active_shade_raw_tex_);
    api.BindTexture(GL_TEXTURE_2D, active_shade_raw_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, 256, 256, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                   zero_layer.data());

    api.GenTextures(1, &lut_blend_tex_);
    api.BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256, 4, 0, GL_RGBA, GL_FLOAT, lut_rgba_.data());

    api.GenTextures(1, &overlay_tex_);
    api.BindTexture(GL_TEXTURE_2D, overlay_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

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
        entry.ptr = span.data();
        entry.size = span.size();
        entry.hash = h;
    }
}

void GlRaceRenderer::sync_palette_and_luts(const EngineContext& ctx) {
    const auto& pal = ctx.primary_surface.palette;
    bool pal_changed = !palette_valid_ || (std::memcmp(pal.data(), cached_palette_.data(), 768) != 0);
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
        r.table,
        r.shade,
        r.transparency,
        r.panel_lookup,
    };

    if (r.table.size() >= 65536) {
        const u64 h = hash_sample(r.table);
        if (active_shade_raw_ptr_ != r.table.data() || active_shade_raw_size_ != r.table.size() ||
            active_shade_raw_hash_ != h) {
            gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
            gl_->BindTexture(GL_TEXTURE_2D, active_shade_raw_tex_);
            gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 256, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                               r.table.data());
            active_shade_raw_ptr_ = r.table.data();
            active_shade_raw_size_ = r.table.size();
            active_shade_raw_hash_ = h;
        }
    }

    bool any_lut_changed = pal_changed;
    for (std::size_t row = 0; row < 4; ++row) {
        const auto lut = luts[row];
        auto& entry = lut_cache_[row];
        const u64 h = hash_sample(lut);
        if (!pal_changed && entry.ptr == lut.data() && entry.size == lut.size() && entry.hash == h) {
            continue;
        }
        fit_lut_blend_table(lut, pal, entry.fitted);
        entry.ptr = lut.data();
        entry.size = lut.size();
        entry.hash = h;
        any_lut_changed = true;
        for (std::size_t s = 0; s < 256; ++s) {
            const auto& e = entry.fitted[s];
            const std::size_t base = (row * 256 + s) * 4;
            lut_rgba_[base + 0] = e.add_r;
            lut_rgba_[base + 1] = e.add_g;
            lut_rgba_[base + 2] = e.add_b;
            lut_rgba_[base + 3] = e.mul;
        }
    }

    if (any_lut_changed) {
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 4, GL_RGBA, GL_FLOAT, lut_rgba_.data());
    }
}

bool GlRaceRenderer::ensure_fbo(i32 w, i32 h) {
    if (fbo_ && fbo_w_ == w && fbo_h_ == h) return true;
    if (fbo_) {
        gl_->DeleteFramebuffers(1, &fbo_);
        fbo_ = 0;
    }
    if (fbo_tex_) {
        gl_->DeleteTextures(1, &fbo_tex_);
        fbo_tex_ = 0;
    }
    gl_->GenTextures(1, &fbo_tex_);
    gl_->BindTexture(GL_TEXTURE_2D, fbo_tex_);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    gl_->GenFramebuffers(1, &fbo_);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, fbo_);
    gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex_, 0);
    const bool ok = (gl_->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!ok) {
        gl_->DeleteFramebuffers(1, &fbo_);
        gl_->DeleteTextures(1, &fbo_tex_);
        fbo_ = fbo_tex_ = 0;
        fbo_w_ = fbo_h_ = 0;
        return false;
    }
    fbo_w_ = w;
    fbo_h_ = h;
    return true;
}

void GlRaceRenderer::blit_fbo_to_screen(i32 fb_w, i32 fb_h) {
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);

    const f64 s = std::min(static_cast<f64>(fb_w) / std::max(1, fbo_w_),
                           static_cast<f64>(fb_h) / std::max(1, fbo_h_));
    const i32 dw = std::max(1, static_cast<i32>(std::lround(fbo_w_ * s)));
    const i32 dh = std::max(1, static_cast<i32>(std::lround(fbo_h_ * s)));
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

    const bool exact_int = (dw % fbo_w_ == 0) && (dh % fbo_h_ == 0);
    gl_->UseProgram(blit_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, fbo_tex_);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, exact_int ? GL_NEAREST : GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, exact_int ? GL_NEAREST : GL_LINEAR);
    gl_->Uniform1i(blit_u_tex_, 0);
    gl_->BindVertexArray(blit_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, blit_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->BindVertexArray(0);
}

void GlRaceRenderer::set_viewport_top_down(i32 target_h, const RectI& r, bool scissor) {
    const i32 gl_y = target_h - (r.y + r.h);
    gl_->Viewport(r.x, gl_y, r.w, r.h);
    if (scissor) {
        gl_->Enable(GL_SCISSOR_TEST);
        gl_->Scissor(r.x, gl_y, r.w, r.h);
    } else {
        gl_->Disable(GL_SCISSOR_TEST);
    }
}

void GlRaceRenderer::flush_scene_verts() {
    if (scene_verts_.empty()) return;
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_ONE, GL_SRC_ALPHA);
    gl_->UseProgram(scene_prog_);

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    gl_->Uniform1i(scene_u_sheets_, 0);

    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
    gl_->Uniform1i(scene_u_palette_, 1);

    gl_->ActiveTexture(GL_TEXTURE2);
    gl_->BindTexture(GL_TEXTURE_2D, active_shade_raw_tex_);
    gl_->Uniform1i(scene_u_active_shade_, 2);

    gl_->ActiveTexture(GL_TEXTURE3);
    gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
    gl_->Uniform1i(scene_u_lut_blend_, 3);

    gl_->Uniform1i(scene_u_total_layers_, total_layers_);

    gl_->BindVertexArray(scene_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, scene_vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(scene_verts_.size() * sizeof(SceneVertex)),
                    scene_verts_.data(), GL_STREAM_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(scene_verts_.size()));
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
    scene_verts_.clear();
}

void GlRaceRenderer::push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0,
                                  f32 u1, f32 v1, i32 mode, i32 lut_id, i32 byte_offset) {
    const f32 nx0 = (x0 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 nx1 = (x1 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 ny0 = 1.0f - (y0 / static_cast<f32>(vp.h)) * 2.0f;
    const f32 ny1 = 1.0f - (y1 / static_cast<f32>(vp.h)) * 2.0f;
    const SceneVertex a{nx0, ny0, 0.0f, 1.0f, u0, v0, mode, lut_id, byte_offset, 0};
    const SceneVertex b{nx1, ny0, 0.0f, 1.0f, u1, v0, mode, lut_id, byte_offset, 0};
    const SceneVertex c{nx1, ny1, 0.0f, 1.0f, u1, v1, mode, lut_id, byte_offset, 0};
    const SceneVertex d{nx0, ny1, 0.0f, 1.0f, u0, v1, mode, lut_id, byte_offset, 0};
    scene_verts_.push_back(a);
    scene_verts_.push_back(b);
    scene_verts_.push_back(c);
    scene_verts_.push_back(a);
    scene_verts_.push_back(c);
    scene_verts_.push_back(d);
}

void GlRaceRenderer::push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                                     const SceneVertex& c) {
    const i32 bi = clamp_bucket(bucket);
    const i32 idx = static_cast<i32>(bucket_items_.size());
    bucket_items_.push_back({bucket_heads_[bi], a, b, c});
    bucket_heads_[bi] = idx;
}

void GlRaceRenderer::render_scene_viewport(const EngineContext& ctx, std::size_t view_idx,
                                           const RectI& vp, f64 scale_x, f64 scale_y,
                                           f64 depth_bias, const InterpolationState* interp,
                                           f64 alpha) {
    const auto& w = ctx.world;
    const auto& lisa = ctx.lisa;
    if (w.racers.empty() || w.cameras.empty()) return;

    // Sky/background fill for this viewport
    const i32 track_idx = std::clamp(w.track.index, 0, 6);
    const auto& bg_rgb = ctx.primary_surface.palette[kTrackBg[track_idx]];
    gl_->ClearColor(bg_rgb.r / 255.0f, bg_rgb.g / 255.0f, bg_rgb.b / 255.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);

    scene_verts_.clear();
    if (track_idx == 2) {
        // CARIB special horizon sky band generalized cleanly for arbitrary viewport height
        const f32 band_h = static_cast<f32>(std::lround(vp.h * 25.0 / 200.0));
        push_2d_quad(vp, 0.0f, 0.0f, static_cast<f32>(vp.w), band_h, 0.0f, 114.0f, 0.0f, 114.0f,
                     0, 0, 0);
        flush_scene_verts();
    }

    // Read-only camera setup (interpolated when available)
    const bool use_interp = (interp != nullptr) && interp->ready();
    gfx::LisaCamera cam = lisa.camera;
    if (use_interp) {
        cam = interp->interpolated_camera(view_idx, alpha);
    } else {
        w.set_race_view(cam, view_idx);
    }
    const i32 vis_region = view_idx
                               ? (view_idx < w.cameras.size() ? w.cameras[view_idx].region : 0)
                               : (w.timing.finish < 120 &&
                                          static_cast<std::size_t>(w.results.leader) <
                                              w.cameras.size()
                                      ? w.cameras[w.results.leader].region
                                      : 0);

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

    candidates_.clear();
    const auto& objs = lisa.spatial_objects;
    for (u32 i = 0; i < objs.size(); ++i) {
        const auto& obj = objs[i];
        if (!obj.linked || obj.released || obj.binding.mesh.empty()) continue;
        const i16 reg = static_cast<i16>(obj.binding.option_c);
        if (vis_region && reg && reg != vis_region) continue;
        const f64 rad = obj.binding.radius ? static_cast<f64>(obj.binding.radius) : 500.0;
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
            const f64 rad = objs[h].binding.radius ? static_cast<f64>(objs[h].binding.radius) : 500.0;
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
                                i32 byte_offset) -> SceneVertex {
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
            0,
        };
    };

    auto make_clip_vert = [&](const ProjectedVertex& pv, f32 u, f32 v, i32 mode, i32 lut_id,
                              i32 byte_offset) -> SceneVertex {
        const ClipPos cp = to_clip_space(basis, pv);
        return {cp.x, cp.y, cp.z, cp.w, u, v, mode, lut_id, byte_offset, 0};
    };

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

        f64 rx, ry, rz;
        std::array<f64, 9> om{};
        if (use_interp) {
            const auto pose = interp->interpolated_object(obj_idx, alpha);
            rx = pose.position[0] - basis.cam_pos[0];
            ry = pose.position[1] - basis.cam_pos[1];
            rz = pose.position[2] - basis.cam_pos[2];
            om = build_object_matrix_f64(basis, pose.angles_tenths, pose.has_rotation);
        } else {
            rx = static_cast<f64>(obj.position[0]) - basis.cam_pos[0];
            ry = static_cast<f64>(obj.position[1]) - basis.cam_pos[1];
            rz = static_cast<f64>(obj.position[2]) - basis.cam_pos[2];
            om = build_object_matrix(basis, obj.parameter, lisa.sine);
        }
        const auto& vm = basis.view_mat;
        const f64 bx = vm[0] * rx + vm[1] * ry + vm[2] * rz;
        const f64 by = vm[3] * rx + vm[4] * ry + vm[5] * rz;
        const f64 bz = vm[6] * rx + vm[7] * ry + vm[8] * rz;

        proj_verts_.resize(vcount);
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

        bool extended_run = false;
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
                const i32 mode = (op == 1) ? 1 : 4;
                const f32 u = (op == 1) ? 0.0f : static_cast<f32>(color & 255u);
                const f32 v = (op == 1) ? static_cast<f32>(color & 255u) : 0.0f;
                const SceneVertex a = make_screen_vert(pv.screen_x - pt_half, pv.screen_y - pt_half, u, v, mode, 0, 0);
                const SceneVertex b = make_screen_vert(pv.screen_x + pt_half, pv.screen_y - pt_half, u, v, mode, 0, 0);
                const SceneVertex c = make_screen_vert(pv.screen_x + pt_half, pv.screen_y + pt_half, u, v, mode, 0, 0);
                const SceneVertex e = make_screen_vert(pv.screen_x - pt_half, pv.screen_y + pt_half, u, v, mode, 0, 0);
                push_bucket_tri(d, a, b, c);
                push_bucket_tri(d, a, c, e);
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
                const i32 mode = (op == 13) ? 4 : 1;
                const f32 s0 = (op == 13) ? static_cast<f32>((payload[0] >> 8) & 255u) : 0.0f;
                const f32 s1 = (op == 13) ? static_cast<f32>((payload[1] >> 8) & 255u) : 0.0f;
                const f32 col = (op == 13) ? 0.0f : static_cast<f32>(payload[0] & 255u);
                const SceneVertex v0 = make_screen_vert(a.screen_x + nx, a.screen_y + ny, s0, col, mode, 0, 0);
                const SceneVertex v1 = make_screen_vert(b.screen_x + nx, b.screen_y + ny, s1, col, mode, 0, 0);
                const SceneVertex v2 = make_screen_vert(b.screen_x - nx, b.screen_y - ny, s1, col, mode, 0, 0);
                const SceneVertex v3 = make_screen_vert(a.screen_x - nx, a.screen_y - ny, s0, col, mode, 0, 0);
                push_bucket_tri(d, v0, v1, v2);
                push_bucket_tri(d, v0, v2, v3);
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
                    lut_id = 0; // active_shade
                } else {
                    w_fp16 = 0.003952569328248501 * basis.scale_y * w_in;
                    h_fp16 = 0.004820206304829848 * basis.scale_y * h_in;
                    lut_id = 1; // shade (.SHD)
                }
                const f64 half_w = std::abs(du * (w_fp16 / 65536.0)) * 0.5;
                const f64 half_h = std::abs(dv * (h_fp16 / 65536.0)) * 0.5;
                if (half_w < 0.1 || half_h < 0.1) continue;
                i32 d = static_cast<i32>(pv.depth_lisa * 2.8) >> 4;
                if (material >= 100) d -= 92;
                const i32 byte_off = sheet_base + page_offset;
                const f32 fu0 = static_cast<f32>(u0), fv0 = static_cast<f32>(v0);
                const f32 fu1 = static_cast<f32>(u1), fv1 = static_cast<f32>(v1);
                const SceneVertex a = make_screen_vert(pv.screen_x - half_w, pv.screen_y - half_h, fu0, fv0, 3, lut_id, byte_off);
                const SceneVertex b = make_screen_vert(pv.screen_x + half_w, pv.screen_y - half_h, fu1, fv0, 3, lut_id, byte_off);
                const SceneVertex c = make_screen_vert(pv.screen_x + half_w, pv.screen_y + half_h, fu1, fv1, 3, lut_id, byte_off);
                const SceneVertex e = make_screen_vert(pv.screen_x - half_w, pv.screen_y + half_h, fu0, fv1, 3, lut_id, byte_off);
                push_bucket_tri(d, a, b, c);
                push_bucket_tri(d, a, c, e);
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
                i32 mode;
                f32 u, v;
                if (op == 20) {
                    if (material >= 100) d -= 76;
                    mode = 4;
                    u = static_cast<f32>(payload & 255u);
                    v = 0.0f;
                } else {
                    apply_primitive_material_bias(d, material);
                    mode = 1;
                    u = 0.0f;
                    v = static_cast<f32>(payload & 255u);
                }
                push_bucket_tri(d, make_clip_vert(p0, u, v, mode, 0, 0),
                                make_clip_vert(p1, u, v, mode, 0, 0),
                                make_clip_vert(p2, u, v, mode, 0, 0));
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
                if (opaque) {
                    if (op == 21 || extended_run) d -= 80;
                    apply_primitive_material_bias(d, material);
                } else {
                    if (op == 22 || op == 23) d -= 80;
                    if (material >= 100) d -= 92;
                }
                const i32 mode = opaque ? 2 : 3;
                const i32 lut_id = (op == 18 || op == 22) ? 2 : 0; // transparency vs active_shade
                const i32 byte_off = sheet_base + static_cast<i32>(page_offset);
                push_bucket_tri(
                    d,
                    make_clip_vert(p0, uv[0] / 256.0f, uv[1] / 256.0f, mode, lut_id, byte_off),
                    make_clip_vert(p1, uv[2] / 256.0f, uv[3] / 256.0f, mode, lut_id, byte_off),
                    make_clip_vert(p2, uv[4] / 256.0f, uv[5] / 256.0f, mode, lut_id, byte_off));
            }
        }
    }

    // Flatten strictly back-to-front (bucket 5999 down to 0) matching Lisa_FlattenDepthBuckets
    scene_verts_.reserve(bucket_items_.size() * 3);
    for (i32 b = 5999; b >= 0; --b) {
        for (i32 idx = bucket_heads_[b]; idx >= 0; idx = bucket_items_[idx].next) {
            const auto& item = bucket_items_[idx];
            scene_verts_.push_back(item.v0);
            scene_verts_.push_back(item.v1);
            scene_verts_.push_back(item.v2);
        }
    }
    flush_scene_verts();
}

void GlRaceRenderer::draw_overlay_buffer(i32 target_h, const RectI& dst, std::span<const u8> pixels,
                                         i32 tex_w, i32 tex_h, i32 lut_row) {
    if (tex_w <= 0 || tex_h <= 0 || dst.w <= 0 || dst.h <= 0 ||
        pixels.size() < static_cast<std::size_t>(tex_w) * tex_h) {
        return;
    }
    set_viewport_top_down(target_h, dst, false);
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->ActiveTexture(GL_TEXTURE4);
    gl_->BindTexture(GL_TEXTURE_2D, overlay_tex_);
    if (tex_w != overlay_tex_w_ || tex_h != overlay_tex_h_) {
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, tex_w, tex_h, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                        pixels.data());
        overlay_tex_w_ = tex_w;
        overlay_tex_h_ = tex_h;
    } else {
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tex_w, tex_h, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                           pixels.data());
    }

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 1.0f,
    };

    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_ONE, GL_SRC_ALPHA);
    gl_->UseProgram(overlay_prog_);
    gl_->Uniform1i(overlay_u_tex_, 4);
    gl_->ActiveTexture(GL_TEXTURE3);
    gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
    gl_->Uniform1i(overlay_u_lut_blend_, 3);
    gl_->Uniform1i(overlay_u_lut_row_, lut_row);

    gl_->BindVertexArray(overlay_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlRaceRenderer::draw_wave_overlay(i32 target_h, const RectI& canvas, f32 progress) {
    set_viewport_top_down(target_h, canvas, false);
    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_ONE, GL_SRC_ALPHA);
    gl_->UseProgram(wave_prog_);
    gl_->ActiveTexture(GL_TEXTURE5);
    gl_->BindTexture(GL_TEXTURE_2D, wave_tex_);
    gl_->Uniform1i(wave_u_grad_, 5);
    gl_->ActiveTexture(GL_TEXTURE3);
    gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
    gl_->Uniform1i(wave_u_lut_blend_, 3);
    gl_->Uniform2f(wave_u_canvas_, static_cast<f32>(canvas.w), static_cast<f32>(canvas.h));
    gl_->Uniform1f(wave_u_progress_, progress);

    gl_->BindVertexArray(wave_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, wave_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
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

    const std::size_t buf_size = static_cast<std::size_t>(vw) * vh;
    hud_bg_.assign(buf_size, 0);
    hud_fg_.assign(buf_size, 0);

    gfx::Renderer2D renderer;
    u32 local_seed = w.ai_random;
    const auto bounds = rd_hud_bounds(0, 0, vw, vh, w.cameras[view_idx].height_offset,
                                      ctx.platform.race_paused, &local_seed);

    const auto& inst = w.instruments[tier];
    const auto& sys = ctx.fonts.system_fonts;
    const std::array<i32, 9> hud_fonts = {
        inst[0], inst[1], inst[2], sys[0], sys[1], sys[4], sys[3], sys[6], sys[7],
    };

    // Background HUD layer: readouts, speedometer dial, gear, turbo frame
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
    const i32 gear = static_cast<i32>(r.gear_frame);
    if (gear >= 0 && gear <= 8) {
        blit_hud_rect(vw, vh, hud_bg_, tier == 2 ? w.raster.wide_gears : sheet, h, 4 + gear,
                      bounds.right + coords[3], bounds.bottom + coords[4]);
    }
    blit_hud_rect(vw, vh, hud_bg_, sheet, h, 27, bounds.right + coords[13],
                  bounds.bottom + coords[14]);

    const RectI hud_dst = {vp.x, vp.y, vw * S, vh * S};
    draw_overlay_buffer(target_h, hud_dst, hud_bg_, vw, vh, 3);

    // Vector speedometer needle & turbo bar rendered directly at native viewport resolution
    set_viewport_top_down(target_h, vp, true);
    scene_verts_.clear();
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
                0,
            };
        };
        scene_verts_.push_back(vtx(x0, y0));
        scene_verts_.push_back(vtx(x1, y1));
        scene_verts_.push_back(vtx(x2, y2));
    };

    f64 local_angle = (interp && interp->ready()) ? interp->interpolated_needle(view_idx, alpha)
                                                  : r.needle_angle;
    int pts[6]{};
    rd_hud_needle(&local_angle, r.rpm, bounds.dial_right + coords[9],
                  bounds.dial_bottom + coords[10], coords[11], coords[12], pts);
    const u8 needle_col = w.raster.panel_lookup[196u << 8];
    push_hud_tri(static_cast<f32>(pts[0]), static_cast<f32>(pts[1]),
                 static_cast<f32>(pts[2]), static_cast<f32>(pts[3]),
                 static_cast<f32>(pts[4]), static_cast<f32>(pts[5]), needle_col);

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
    flush_scene_verts();

    // Foreground HUD layer: dial hub, speed digits, turbo icon, road sign, pursue bar, start lights, finish panel, notices
    if (!renderer.configure(hud_fg_.data(), vw, vw, vh, 8) || !renderer.set_clip(0, 0, vw, vh)) {
        return;
    }
    renderer.set_render_lookup(id_lut_.data());

    blit_hud_rect(vw, vh, hud_fg_, sheet, h, 26, bounds.dial_right + coords[7],
                  bounds.dial_bottom + coords[8]);
    draw_text_readonly(ctx.fonts, ctx.sprites, renderer,
                       RacerState::speed_text(w.physics[view_idx].speed), hud_fonts[2],
                       vw + h.text[6], vh + h.text[7], 0);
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
                                           w.settings.game_mode, static_cast<i32>(w.racers.size()),
                                           r.finish_position, r.has_quit_or_finished,
                                           w.timing.finish, 0, vw, bounds.top, bounds.bottom,
                                           &local_seed);
        if (finish.place >= 1 && finish.place <= 3) {
            const gfx::SpriteTransform tf{finish.scale, 0.0f};
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.finish_panels[finish.place - 1],
                                 {finish.x, finish.y}, finish.scale ? &tf : nullptr);
        }
    }

    const i32 nlayout = tier ? 7 : 6;
    const RdNoticeView nviews[2] = {{0, vw, vh}, {0, vw, vh}};
    RdRaceTextPosition npos[5]{};
    rd_notice_draw(w.notifications.data(), nviews, vw, nlayout, npos);
    for (std::size_t i = 0; i < w.notifications.size(); ++i) {
        if (!npos[i].visible) continue;
        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, w.notifications[i].text,
                           hud_fonts[nlayout + 1], npos[i].x, npos[i].y, 1);
    }

    draw_overlay_buffer(target_h, hud_dst, hud_fg_, vw, vh, 3);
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
            draw_overlay_buffer(target_h, dst,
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
            const i32 font = w.hud_fonts[8];
            const std::string_view prompt = labels.prompt ? labels.prompt : "";
            if (!prompt.empty()) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, prompt, font, 320, 460, 1);
            }
            draw_overlay_buffer(target_h, fit_rect_centered(canvas, 640, 480), overlay_scratch_,
                                640, 480, 3);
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
                const i32 y = static_cast<i32>((std::sin(res.reject_phase) * 200.0 * 0.6 - 51.0) * 256.0);
                renderer.draw_sprite(*w.raster.result_sprites, w.raster.game_over,
                                     {(160 - 76) * 256, y});
                draw_overlay_buffer(target_h, fit_rect_centered(canvas, 320, 200), overlay_scratch_,
                                    320, 200, 3);
            }
        } else if (ctx.menu_graphics.panel_layer.size() >= 320 * 200) {
            const auto slice = std::span<const u8>(ctx.menu_graphics.panel_layer).subspan(30 * 320, 140 * 320);
            draw_overlay_buffer(target_h, fit_rect_centered(canvas, 320, 140), slice, 320, 140, 3);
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
    draw_overlay_buffer(target_h, fit_rect_centered(canvas, 640, 480), overlay_scratch_, 640, 480,
                        3);
}

void GlRaceRenderer::draw_corners_overlay(EngineContext& ctx, i32 target_h, const RectI& canvas,
                                          HudScale hud_scale_setting) {
    const auto& w = ctx.world;
    const bool border = (!w.settings.screen_size || w.results.page) &&
                        (!w.settings.game_splitscreen || w.timing.merged_view);
    if (!border) return;
    const i32 S = compute_hud_scale(canvas.h, hud_scale_setting);
    const i32 sz = 20 * S;
    gfx::Renderer2D renderer;
    for (int i = 0; i < 4; ++i) {
        overlay_scratch_.assign(20 * 20, 0);
        if (!renderer.configure(overlay_scratch_.data(), 20, 20, 20, 8) ||
            !renderer.set_clip(0, 0, 20, 20)) {
            continue;
        }
        renderer.set_render_lookup(id_lut_.data());
        renderer.draw_sprite(ctx.sprites, ctx.menu_graphics.corners[i], {0, 0});
        const RectI dst = {
            (i & 1) ? (canvas.x + canvas.w - sz) : canvas.x,
            (i & 2) ? (canvas.y + canvas.h - sz) : canvas.y,
            sz,
            sz,
        };
        draw_overlay_buffer(target_h, dst, overlay_scratch_, 20, 20, 3);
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
    draw_overlay_buffer(target_h, dst, std::span<const u8>(layer + top_row * 320, h * 320), 320,
                        h, 3);
}

void GlRaceRenderer::render_race(EngineContext& ctx, int fb_w, int fb_h, const EnhancedConfig& cfg,
                                 const InterpolationState* interp, f64 alpha) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;

    const auto& w = ctx.world;
    const bool split = (w.settings.game_splitscreen != 0) && !w.timing.merged_view &&
                       w.racers.size() >= 2 && w.cameras.size() >= 2;
    const auto layout = compute_viewport_layout(fb_w, fb_h, cfg, split);

    bool use_fbo = layout.uses_fbo && ensure_fbo(layout.render_w, layout.render_h);
    const i32 target_w = use_fbo ? layout.render_w : fb_w;
    const i32 target_h = use_fbo ? layout.render_h : fb_h;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, use_fbo ? fbo_ : 0);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Viewport(0, 0, target_w, target_h);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);

    sync_sheets(ctx.lisa.textures);
    sync_palette_and_luts(ctx);

    for (i32 v = 0; v < layout.view_count; ++v) {
        const RectI& vp = layout.views[v];
        set_viewport_top_down(target_h, vp, true);
        render_scene_viewport(ctx, static_cast<std::size_t>(v), vp, layout.scale_x, layout.scale_y,
                              layout.depth_bias, interp, alpha);
        draw_hud_viewport(ctx, static_cast<std::size_t>(v), target_h, vp, cfg.hud_scale, interp,
                          alpha);
    }

    gl_->Disable(GL_SCISSOR_TEST);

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

    if (layout.view_count == 2 && layout.divider_w > 0) {
        const RectI div = {layout.divider_x, layout.canvas.y, layout.divider_w, layout.canvas.h};
        set_viewport_top_down(target_h, div, true);
        gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl_->Clear(GL_COLOR_BUFFER_BIT);
        gl_->Disable(GL_SCISSOR_TEST);
    }

    draw_pause_overlay(ctx, target_h, layout.canvas);

    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);

    if (use_fbo) {
        blit_fbo_to_screen(fb_w, fb_h);
    }
}

} // namespace rd::enhanced
