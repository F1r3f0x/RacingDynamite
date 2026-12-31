#ifndef RD_ENHANCED_GL_UI_RENDERER_HPP
#define RD_ENHANCED_GL_UI_RENDERER_HPP

#include <rd/enhanced/debug_overlay.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_in_game_menu.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/network_dialog.hpp>
#include <rd/enhanced/perf_stats.hpp>
#include <rd/enhanced/settings_menu.hpp>
#include <rd/ui/clay_context.hpp>
#include <rd/ui/clay_gl_renderer.hpp>
#include <rd/ui/gl_frame_blitter.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/ignition_menu_renderer.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <array>
#include <filesystem>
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

    void set_menu_assets(const rd::ui::MenuAssetBundle* assets);
    void set_hd_fonts(bool enabled) noexcept { hd_fonts_ = enabled; }
    void set_procedural_chrome(bool enabled) noexcept { procedural_chrome_ = enabled; }
    bool set_font_override(rd::ui::UiFontId id, std::span<const u8> ttf_bytes,
                           const rd::ui::BevelStyleOverride* style = nullptr);
    bool set_hud_font_override(i32 hud_slot, std::span<const u8> ttf_bytes,
                               const rd::ui::BevelStyleOverride* style = nullptr);
    bool replace_font_overrides(std::span<const rd::ui::UiFontAtlas::FontSlotOverride> slots,
                                std::string* error = nullptr);
    void clear_font_overrides();
    void set_font_overrides_enabled(bool enabled) noexcept;

    void draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height, std::span<const u8> pixels,
                          const hal::Palette256& palette, u64 cache_key, MenuFilter filter,
                          GLuint target_fbo = 0);
    void draw_rgba_4_3(int fb_w, int fb_h, u32 width, u32 height, std::span<const u8> rgba,
                       u64 cache_key, MenuFilter filter, float fade_r = 0.0f, float fade_g = 0.0f,
                       float fade_b = 0.0f, float fade_mix = 0.0f, GLuint target_fbo = 0);
    void draw_frame_4_3(int fb_w, int fb_h, const CapturedFrame& frame, MenuFilter filter,
                        GLuint target_fbo = 0);
    void draw_settings_badge(int fb_w, int fb_h, bool gamepad_connected,
                             bool show_graphics_hint = false, bool classic_graphics = false,
                             std::string_view graphics_hint_label = {});
    void draw_mode_toast(int fb_w, int fb_h, std::string_view text, bool classic_graphics,
                         float alpha);
    void draw_settings_overlay(int fb_w, int fb_h, const EnhancedSettingsMenu& menu,
                               std::string_view status_msg, bool paused_race_overlay = false,
                               f64 time_seconds = 0.0);
    bool draw_settings_screen(rd::ui::GlIndexedPipeline& pipeline,
                              rd::ui::HdMenuBackdrop& backdrop,
                              rd::ui::MenuBandCompositor& bands, int fb_w, int fb_h,
                              const EnhancedSettingsMenu& menu,
                              rd::ui::BackdropAspect backdrop_aspect, f32 wave_progress,
                              std::string_view status_msg, f64 time_seconds = 0.0,
                              rd::ui::GlideRenderOptions glide = {});
    void draw_network_dialog(int fb_w, int fb_h, const NetworkDialogState& dlg,
                             f64 time_seconds = 0.0);
    bool draw_network_screen(rd::ui::GlIndexedPipeline& pipeline,
                             rd::ui::HdMenuBackdrop& backdrop,
                             rd::ui::MenuBandCompositor& bands, int fb_w, int fb_h,
                             const NetworkDialogState& dlg,
                             rd::ui::BackdropAspect backdrop_aspect, f32 wave_progress,
                             f64 time_seconds = 0.0,
                             rd::ui::GlideRenderOptions glide = {});
    bool draw_in_game_menu_screen(
        rd::ui::GlIndexedPipeline& pipeline, rd::ui::HdMenuBackdrop& backdrop,
        rd::ui::MenuBandCompositor& bands, int fb_w, int fb_h, const EnhancedInGameMenu& menu,
        rd::ui::BackdropAspect backdrop_aspect, GLuint target_fbo = 0, f64 time_seconds = 0.0,
        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)> before_bands_hook =
            {},
        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)>
            after_captions_hook = {},
        const std::vector<rd::ui::MenuText>* extra_text = nullptr,
        std::span<const rd::ui::HdPageBinding> backdrop_hd_pages = {},
        rd::ui::GlideRenderOptions glide = {});
    rd::ui::IgnitionMenuRenderer& menu_renderer() noexcept { return ignition_menu_renderer_; }
    rd::ui::PixelRect in_game_menu_canvas() const noexcept {
        return ignition_menu_renderer_.ui_canvas();
    }
    void draw_perf_overlay(int fb_w, int fb_h, const PerfOverlayData& data);
    void draw_debug_overlay(int fb_w, int fb_h, const DebugOverlayData& data);

    rd::ui::MenuHitResult hit_test_settings(int fb_w, int fb_h, float mx, float my,
                                            const EnhancedSettingsMenu& menu,
                                            bool paused_race_overlay = false) const noexcept;
    rd::ui::MenuHitResult hit_test_network(int fb_w, int fb_h, float mx, float my,
                                           const NetworkDialogState& dlg) const noexcept;
    rd::ui::MenuHitResult hit_test_in_game_menu(int fb_w, int fb_h, float mx, float my,
                                                const EnhancedInGameMenu& menu) const noexcept;
    int hit_test_settings_row(int fb_w, int fb_h, float mx, float my,
                              const EnhancedSettingsMenu& menu,
                              bool paused_race_overlay = false) const noexcept;
    int hit_test_network_row(int fb_w, int fb_h, float mx, float my,
                             const NetworkDialogState& dlg) const noexcept;

  private:
    struct Vertex {
        float x, y;
        float u, v;
        float r, g, b, a;
        float use_tex;
    };

    const GlApi* gl_ = nullptr;
    rd::ui::GlFrameBlitter blitter_;

    // Clay + Ignition UI renderer (for toast, hint stack) + native IgnitionMenuRenderer
    mutable rd::ui::ClayContext clay_;
    mutable rd::ui::UiFontAtlas font_atlas_;
    rd::ui::ClayGlRenderer clay_renderer_;
    mutable rd::ui::IgnitionMenuRenderer ignition_menu_renderer_;
    mutable rd::ui::IgnitionMenuController net_menu_ctrl_;
    const rd::ui::MenuAssetBundle* menu_assets_ = nullptr;
    bool procedural_chrome_ = true;
    bool hd_fonts_ = true;

    mutable int cached_settings_w_ = 0;
    mutable int cached_settings_h_ = 0;
    mutable bool cached_settings_paused_ = false;
    mutable int cached_net_w_ = 0;
    mutable int cached_net_h_ = 0;
    mutable int cached_ingame_w_ = 0;
    mutable int cached_ingame_h_ = 0;

    // Lightweight 8x8 quad batcher for F3 PerfOverlay sparkline
    GLuint ui_prog_ = 0;
    GLuint ui_vao_ = 0;
    GLuint ui_vbo_ = 0;
    GLuint font_tex_ = 0;
    GLint ui_u_screen_ = -1;
    GLint ui_u_tex_ = -1;
    std::vector<Vertex> vertices_;

    void draw_pill_overlay(Clay_RenderCommandArray cmds, int fb_w, int fb_h, bool classic_graphics);
    void begin_ui();
    void push_rect(float x, float y, float w, float h, float r, float g, float b, float a);
    void push_text(float x, float y, float scale, std::string_view text, float r, float g, float b,
                   float a = 1.0f);
    void flush_ui(int fb_w, int fb_h);
};

bool capture_gl_screenshot(const GlApi& gl, int fb_w, int fb_h, const std::filesystem::path& dir,
                           std::string_view tag, std::filesystem::path* out_path = nullptr,
                           std::string* error = nullptr);

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_UI_RENDERER_HPP
