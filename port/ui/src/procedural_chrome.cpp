#include <rd/ui/procedural_chrome.hpp>

#include <rd/ui/custom_commands.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rd::ui {
namespace {

// A single oversized triangle covers the viewport. Restrict expensive band shading
// to the group's bounding rectangle with a scissor.
constexpr auto kChromeVert = R"GLSL(#version 330 core
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";

constexpr auto kSdfBandFrag = R"GLSL(#version 330 core
uniform vec4 uCapsules[32]; // center x, center y, half text width, blue
uniform int uCount;
uniform float uOpacity;
uniform vec2 uCanvasSize;
uniform vec4 uCanvasRect;
uniform vec2 uScreen;
out vec4 FragColor;

// The retail band is 22 units high on a 19-unit pitch. Only the three
// chrome stripes overlap. Each row keeps its own circular ends.
float capsule(vec2 local, float halfWidth) {
    const float r = 11.0;
    float dx = max(abs(local.x) - max(halfWidth + 13.0 - r, 0.0), 0.0);
    return length(vec2(dx, local.y)) - r;
}

void main() {
    vec2 fb_p = vec2(gl_FragCoord.x, uScreen.y - gl_FragCoord.y);
    vec2 p = (fb_p - uCanvasRect.xy) * uCanvasSize / uCanvasRect.zw;
    float px = uCanvasSize.y / max(1.0, uCanvasRect.w);
    float aa = 0.5 * px;
    float outer = 1e5, shadow = 1e5;
    float y = 0.0, blue = 0.0;
    for (int i = 0; i < uCount; ++i) {
        vec4 row = uCapsules[i];
        vec2 local = p - row.xy;
        float d = capsule(local, row.z);
        shadow = min(shadow, capsule(local - vec2(1.8), row.z));
        // Where rims touch, use the nearer row's own rim and fill.
        if (d < outer) {
            outer = d;
            y = local.y;
            blue = row.w;
        }
    }
    if (outer >= aa && shadow >= 2.2) discard;

    vec3 glass = mix(vec3(0.76, 0.06, 0.05), vec3(0.05, 0.42, 0.80), blue);
    glass += 0.13 * (1.0 - smoothstep(0.0, 2.6, abs(y + 5.5)));
    glass *= 1.0 - 0.20 * (1.0 - smoothstep(0.0, 3.0, abs(y - 6.5)));

    const vec3 dark = vec3(0.05);
    vec3 rim = mix(vec3(0.92), dark, smoothstep(-2.0 - aa, -2.0 + aa, outer));
    rim = mix(rim, vec3(0.96), smoothstep(-1.0 - aa, -1.0 + aa, outer));
    vec4 body = mix(vec4(glass, 0.80), vec4(rim, 1.0),
                    smoothstep(-3.0 - aa, -3.0 + aa, outer));

    float coverage = 1.0 - smoothstep(-aa, aa, outer);
    float shade = 0.44 * (1.0 - smoothstep(-0.5, 2.2, shadow));
    float alpha = mix(shade, body.a, coverage);
    FragColor = vec4(body.rgb * (body.a * coverage / max(alpha, 0.00001)), alpha * uOpacity);
}
)GLSL";

constexpr auto kSdfCornerFrag = R"GLSL(#version 330 core
uniform vec2 uScreen;
uniform vec4 uCanvasRect;
uniform float uRadius;
out vec4 FragColor;

float sdRoundedBox(vec2 p, vec2 halfSize, float r) {
    vec2 q = abs(p) - halfSize + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    vec2 fb_p = vec2(gl_FragCoord.x, uScreen.y - gl_FragCoord.y);
    vec2 halfSize = uCanvasRect.zw * 0.5;
    float d = sdRoundedBox(fb_p - uCanvasRect.xy - halfSize, halfSize, uRadius);
    float shadow_w = max(4.0, uRadius * 0.25);
    if (d < -shadow_w) discard;
    float shade = 0.42 * pow(1.0 - clamp(-d / shadow_w, 0.0, 1.0), 1.8);
    FragColor = vec4(0.0, 0.0, 0.0, max(shade, smoothstep(-0.75, 0.75, d)));
}
)GLSL";

