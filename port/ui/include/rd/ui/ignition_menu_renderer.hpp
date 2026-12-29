#ifndef RD_UI_IGNITION_MENU_RENDERER_HPP
#define RD_UI_IGNITION_MENU_RENDERER_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace rd::ui {

enum class MenuHitZone : u8 {
    none = 0,
    full,
    label,
    value_left,
    value_right,
};

struct MenuHitRect {
    i32 item_index = -1;
    PixelRect full_rect{};
    PixelRect label_rect{};
    PixelRect value_rect{};
    PixelRect value_left_half{};
    PixelRect value_right_half{};
    PixelRect slider_bar_rect{};
    bool is_slider = false;
};

struct MenuHitResult {
    i32 item_index = -1;
    MenuHitZone zone = MenuHitZone::none;
    f32 slider_t = 0.0f;
};

struct IgnitionMenuRenderOptions {
    bool show_logo = true;
    bool show_corners = true;
    bool paused_race_overlay = false;
    BackdropAspect backdrop_aspect = BackdropAspect::cover;
    bool wave_active = false; // true draws kWaveFrag even when wave_progress == 0.0f (closed iris)
    f32 wave_progress = 0.0f; // 0 = no wave unless wave_active; >0 = kWaveFrag progress parameter
    f64 time_seconds = 0.0;
    std::string_view notice_text;
    std::string_view footer_override;
    GLuint target_fbo = 0;
    // Optional indexed-pipeline showcase hooks (run inside render_screen before corners/wave):
    // - before_bands_hook: runs after backdrop & IGN_LOGO, before MENUBKG bands & captions (3D cars)
    // - after_captions_hook: runs after bands & .LFT captions, before corners & wave (track/lobby)
    std::function<void(GlIndexedPipeline&, const PixelRect&)> before_bands_hook;
    std::function<void(GlIndexedPipeline&, const PixelRect&)> after_captions_hook;
};

class IgnitionMenuRenderer {
  public:
    IgnitionMenuRenderer() = default;
    ~IgnitionMenuRenderer();

    IgnitionMenuRenderer(const IgnitionMenuRenderer&) = delete;
    IgnitionMenuRenderer& operator=(const IgnitionMenuRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();
    void invalidate_asset_cache() noexcept;

    void ensure_layout(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                       const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                       const IgnitionMenuRenderOptions& opts);

    // Full-screen Ignition menu pass on GlIndexedPipeline (live TEST.PFM + MENU.TAB + IGN_LOGO +
    // corners + optional kWaveFrag transition + crisp .LFT/FreeType text & slider overlay).
    bool render_screen(GlIndexedPipeline& pipeline, HdMenuBackdrop& backdrop,
                       MenuBandCompositor& bands, UiFontAtlas& fonts,
                       const MenuAssetBundle* assets, const IgnitionMenuController& menu,
                       i32 fb_w, i32 fb_h, const IgnitionMenuRenderOptions& opts);

    // Translucent RGBA overlay pass directly onto target_fbo without clearing (used for paused-race
    // Enhanced Settings and standalone tests).
    bool render_overlay(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                        const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                        const IgnitionMenuRenderOptions& opts);

    MenuHitResult hit_test(f32 fb_x, f32 fb_y) const noexcept;
    const std::vector<MenuHitRect>& hit_rects() const noexcept { return hit_rects_; }
    PixelRect ui_canvas() const noexcept { return ui_canvas_; }

  private:
    struct Vertex {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 u = 0.0f;
        f32 v = 0.0f;
        f32 r = 1.0f;
        f32 g = 1.0f;
        f32 b = 1.0f;
        f32 a = 1.0f;
        f32 mode = 0.0f; // 0 = solid, 1 = RGBA tex, 2 = R8 alpha tex
    };

    struct CaptionDraw {
        f32 x = 0.0f;
        f32 y = 0.0f;
        UiFontId font = UiFontId::lft_red_lite;
        std::string text;
        bool raw_lft = true;
        bool centered = false;
        f32 tint_r = 1.0f, tint_g = 1.0f, tint_b = 1.0f, tint_a = 1.0f;
        bool is_notice = false;
    };

    struct SliderDraw {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 0.0f;
        f32 h = 0.0f;
        f32 value_t = 0.0f;
        bool focused = false;
        bool enabled = true;
    };

    struct FallbackBandDraw {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 0.0f;
        f32 h = 0.0f;
        bool blue = false;
        bool focused = false;
        bool enabled = true;
    };

    static constexpr i32 kCanvasW = 480;
    static constexpr i32 kCanvasH = 360;
    static constexpr i32 kScratchPad = 40;
    static constexpr i32 kScratchW = kCanvasW + kScratchPad * 2;

    const GlApi* gl_ = nullptr;
    GLuint prog_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLint u_screen_ = -1;
    GLint u_tex_ = -1;

    IndexedOverlaySlot band_slot_{};
    IndexedOverlaySlot text_slot_{};
    bool band_slot_valid_ = false;
    GlIndexedPipeline* band_slot_owner_ = nullptr;

    GLuint band_rgba_tex_ = 0;
    GLuint logo_rgba_tex_ = 0;
    GLuint corner_rgba_tex_[4]{};
    bool sprites_uploaded_ = false;

    PixelRect ui_canvas_{};
    std::vector<MenuBandRow> left_panels_;
    std::vector<MenuBandRow> right_panels_;
    std::vector<MenuBandRow> banner_panels_;
    std::vector<MenuBandRow> header_left_panels_;
    std::vector<MenuBandRow> header_right_panels_;
    std::array<std::vector<MenuBandRow>, 3> table_col_panels_{};
    std::vector<MenuBandRow> bottom_banner_panels_;
    std::vector<MenuBandRow> tooltip_panels_;
    std::vector<u8> left_scratch_;
    std::vector<u8> right_scratch_;
    std::vector<u8> merged_layer_;
    std::vector<u8> text_layer_;
    std::vector<u8> band_rgba_;
    std::vector<CaptionDraw> captions_;
    std::vector<SliderDraw> sliders_;
    std::vector<FallbackBandDraw> fallback_bands_;
    std::vector<MenuHitRect> hit_rects_;
    std::vector<GlyphQuad> glyph_scratch_;
    std::vector<Vertex> verts_;

    void compute_layout(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                        const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                        const IgnitionMenuRenderOptions& opts);
    bool build_merged_band_layer(const MenuAssetBundle& assets);
    void ensure_rgba_sprites(const MenuAssetBundle& assets);
    void draw_batch(GLuint tex, std::size_t first_vert, std::size_t count);
    void push_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1, f32 v1,
                   f32 r, f32 g, f32 b, f32 a, f32 mode);
    void render_foreground_pass(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                i32 fb_w, i32 fb_h, GLuint target_fbo,
                                bool draw_fallback_bands, bool draw_rgba_bands,
                                bool draw_rgba_logo, bool draw_rgba_corners,
                                const IgnitionMenuRenderOptions& opts,
                                bool skip_indexed_lft = false);
    void restore_gl_state() noexcept;
};

} // namespace rd::ui

#endif // RD_UI_IGNITION_MENU_RENDERER_HPP
