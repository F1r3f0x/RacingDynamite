#ifndef RD_UI_GL_FRAME_BLITTER_HPP
#define RD_UI_GL_FRAME_BLITTER_HPP

#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <span>
#include <string>
#include <vector>

namespace rd::ui {

enum class BlitFilter : u8 {
    nearest,
    linear,
};

class GlFrameBlitter {
  public:
    GlFrameBlitter() = default;
    ~GlFrameBlitter();

    GlFrameBlitter(const GlFrameBlitter&) = delete;
    GlFrameBlitter& operator=(const GlFrameBlitter&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();
    void invalidate_cache() noexcept;

    void draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height, std::span<const u8> pixels,
                          const hal::Palette256& palette, u64 cache_key, BlitFilter filter,
                          GLuint target_fbo = 0);
    void draw_rgba_4_3(int fb_w, int fb_h, u32 width, u32 height, std::span<const u8> rgba,
                       u64 cache_key, BlitFilter filter, float fade_r = 0.0f, float fade_g = 0.0f,
                       float fade_b = 0.0f, float fade_mix = 0.0f, GLuint target_fbo = 0);

  private:
    const GlApi* gl_ = nullptr;
    GLuint frame_prog_ = 0;
    GLuint frame_vao_ = 0;
    GLuint frame_vbo_ = 0;
    GLuint frame_tex_ = 0;
    GLint frame_u_tex_ = -1;
    GLint frame_u_fade_ = -1;
    u32 tex_w_ = 0;
    u32 tex_h_ = 0;
    u64 uploaded_gen_ = 0;
    bool uploaded_rgba_ = false;
    std::vector<u8> rgba_staging_;
};

} // namespace rd::ui

#endif // RD_UI_GL_FRAME_BLITTER_HPP
