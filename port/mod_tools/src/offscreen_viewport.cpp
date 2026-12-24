#include <rd/mod_tools/offscreen_viewport.hpp>

#include <algorithm>

namespace rd::mod_tools {

OffscreenViewport::~OffscreenViewport() {
    shutdown();
}

bool OffscreenViewport::init(const rd::ui::GlApi& api) {
    shutdown();
    gl_ = &api;
    return true;
}

void OffscreenViewport::shutdown() {
    if (gl_) {
        if (fbo_) gl_->DeleteFramebuffers(1, &fbo_);
        if (color_tex_) gl_->DeleteTextures(1, &color_tex_);
        gl_ = nullptr;
    }
    fbo_ = 0;
    color_tex_ = 0;
    width_ = 0;
    height_ = 0;
}

bool OffscreenViewport::ensure_size(i32 width, i32 height) {
    if (!gl_) return false;
    const i32 w = std::clamp<i32>(width, 64, 4096);
    const i32 h = std::clamp<i32>(height, 64, 4096);
    if (valid() && w == width_ && h == height_) return true;

    if (!fbo_) gl_->GenFramebuffers(1, &fbo_);
    if (!color_tex_) gl_->GenTextures(1, &color_tex_);

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, color_tex_);
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    gl_->BindFramebuffer(GL_FRAMEBUFFER, fbo_);
    gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_tex_, 0);
    const GLenum status = gl_->CheckFramebufferStatus(GL_FRAMEBUFFER);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        return false;
    }
    width_ = w;
    height_ = h;
    return true;
}

} // namespace rd::mod_tools
