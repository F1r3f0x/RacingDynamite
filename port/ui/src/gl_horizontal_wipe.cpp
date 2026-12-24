#include <rd/ui/gl_horizontal_wipe.hpp>

#include <algorithm>

namespace rd::ui {
namespace {

const char* kWipeVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
out vec2 vUv;
void main() {
    vUv = aUv;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kCurtainFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform float uProgress;
uniform int uReveal;
out vec4 FragColor;

void main() {
    float t = clamp(uProgress, 0.0, 1.0);
    float eased = t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
    float slant = 0.045;
    float edgePad = slant + 0.04;
    float wipeX = mix(-edgePad, 1.0 + edgePad, eased);
    float x = vUv.x + slant * (vUv.y - 0.5);
    float d = x - wipeX;

    // Soft curtain mask
    float feather = 0.012;
    float curtain = (uReveal != 0) ? smoothstep(-feather, feather, d)
                                   : (1.0 - smoothstep(-feather, feather, d));

    // Ignition racing-stripe leading edge glow (crimson outer, warm gold-white core)
    float edgeStrength = sin(t * 3.14159265);
    float glow = exp(-abs(d) * 42.0) * edgeStrength;
    float core = exp(-abs(d) * 180.0) * edgeStrength;
    vec3 edgeCol = mix(vec3(0.86, 0.16, 0.08), vec3(1.0, 0.86, 0.36), clamp(core * 1.4, 0.0, 1.0));

    float alpha = clamp(max(curtain, glow * 0.85), 0.0, 1.0);
    vec3 rgb = edgeCol * (glow * 0.75 + core * 0.85);
    if (alpha <= 0.002) discard;
    FragColor = vec4(rgb, alpha);
}
)GLSL";

const char* kCrossFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uFromTex;
uniform sampler2D uToTex;
uniform float uProgress;
uniform int uPixelated;
out vec4 FragColor;

void main() {
    float t = clamp(uProgress, 0.0, 1.0);
    float eased = t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
    vec3 colFrom = texture(uFromTex, vUv).rgb;
    vec3 colTo = texture(uToTex, vUv).rgb;

    if (uPixelated != 0) {
        // Chunky retro 160x100 block grid (2x 320x200) with jagged stepped scanline blocks
        vec2 grid = vec2(160.0, 100.0);
        vec2 qUv = floor(vUv * grid) / grid;
        float rowIdx = floor(vUv.y * grid.y);
        float rowHash = fract(sin(rowIdx * 12.9898) * 43758.5453);
        float jitter = (rowHash - 0.5) * 0.045;
        float slant = 0.03;
        float edgePad = slant + 0.05;
        float wipeX = mix(-edgePad, 1.0 + edgePad, eased);
        float x = qUv.x + slant * (qUv.y - 0.5) + jitter;
        float d = x - wipeX;

        // Hard pixelated cut (no smooth AA) with smooth start/end fade on retro edge blocks
        vec3 base = (d < 0.0) ? colTo : colFrom;
        float edgeEnv = sin(t * 3.14159265);
        float ad = abs(d);
        if (ad < 0.010) {
            base = mix(base, vec3(1.0, 0.88, 0.18), edgeEnv);
        } else if (ad < 0.022) {
            base = mix(base, vec3(0.90, 0.18, 0.06), edgeEnv);
        }
        FragColor = vec4(base, 1.0);
        return;
    }

    float slant = 0.045;
    float edgePad = slant + 0.05;
    float wipeX = mix(-edgePad, 1.0 + edgePad, eased);
    float x = vUv.x + slant * (vUv.y - 0.5);
    float d = x - wipeX;

    // Left of frontier (d < 0) shows new HD texture; right (d > 0) shows previous texture.
    float showFrom = smoothstep(-0.016, 0.016, d);
    vec3 base = mix(colTo, colFrom, showFrom);

    float edgeStrength = pow(max(0.0, sin(t * 3.14159265)), 0.75);
    float glow = exp(-abs(d) * 32.0) * edgeStrength;
    float core = exp(-abs(d) * 140.0) * edgeStrength;
    vec3 stripe = mix(vec3(0.92, 0.22, 0.08), vec3(1.0, 0.92, 0.48), clamp(core * 1.35, 0.0, 1.0));
    vec3 outCol = clamp(base + stripe * (glow * 0.58 + core * 0.82), 0.0, 1.0);
    FragColor = vec4(outCol, 1.0);
}
)GLSL";

} // namespace

GlHorizontalWipe::~GlHorizontalWipe() {
    shutdown();
}

bool GlHorizontalWipe::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    curtain_prog_ = link_gl_program(api, kWipeVert, kCurtainFrag, error);
    if (!curtain_prog_) {
        shutdown();
        return false;
    }
    curtain_u_progress_ = api.GetUniformLocation(curtain_prog_, "uProgress");
    curtain_u_reveal_ = api.GetUniformLocation(curtain_prog_, "uReveal");

    cross_prog_ = link_gl_program(api, kWipeVert, kCrossFrag, error);
    if (!cross_prog_) {
        shutdown();
        return false;
    }
    cross_u_from_ = api.GetUniformLocation(cross_prog_, "uFromTex");
    cross_u_to_ = api.GetUniformLocation(cross_prog_, "uToTex");
    cross_u_progress_ = api.GetUniformLocation(cross_prog_, "uProgress");
    cross_u_pixelated_ = api.GetUniformLocation(cross_prog_, "uPixelated");

    static constexpr f32 kQuad[24] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
    };

    api.GenVertexArrays(1, &vao_);
    api.GenBuffers(1, &vbo_);
    api.BindVertexArray(vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, vbo_);
    api.BufferData(GL_ARRAY_BUFFER, sizeof(kQuad), kQuad, GL_STATIC_DRAW);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32), nullptr);
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32),
                            reinterpret_cast<const void*>(2 * sizeof(f32)));
    api.BindVertexArray(0);
    api.BindBuffer(GL_ARRAY_BUFFER, 0);
    return true;
}

void GlHorizontalWipe::shutdown() {
    if (gl_) {
        if (vbo_) gl_->DeleteBuffers(1, &vbo_);
        if (vao_) gl_->DeleteVertexArrays(1, &vao_);
        if (curtain_prog_) gl_->DeleteProgram(curtain_prog_);
        if (cross_prog_) gl_->DeleteProgram(cross_prog_);
        gl_ = nullptr;
    }
    vbo_ = vao_ = curtain_prog_ = cross_prog_ = 0;
    curtain_u_progress_ = curtain_u_reveal_ = -1;
    cross_u_from_ = cross_u_to_ = cross_u_progress_ = cross_u_pixelated_ = -1;
}

void GlHorizontalWipe::draw_curtain_wipe(i32 fb_w, i32 fb_h, f32 progress, bool reveal,
                                         GLuint target_fbo) {
    if (!gl_ || !curtain_prog_ || fb_w <= 0 || fb_h <= 0) return;

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    gl_->UseProgram(curtain_prog_);
    gl_->Uniform1f(curtain_u_progress_, std::clamp(progress, 0.0f, 1.0f));
    gl_->Uniform1i(curtain_u_reveal_, reveal ? 1 : 0);

    gl_->BindVertexArray(vao_);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);

    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GlHorizontalWipe::draw_cross_wipe(i32 fb_w, i32 fb_h, GLuint from_tex, GLuint to_tex,
                                       f32 progress, GLuint target_fbo, bool pixelated) {
    if (!gl_ || !cross_prog_ || !from_tex || !to_tex || fb_w <= 0 || fb_h <= 0) return;

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);

    gl_->UseProgram(cross_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, from_tex);
    gl_->Uniform1i(cross_u_from_, 0);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, to_tex);
    gl_->Uniform1i(cross_u_to_, 1);
    gl_->Uniform1f(cross_u_progress_, std::clamp(progress, 0.0f, 1.0f));
    gl_->Uniform1i(cross_u_pixelated_, pixelated ? 1 : 0);

    gl_->BindVertexArray(vao_);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);

    gl_->Disable(GL_SCISSOR_TEST);
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace rd::ui
