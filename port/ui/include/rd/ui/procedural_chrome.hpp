#ifndef RD_UI_PROCEDURAL_CHROME_HPP
#define RD_UI_PROCEDURAL_CHROME_HPP

#include <rd/ui/gl_indexed_pipeline.hpp>

#include <span>
#include <string>

namespace rd::ui {

struct MenuBandRow;

struct SdfBandCapsule {
    f32 x0 = 0.0f; // Logical text span, before the rounded caps.
    f32 x1 = 0.0f;
    f32 center_y = 0.0f;
    bool blue = false;

    static SdfBandCapsule from_row(const MenuBandRow& row) noexcept;
};

// Alpha-blended menu chrome for the resolved framebuffer. Rectangles are top-down.
class ProceduralChromeRenderer {
  public:
    ProceduralChromeRenderer() = default;
    ~ProceduralChromeRenderer();
    ProceduralChromeRenderer(const ProceduralChromeRenderer&) = delete;
    ProceduralChromeRenderer& operator=(const ProceduralChromeRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();

    // Batch independent capsules. Each row keeps its own rim and rounded ends.
    void draw_band_group(i32 fb_w, i32 fb_h, const PixelRect& ui_canvas, i32 canvas_w, i32 canvas_h,
                         std::span<const SdfBandCapsule> capsules, GLuint target_fbo = 0,
                         f32 opacity = 1.0f, i32 clip_right = 0);
    void draw_corners(i32 fb_w, i32 fb_h, const PixelRect& corner_box, f32 radius_px,
                      GLuint target_fbo = 0);
    void draw_wave_mask(i32 fb_w, i32 fb_h, const PixelRect& canvas, f32 progress,
                        GLuint target_fbo = 0);

  private:
    struct Program {
        GLuint id = 0;
        GLint screen = -1;
        GLint rect = -1;
    };

    void begin(const Program& program, i32 fb_w, i32 fb_h, const PixelRect& canvas,
               GLuint target_fbo);
    void restore_gl_state();

    const GlApi* gl_ = nullptr;
    GLuint vao_ = 0;
    Program band_, corner_, wave_;
    GLint capsules_ = -1;
    GLint count_ = -1;
    GLint opacity_ = -1;
    GLint canvas_size_ = -1;
    GLint radius_ = -1;
    GLint progress_ = -1;
};

} // namespace rd::ui

#endif // RD_UI_PROCEDURAL_CHROME_HPP