constexpr auto kSdfWaveFrag = R"GLSL(#version 330 core
uniform vec2 uScreen;
uniform vec4 uCanvasRect;
uniform float uProgress;
out vec4 FragColor;

void main() {
    vec2 canvas = uCanvasRect.zw;
    float radius = 4.0 * uProgress * (canvas.y / 200.0);
    if (uProgress <= 0.01 || radius <= 0.001) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    vec2 fb_p = vec2(gl_FragCoord.x, uScreen.y - gl_FragCoord.y);
    vec2 delta = fb_p - uCanvasRect.xy - canvas * 0.5;
    delta.x /= 0.75 * (canvas.x / canvas.y);
    float dist = length(delta) / radius;
    if (dist < 0.86) discard;
    FragColor = vec4(0.0, 0.0, 0.0, smoothstep(0.86, 1.0, dist));
}
)GLSL";

} // namespace

SdfBandCapsule SdfBandCapsule::from_row(const MenuBandRow& row) noexcept {
    const f32 x = row.x + 13.0f;
    return {x, x + row.width, row.cell * 19 + row.offset + 19.5f, row.alternate};
}

ProceduralChromeRenderer::~ProceduralChromeRenderer() {
    shutdown();
}

bool ProceduralChromeRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;
    auto init_program = [&](Program& program, const char* frag) {
        program.id = link_gl_program(api, kChromeVert, frag, error);
        if (!program.id) return false;
        program.screen = api.GetUniformLocation(program.id, "uScreen");
        program.rect = api.GetUniformLocation(program.id, "uCanvasRect");
        return true;
    };
    if (!init_program(band_, kSdfBandFrag) || !init_program(corner_, kSdfCornerFrag) ||
        !init_program(wave_, kSdfWaveFrag)) {
        shutdown();
        return false;
    }
    capsules_ = api.GetUniformLocation(band_.id, "uCapsules[0]");
    count_ = api.GetUniformLocation(band_.id, "uCount");
    opacity_ = api.GetUniformLocation(band_.id, "uOpacity");
    canvas_size_ = api.GetUniformLocation(band_.id, "uCanvasSize");
    radius_ = api.GetUniformLocation(corner_.id, "uRadius");
    progress_ = api.GetUniformLocation(wave_.id, "uProgress");
    api.GenVertexArrays(1, &vao_);
    return true;
}

void ProceduralChromeRenderer::shutdown() {
    if (!gl_) return;
    for (Program* program : {&band_, &corner_, &wave_}) {
        if (program->id) gl_->DeleteProgram(program->id);
        *program = {};
    }
    if (vao_) gl_->DeleteVertexArrays(1, &vao_);
    vao_ = 0;
    gl_ = nullptr;
}

void ProceduralChromeRenderer::begin(const Program& program, i32 fb_w, i32 fb_h,
                                     const PixelRect& canvas, GLuint target_fbo) {
    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_SCISSOR_TEST);
    gl_->Scissor(canvas.x, fb_h - canvas.y - canvas.h, canvas.w, canvas.h);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->BindVertexArray(vao_);
    gl_->UseProgram(program.id);
    gl_->Uniform2f(program.screen, static_cast<f32>(fb_w), static_cast<f32>(fb_h));
    gl_->Uniform4f(program.rect, static_cast<f32>(canvas.x), static_cast<f32>(canvas.y),
                   static_cast<f32>(canvas.w), static_cast<f32>(canvas.h));
}

