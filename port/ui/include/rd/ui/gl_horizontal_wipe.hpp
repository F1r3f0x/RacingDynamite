#ifndef RD_UI_GL_HORIZONTAL_WIPE_HPP
#define RD_UI_GL_HORIZONTAL_WIPE_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <string>

namespace rd::ui {

// Reusable OpenGL 3.3 Core horizontal wipe transition pass with Ignition crimson-gold leading edge.
class GlHorizontalWipe {
  public:
    GlHorizontalWipe() = default;
    ~GlHorizontalWipe();

    GlHorizontalWipe(const GlHorizontalWipe&) = delete;
    GlHorizontalWipe& operator=(const GlHorizontalWipe&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();

    // Overlays a left-to-right horizontal curtain wipe over the current target framebuffer.
    // reveal == true: sweeps black curtain off left-to-right (0 = black, 1 = fully visible).
    // reveal == false: sweeps black curtain on left-to-right (0 = fully visible, 1 = black).
    void draw_curtain_wipe(i32 fb_w, i32 fb_h, f32 progress, bool reveal, GLuint target_fbo = 0);

    // Composites to_tex (left of wipe frontier) over from_tex (right of wipe frontier) left-to-right.
    // Set pixelated=true for a chunky retro 320x200 stepped wipe (e.g. switching into Classic graphics).
    void draw_cross_wipe(i32 fb_w, i32 fb_h, GLuint from_tex, GLuint to_tex, f32 progress,
                         GLuint target_fbo = 0, bool pixelated = false);

  private:
    const GlApi* gl_ = nullptr;
    GLuint curtain_prog_ = 0;
    GLint curtain_u_progress_ = -1;
    GLint curtain_u_reveal_ = -1;
    GLuint cross_prog_ = 0;
    GLint cross_u_from_ = -1;
    GLint cross_u_to_ = -1;
    GLint cross_u_progress_ = -1;
    GLint cross_u_pixelated_ = -1;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
};

} // namespace rd::ui

#endif // RD_UI_GL_HORIZONTAL_WIPE_HPP
