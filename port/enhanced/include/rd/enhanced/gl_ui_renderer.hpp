#ifndef RD_ENHANCED_GL_UI_RENDERER_HPP
#define RD_ENHANCED_GL_UI_RENDERER_HPP

#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/perf_stats.hpp>
#include <rd/enhanced/settings_menu.hpp>

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::enhanced {

class GlUiRenderer {
  public:
    GlUiRenderer() = default;
    ~GlUiRenderer();

    GlUiRenderer(const GlUiRenderer&) = delete;
    GlUiRenderer& operator=(const GlUiRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();

    void draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height, std::span<const u8> pixels,
                          const hal::Palette256& palette, u64 cache_key, MenuFilter filter);
    void draw_frame_4_3(int fb_w, int fb_h, const CapturedFrame& frame, MenuFilter filter);
    void draw_settings_badge(int fb_w, int fb_h, bool gamepad_connected,
                             bool show_graphics_hint = false, bool classic_graphics = false);
    void draw_mode_toast(int fb_w, int fb_h, std::string_view text, bool classic_graphics,
                         float alpha);
    void draw_settings_overlay(int fb_w, int fb_h, const EnhancedSettingsMenu& menu,
                               std::string_view status_msg);
    void draw_perf_overlay(int fb_w, int fb_h, const PerfOverlayData& data);

    int hit_test_settings_row(int fb_w, int fb_h, float mx, float my,
                              const EnhancedSettingsMenu& menu) const noexcept;

  private:
    struct Vertex {
        float x, y;
        float u, v;
        float r, g, b, a;
        float use_tex;
    };

    const GlApi* gl_ = nullptr;
    GLuint frame_prog_ = 0;
    GLuint frame_vao_ = 0;
    GLuint frame_vbo_ = 0;
    GLuint frame_tex_ = 0;
    GLint frame_u_tex_ = -1;
    u32 tex_w_ = 0;
    u32 tex_h_ = 0;
    u64 uploaded_gen_ = 0;
    std::vector<u8> rgba_staging_;

    GLuint ui_prog_ = 0;
    GLuint ui_vao_ = 0;
    GLuint ui_vbo_ = 0;
    GLuint font_tex_ = 0;
    GLint ui_u_screen_ = -1;
    GLint ui_u_tex_ = -1;
    std::vector<Vertex> vertices_;

    void begin_ui();
    void push_rect(float x, float y, float w, float h, float r, float g, float b, float a);
    void push_text(float x, float y, float scale, std::string_view text, float r, float g, float b,
                   float a = 1.0f);
    void flush_ui(int fb_w, int fb_h);
    void compute_logical_transform(int fb_w, int fb_h, float& scale, float& ox,
                                   float& oy) const noexcept;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_UI_RENDERER_HPP