void ProceduralChromeRenderer::restore_gl_state() {
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ProceduralChromeRenderer::draw_band_group(i32 fb_w, i32 fb_h, const PixelRect& ui_canvas,
                                                i32 canvas_w, i32 canvas_h,
                                                std::span<const SdfBandCapsule> capsules,
                                                GLuint target_fbo, f32 opacity, i32 clip_right) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || ui_canvas.w <= 0 || ui_canvas.h <= 0 ||
        canvas_w <= 0 || canvas_h <= 0 || capsules.empty()) return;

    constexpr std::size_t kMaxRows = 32;
    std::array<GLfloat, 4 * kMaxRows> rows;
    const f32 sx = static_cast<f32>(ui_canvas.w) / canvas_w;
    const f32 sy = static_cast<f32>(ui_canvas.h) / canvas_h;
    begin(band_, fb_w, fb_h, ui_canvas, target_fbo);
    gl_->Uniform1f(opacity_, std::clamp(opacity, 0.0f, 1.0f));
    gl_->Uniform2f(canvas_size_, static_cast<f32>(canvas_w), static_cast<f32>(canvas_h));
    while (!capsules.empty()) {
        const std::size_t count = std::min(capsules.size(), kMaxRows);
        f32 left = capsules.front().x0, right = capsules.front().x1;
        f32 top = capsules.front().center_y, bottom = top;
        for (std::size_t i = 0; i < count; ++i) {
            const auto& c = capsules[i];
            rows[4 * i] = (c.x0 + c.x1) * 0.5f;
            rows[4 * i + 1] = c.center_y;
            rows[4 * i + 2] = (c.x1 - c.x0) * 0.5f;
            rows[4 * i + 3] = c.blue ? 1.0f : 0.0f;
            left = std::min(left, c.x0);
            right = std::max(right, c.x1);
            top = std::min(top, c.center_y);
            bottom = std::max(bottom, c.center_y);
        }
        // Include the 13-unit caps, 11-unit radius, shadow and one pixel of AA.
        const i32 x0 = std::max(0, static_cast<i32>(std::floor((left - 13) * sx)) - 1);
        i32 x1 = std::min(ui_canvas.w, static_cast<i32>(std::ceil((right + 17) * sx)) + 1);
        if (clip_right > 0) x1 = std::min(x1, static_cast<i32>(std::lround(clip_right * sx)));
        const i32 y0 = std::max(0, static_cast<i32>(std::floor((top - 11) * sy)) - 1);
        const i32 y1 = std::min(ui_canvas.h, static_cast<i32>(std::ceil((bottom + 15) * sy)) + 1);
        gl_->Scissor(ui_canvas.x + x0, fb_h - ui_canvas.y - y1, std::max(0, x1 - x0),
                     std::max(0, y1 - y0));
        gl_->Uniform4fv(capsules_, static_cast<GLsizei>(count), rows.data());
        gl_->Uniform1i(count_, static_cast<GLint>(count));
        capsules = capsules.subspan(count);
        gl_->DrawArrays(GL_TRIANGLES, 0, 3);
    }
    restore_gl_state();
}

void ProceduralChromeRenderer::draw_corners(i32 fb_w, i32 fb_h, const PixelRect& corner_box,
                                            f32 radius_px, GLuint target_fbo) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || corner_box.w <= 0 || corner_box.h <= 0) return;
    begin(corner_, fb_w, fb_h, corner_box, target_fbo);
    gl_->Uniform1f(radius_, std::clamp(radius_px, 0.0f, 0.5f * std::min(corner_box.w, corner_box.h)));
    gl_->DrawArrays(GL_TRIANGLES, 0, 3);
    restore_gl_state();
}

void ProceduralChromeRenderer::draw_wave_mask(i32 fb_w, i32 fb_h, const PixelRect& canvas,
                                              f32 progress, GLuint target_fbo) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || canvas.w <= 0 || canvas.h <= 0) return;
    begin(wave_, fb_w, fb_h, canvas, target_fbo);
    gl_->Uniform1f(progress_, progress);
    gl_->DrawArrays(GL_TRIANGLES, 0, 3);
    restore_gl_state();
}

} // namespace rd::ui
