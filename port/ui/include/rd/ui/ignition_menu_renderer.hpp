#ifndef RD_UI_IGNITION_MENU_RENDERER_HPP
#define RD_UI_IGNITION_MENU_RENDERER_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/ignition_menu.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/procedural_chrome.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <array>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::ui {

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

// Retail text coordinates in the logical canvas of the current menu.
struct MenuText {
    i32 x, y;
    UiFontId font;
    std::string text;
    bool centered = false;
    i32 clip_right = 0; // Exclusive reveal edge, zero for no clipping.
    bool raw_lft = true;
    f32 tint_r = 1.0f, tint_g = 1.0f, tint_b = 1.0f, tint_a = 1.0f;
    bool is_notice = false;
    // A positive rectangle sets the final bounds of a help line or artwork label.
    // Fractional coordinates keep fitted text centered during scaling.
    struct {
        f32 x, y, w, h;
    } fit{};
};

struct MenuSprite {
    GLuint texture = 0;
    f32 x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; // Logical canvas coordinates
    i32 clip_right = 0; // Exclusive logical right edge, 0 for no clipping
};

struct IgnitionMenuRenderOptions {
    bool show_logo = true;
    bool show_corners = true;
    bool paused_race_overlay = false;
    bool procedural_chrome = false;
    bool hd_fonts = false;
    BackdropAspect backdrop_aspect = BackdropAspect::cover;
    bool wave_active = false; // true draws the iris even when wave_progress == 0.0f (closed iris)
    f32 wave_progress = 0.0f; // 0 = no wave unless wave_active; >0 = iris progress parameter
    f64 time_seconds = 0.0;
    std::string_view notice_text;
    std::string_view footer_override;
    GLuint target_fbo = 0;
    // Optional indexed-pipeline showcase hooks (run inside render_screen before corners/wave):
    // - before_bands_hook: runs after backdrop & IGN_LOGO, before MENUBKG bands & captions (3D cars)
    // - after_captions_hook: after indexed captions (track/lobby). In procedural mode both
    //   hooks finish before the post-resolve bands and captions.
    std::function<void(GlIndexedPipeline&, const PixelRect&)> before_bands_hook;
    std::function<void(GlIndexedPipeline&, const PixelRect&)> after_captions_hook;
    // Optional labels populated by the showcase hooks before the foreground pass.
    const std::vector<MenuText>* extra_text = nullptr;
    // Optional Phase 6 HD 3D texture bindings for the TEST.PFM menu backdrop.
    std::span<const HdPageBinding> backdrop_hd_pages{};
    // Optional 3Dfx Glide rendering options for the TEST.PFM menu backdrop.
    GlideRenderOptions glide{};
};

// A group can be revealed from the left by the race results animation.
struct MenuBandGroup {
    std::span<const MenuBandRow> rows;
    i32 clip_right = 0; // Exclusive logical coordinate, zero for the full group.
};

// A resolved screen or overlay. Scene providers supply layout and content.
// The renderer owns the layer order, chrome geometry and GL resources.
struct MenuLayers {
    i32 fb_w = 0, fb_h = 0;
    GLuint target_fbo = 0;
    PixelRect canvas{};
    i32 width = 0, height = 0;
    TextMode text_mode = TextMode::menu;
    std::span<const MenuBandGroup> groups{};
    std::function<void()> foreground{};
    PixelRect corners{};
    f32 corner_radius_limit = 0.0f; // Race HUD safe area, in framebuffer pixels.
    PixelRect wave_canvas{};
    std::span<const f32> waves{};
    std::function<void()> notices{};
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
    // optional post-resolve chrome, .LFT/FreeType text, sliders and iris).
    bool render_screen(GlIndexedPipeline& pipeline, HdMenuBackdrop& backdrop,
                       MenuBandCompositor& bands, UiFontAtlas& fonts,
                       const MenuAssetBundle* assets, const IgnitionMenuController& menu,
                       i32 fb_w, i32 fb_h, const IgnitionMenuRenderOptions& opts);

    // Translucent RGBA overlay pass directly onto target_fbo without clearing (used for paused-race
    // Enhanced Settings and standalone tests).
    bool render_overlay(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                        const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                        const IgnitionMenuRenderOptions& opts);

