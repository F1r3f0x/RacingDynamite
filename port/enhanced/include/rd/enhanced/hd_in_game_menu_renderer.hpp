#ifndef RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP
#define RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <array>
#include <string>
#include <vector>

namespace rd::enhanced {

// Native-resolution HD renderer for all 25 in-game Ignition menu pages + MENUCAR.MSH 3D cars.
// Strictly read-only on EngineContext (zero core mutation; live switchable to Original 320x200).
class HdInGameMenuRenderer {
  public:
    HdInGameMenuRenderer() = default;
    ~HdInGameMenuRenderer();

    HdInGameMenuRenderer(const HdInGameMenuRenderer&) = delete;
    HdInGameMenuRenderer& operator=(const HdInGameMenuRenderer&) = delete;

    bool init(const rd::ui::GlApi& api, std::string* error = nullptr);
    bool load_assets(hal::IFileSystem& files, std::string* error = nullptr);
    void shutdown();

    static bool can_render_hd(const EngineContext& ctx) noexcept;
    static bool can_toggle_graphics(const EngineContext& ctx) noexcept;

    bool render(const EngineContext& ctx, i32 fb_w, i32 fb_h, const EnhancedConfig& cfg,
                f64 dt_seconds, GLuint target_fbo = 0);

  private:
    struct TextVert {
        f32 x, y;
        f32 u, v;
        f32 r, g, b, a;
        f32 is_rgba;
    };

    struct BucketTri {
        i32 next = -1;
        rd::ui::IndexedVertex v0, v1, v2;
        u32 group_id = 0;
    };

    static constexpr i32 kNumBuckets = 2048;

    void draw_menu_sprite(const EngineContext& ctx, const RdMenuSprite& sp,
                          const rd::ui::PixelRect& ui_canvas, i32 lut_row = 3);
    void draw_raw_sprite_transformed(std::span<const u8> sheet, i32 width, i32 height, i32 stride,
                                     f32 origin_x, f32 origin_y, const RdMenuSprite& sp,
                                     const rd::ui::PixelRect& ui_canvas, i32 lut_row = 3);
    void render_menu_cars_3d(const EngineContext& ctx, const rd::ui::PixelRect& ui_canvas);
    void render_text_pass(i32 fb_w, i32 fb_h, GLuint target_fbo);

    const rd::ui::GlApi* gl_ = nullptr;
    rd::ui::GlIndexedPipeline pipeline_;
    rd::ui::HdMenuBackdrop backdrop_;
    rd::ui::MenuBandCompositor band_compositor_;
    rd::ui::MenuAssetBundle menu_assets_;
    rd::ui::UiFontAtlas font_atlas_;
    bool assets_loaded_ = false;

    rd::ui::IndexedOverlaySlot sprite_slot_{};
    std::vector<u8> sprite_scratch_;

    // Crisp nearest-filtered .LFT / fallback text pass
    GLuint text_prog_ = 0;
    GLuint text_vao_ = 0;
    GLuint text_vbo_ = 0;
    GLint text_u_screen_ = -1;
    GLint text_u_tex_ = -1;
    std::vector<TextVert> text_verts_;
    std::vector<rd::ui::GlyphQuad> glyph_scratch_;

    // 3D car preview projection scratch
    std::vector<ProjectedVertex> proj_verts_;
    std::array<i32, kNumBuckets> bucket_heads_{};
    std::vector<BucketTri> bucket_items_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP
