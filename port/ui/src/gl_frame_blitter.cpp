#include <rd/ui/gl_frame_blitter.hpp>

#include <algorithm>
#include <cstddef>

namespace rd::ui {
namespace {

const char* kFrameVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
out vec2 vUv;
void main() {
    vUv = aUv;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kFrameFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTex;
uniform vec4 uFade;
out vec4 FragColor;
void main() {
    vec4 c = texture(uTex, vUv);
    FragColor = vec4(mix(c.rgb, uFade.rgb, uFade.a), 1.0);
}
)GLSL";

} // namespace

GlFrameBlitter::~GlFrameBlitter() {
    shutdown();
}

void GlFrameBlitter::shutdown() {
    if (!gl_) return;
    if (frame_tex_) gl_->DeleteTextures(1, &frame_tex_);
    if (frame_vbo_) gl_->DeleteBuffers(1, &frame_vbo_);
    if (frame_vao_) gl_->DeleteVertexArrays(1, &frame_vao_);
    if (frame_prog_) gl_->DeleteProgram(frame_prog_);
    frame_tex_ = frame_vbo_ = frame_vao_ = frame_prog_ = 0;
    frame_u_tex_ = frame_u_fade_ = -1;
    tex_w_ = tex_h_ = 0;
    uploaded_gen_ = 0;
    uploaded_rgba_ = false;
    gl_ = nullptr;
}

void GlFrameBlitter::invalidate_cache() noexcept {
    uploaded_gen_ = 0;
    uploaded_rgba_ = false;
}

bool GlFrameBlitter::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    frame_prog_ = link_gl_program(api, kFrameVert, kFrameFrag, error);
    if (!frame_prog_) return false;
    frame_u_tex_ = api.GetUniformLocation(frame_prog_, "uTex");
    frame_u_fade_ = api.GetUniformLocation(frame_prog_, "uFade");

    api.GenVertexArrays(1, &frame_vao_);
    api.GenBuffers(1, &frame_vbo_);
    api.BindVertexArray(frame_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, frame_vbo_);
    api.BufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                            reinterpret_cast<const void*>(2 * sizeof(float)));

    api.GenTextures(1, &frame_tex_);
    api.ActiveTexture(GL_TEXTURE0);
    api.BindTexture(GL_TEXTURE_2D, frame_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    api.BindVertexArray(0);
    return true;
}

void GlFrameBlitter::draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height,
                                      std::span<const u8> pixels, const hal::Palette256& palette,
                                      u64 cache_key, BlitFilter filter, GLuint target_fbo) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);
    if (width == 0 || height == 0 || pixels.size() < static_cast<std::size_t>(width) * height) {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    const GLint gl_filter = (filter == BlitFilter::linear) ? GL_LINEAR : GL_NEAREST;
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, gl_filter);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, gl_filter);

    if (cache_key == 0 || uploaded_rgba_ || cache_key != uploaded_gen_ || width != tex_w_ ||
        height != tex_h_) {
        const std::size_t count = static_cast<std::size_t>(width) * height;
        rgba_staging_.resize(count * 4);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& c = palette[pixels[i]];
            rgba_staging_[i * 4 + 0] = c.r;
            rgba_staging_[i * 4 + 1] = c.g;
            rgba_staging_[i * 4 + 2] = c.b;
            rgba_staging_[i * 4 + 3] = 255u;
        }
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (width != tex_w_ || height != tex_h_) {
            gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width),
                            static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                            rgba_staging_.data());
            tex_w_ = width;
            tex_h_ = height;
        } else {
            gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width),
                               static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE,
                               rgba_staging_.data());
        }
        uploaded_gen_ = cache_key;
        uploaded_rgba_ = false;
    }

    const int unit = std::min(fb_w / 4, fb_h / 3);
    if (unit <= 0) {
        gl_->BindTexture(GL_TEXTURE_2D, 0);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    const float dw = static_cast<float>(unit * 4);
    const float dh = static_cast<float>(unit * 3);
    const float left = static_cast<float>((fb_w - unit * 4) / 2);
    const float top = static_cast<float>((fb_h - unit * 3) / 2);
    const float x0 = (left / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float x1 = ((left + dw) / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float y0 = 1.0f - (top / static_cast<float>(fb_h)) * 2.0f;
    const float y1 = 1.0f - ((top + dh) / static_cast<float>(fb_h)) * 2.0f;

    const float quad[24] = {
        x0, y0, 0.0f, 0.0f,
        x1, y0, 1.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y0, 0.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y1, 0.0f, 1.0f,
    };
    gl_->UseProgram(frame_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    gl_->Uniform1i(frame_u_tex_, 0);
    if (frame_u_fade_ >= 0) gl_->Uniform4f(frame_u_fade_, 0.0f, 0.0f, 0.0f, 0.0f);
    gl_->BindVertexArray(frame_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, frame_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GlFrameBlitter::draw_rgba_4_3(int fb_w, int fb_h, u32 width, u32 height,
                                   std::span<const u8> rgba, u64 cache_key, BlitFilter filter,
                                   float fade_r, float fade_g, float fade_b, float fade_mix,
                                   GLuint target_fbo) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);
    if (width == 0 || height == 0 || rgba.size() < static_cast<std::size_t>(width) * height * 4u) {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    const GLint gl_filter = (filter == BlitFilter::linear) ? GL_LINEAR : GL_NEAREST;
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, gl_filter);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, gl_filter);

    if (cache_key == 0 || !uploaded_rgba_ || cache_key != uploaded_gen_ || width != tex_w_ ||
        height != tex_h_) {
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (width != tex_w_ || height != tex_h_) {
            gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width),
                            static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                            rgba.data());
            tex_w_ = width;
            tex_h_ = height;
        } else {
            gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width),
                               static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE,
                               rgba.data());
        }
        uploaded_gen_ = cache_key;
        uploaded_rgba_ = true;
    }

    const int unit = std::min(fb_w / 4, fb_h / 3);
    if (unit <= 0) {
        gl_->BindTexture(GL_TEXTURE_2D, 0);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    const float dw = static_cast<float>(unit * 4);
    const float dh = static_cast<float>(unit * 3);
    const float left = static_cast<float>((fb_w - unit * 4) / 2);
    const float top = static_cast<float>((fb_h - unit * 3) / 2);
    const float x0 = (left / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float x1 = ((left + dw) / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float y0 = 1.0f - (top / static_cast<float>(fb_h)) * 2.0f;
    const float y1 = 1.0f - ((top + dh) / static_cast<float>(fb_h)) * 2.0f;

    const float quad[24] = {
        x0, y0, 0.0f, 0.0f,
        x1, y0, 1.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y0, 0.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y1, 0.0f, 1.0f,
    };
    gl_->UseProgram(frame_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    gl_->Uniform1i(frame_u_tex_, 0);
    if (frame_u_fade_ >= 0)
        gl_->Uniform4f(frame_u_fade_, fade_r, fade_g, fade_b, std::clamp(fade_mix, 0.0f, 1.0f));
    gl_->BindVertexArray(frame_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, frame_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace rd::ui