    void set_font_atlas(UiFontAtlas& fonts) noexcept { text_fonts_ = &fonts; }
    const UiFontAtlas* font_atlas() const noexcept { return text_fonts_; }
    bool has_beveled_fonts() const noexcept {
        return text_fonts_ && text_fonts_->has_beveled_fonts();
    }
    void render_text(const MenuLayers& frame, std::span<const MenuText> captions,
                     GLuint indexed_wave = 0);
    void render_premultiplied_sprites(const MenuLayers& frame, std::span<const MenuSprite> sprites);
    void render_layers(const MenuLayers& frame);
    void render_indexed_text(GlIndexedPipeline& pipeline, std::span<const u8> pixels,
                             i32 width, i32 height, const PixelRect& canvas,
                             i32 fb_w, i32 fb_h, GLuint target_fbo);

    MenuHitResult hit_test(f32 fb_x, f32 fb_y) const noexcept;
    const std::vector<MenuHitRect>& hit_rects() const noexcept { return hit_rects_; }
    PixelRect ui_canvas() const noexcept { return ui_canvas_; }
    ProceduralChromeRenderer& procedural_chrome() noexcept { return proc_chrome_; }

  private:
    struct Batch {
        GLuint tex;
        std::size_t first, count;
    };
    struct Vertex {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 u = 0.0f;
        f32 v = 0.0f;
        f32 r = 1.0f;
        f32 g = 1.0f;
        f32 b = 1.0f;
        f32 a = 1.0f;
        f32 mode = 0.0f; // 0 = solid, 1 = RGBA, 2 = R8 alpha, 3 = color-keyed RGBA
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

    ProceduralChromeRenderer proc_chrome_;
    const GlApi* gl_ = nullptr;
    GLuint prog_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLint u_screen_ = -1;
    GLint u_tex_ = -1;
    GLint u_wave_ = -1, u_has_wave_ = -1;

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
    std::vector<SdfBandCapsule> capsules_;
    std::vector<MenuText> captions_;
    std::vector<SliderDraw> sliders_;
    std::vector<FallbackBandDraw> fallback_bands_;
    std::vector<MenuHitRect> hit_rects_;
    std::vector<GlyphQuad> glyph_scratch_;
    std::vector<Vertex> verts_;
    std::vector<Batch> batches_;
    UiFontAtlas* text_fonts_ = nullptr;

    void begin_batch(GLuint tex);
    void finish_quads();
    void draw_batches(UiFontAtlas& fonts, i32 fb_w, i32 fb_h, GLuint target_fbo, GLuint indexed_wave);
    void append_text(UiFontAtlas& fonts, const MenuLayers& frame, const MenuText& cap,
                     bool beveled, const MenuAssetBundle* keyed = nullptr);

    void compute_layout(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                        const IgnitionMenuController& menu, i32 fb_w, i32 fb_h,
                        const IgnitionMenuRenderOptions& opts);
    bool build_merged_band_layer(const MenuAssetBundle& assets);
    void ensure_rgba_sprites(const MenuAssetBundle& assets);
    void draw_batch(GLuint tex, std::size_t first_vert, std::size_t count);
    void push_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1, f32 v1,
                   f32 r, f32 g, f32 b, f32 a, f32 mode);
    enum class Captions { all, body, notices };
    struct ForegroundOptions {
        bool draw_fallback_bands = false;
        bool draw_rgba_bands = false;
        bool draw_rgba_logo = false;
        bool draw_rgba_corners = false;
        bool skip_indexed_lft = false;
        Captions captions = Captions::all;
        GLuint indexed_wave = 0;
    };
    void render_foreground_pass(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                i32 fb_w, i32 fb_h, const IgnitionMenuRenderOptions& opts,
                                ForegroundOptions pass);
    void render_procedural_menu(UiFontAtlas& fonts, const MenuAssetBundle* assets,
                                i32 fb_w, i32 fb_h, const IgnitionMenuRenderOptions& opts,
                                const PixelRect& backdrop_canvas, bool overlay);
    void restore_gl_state() noexcept;
};

} // namespace rd::ui

#endif // RD_UI_IGNITION_MENU_RENDERER_HPP
