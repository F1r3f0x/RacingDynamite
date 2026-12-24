#ifndef RD_MOD_TOOLS_OFFSCREEN_VIEWPORT_HPP
#define RD_MOD_TOOLS_OFFSCREEN_VIEWPORT_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

namespace rd::mod_tools {

class OffscreenViewport {
  public:
    OffscreenViewport() = default;
    ~OffscreenViewport();

    OffscreenViewport(const OffscreenViewport&) = delete;
    OffscreenViewport& operator=(const OffscreenViewport&) = delete;

    bool init(const rd::ui::GlApi& api);
    void shutdown();

    bool ensure_size(i32 width, i32 height);

    GLuint fbo() const noexcept { return fbo_; }
    GLuint color_texture() const noexcept { return color_tex_; }
    i32 width() const noexcept { return width_; }
    i32 height() const noexcept { return height_; }
    bool valid() const noexcept { return fbo_ != 0 && color_tex_ != 0 && width_ > 0 && height_ > 0; }

  private:
    const rd::ui::GlApi* gl_ = nullptr;
    GLuint fbo_ = 0;
    GLuint color_tex_ = 0;
    i32 width_ = 0;
    i32 height_ = 0;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_OFFSCREEN_VIEWPORT_HPP
