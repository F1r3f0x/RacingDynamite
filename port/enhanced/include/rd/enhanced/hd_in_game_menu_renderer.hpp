#ifndef RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP
#define RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/enhanced/gl_texture_page_store.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rd::assets {
struct RgbaImage;
}

namespace rd::ui {
struct MenuText;
}

namespace rd::enhanced {

class GlUiRenderer;
class EnhancedInGameMenu;
struct CapturedFrame;

// Supplies the indexed scene and page data to the shared Enhanced menu renderer.
// Strictly read-only on EngineContext (zero core mutation; live switchable to Original 320x200).
class HdInGameMenuRenderer {
  public:
    HdInGameMenuRenderer() = default;
    ~HdInGameMenuRenderer();

    HdInGameMenuRenderer(const HdInGameMenuRenderer&) = delete;
    HdInGameMenuRenderer& operator=(const HdInGameMenuRenderer&) = delete;

    bool init(const rd::ui::GlApi& api, std::string* error = nullptr);
    bool load_assets(hal::IFileSystem& files, std::string* error = nullptr);
    // Upload a private copy. A null image restores this item's indexed sprite.
    void set_artwork_override(std::string_view id, const rd::assets::RgbaImage* image);
    void set_artwork_store(const GlArtworkStore* store) noexcept;
    void set_texture_store(const GlTexturePageStore* store) noexcept;
    void set_artwork_enabled(bool enabled) noexcept;
    bool last_frame_hd_scene() const noexcept { return pipeline_.hd_scene_active(); }
    void shutdown();

    static bool can_render_hd(const EngineContext& ctx) noexcept;
    static bool can_toggle_graphics(const EngineContext& ctx) noexcept;

    bool render(GlUiRenderer& ui, EnhancedInGameMenu& menu, const EngineContext& ctx,
                i32 fb_w, i32 fb_h, const EnhancedConfig& cfg, f64 dt_seconds,
                GLuint target_fbo = 0, f64 time_seconds = 0.0,
                rd::ui::GlideRenderOptions glide = {});
    bool render_loading(GlUiRenderer& ui, const EngineContext& ctx, const CapturedFrame& frame,
                        i32 fb_w, i32 fb_h, const EnhancedConfig& cfg, GLuint target_fbo = 0);
    bool render_classic_3dfx(const EngineContext& ctx, i32 fb_w, i32 fb_h, f64 dt_seconds,
                             GLuint target_fbo = 0);

    bool assets_loaded() const noexcept { return assets_loaded_; }
    rd::ui::GlIndexedPipeline& pipeline() noexcept { return pipeline_; }
    rd::ui::HdMenuBackdrop& backdrop() noexcept { return backdrop_; }
    rd::ui::MenuBandCompositor& band_compositor() noexcept { return band_compositor_; }
    const rd::ui::MenuAssetBundle& menu_assets() const noexcept { return menu_assets_; }

  private:
    // 480x360 showcase helpers invoked from IgnitionMenuRenderer hooks (Phase 2).
    void draw_track_preview_480(const EngineContext& ctx, const rd::ui::PixelRect& ui_canvas);
    void draw_car_select_480(const EngineContext& ctx, const rd::ui::PixelRect& ui_canvas,
                             std::vector<rd::ui::MenuText>* hd_labels);
    void draw_lobby_showcase_480(const EngineContext& ctx, const rd::ui::PixelRect& ui_canvas,
                                 std::vector<rd::ui::MenuText>* hd_names);

    struct BucketTri {
        i32 next = -1;
        rd::ui::IndexedVertex v0, v1, v2;
        u32 group_id = 0;
    };

    static constexpr i32 kNumBuckets = 2048;

    GLuint artwork(std::string_view id) const noexcept;
    GLuint indexed_artwork(std::string_view prefix, i32 index) const;
    void draw_menu_sprite_mapped(const EngineContext& ctx, const RdMenuSprite& sp,
                                 const rd::ui::PixelRect& ui_canvas, f32 canvas_w, f32 canvas_h,
                                 f32 dst_x, f32 dst_y, f32 scale_x, f32 scale_y, GLuint replacement);
    void draw_raw_sprite_mapped(std::span<const u8> sheet, i32 width, i32 height, i32 stride,
                                f32 origin_x, f32 origin_y, f32 center_x, f32 center_y,
                                f32 scale_x, f32 scale_y, f32 angle, f32 canvas_w, f32 canvas_h,
                                const rd::ui::PixelRect& ui_canvas, GLuint replacement);
    void render_menu_cars_3d_mapped(const EngineContext& ctx, const rd::ui::PixelRect& ui_canvas,
                                    f64 sx_map, f64 sy_map, f64 x_off, f64 y_off, f64 canvas_w,
                                    f64 canvas_h);

    const rd::ui::GlApi* gl_ = nullptr;
    rd::ui::GlIndexedPipeline pipeline_;
    rd::ui::HdMenuBackdrop backdrop_;
    rd::ui::MenuBandCompositor band_compositor_;
    rd::ui::MenuAssetBundle menu_assets_;
    bool assets_loaded_ = false;
    GlArtworkStore own_artwork_;
    const GlArtworkStore* shared_artwork_ = nullptr;
    const GlTexturePageStore* shared_textures_ = nullptr;
    std::vector<rd::ui::HdPageBinding> hd_page_bindings_;
    bool artwork_enabled_ = true;
    bool hd_textures_frame_enabled_ = true;
    rd::ui::GlideRenderOptions glide_frame_opts_{};

    GLuint loading_overlay_tex_ = 0;
    i32 cached_loading_track_ = -1;
    std::vector<u8> cached_loading_pic_;
    std::vector<u8> loading_pixels_;
    std::vector<u8> loading_rgba_;

    rd::ui::IndexedOverlaySlot sprite_slot_{};
    rd::ui::IndexedOverlaySlot text_slot_{};
    std::vector<u8> sprite_scratch_;
    std::vector<u8> text_layer_;

    // 3D car preview projection scratch
    std::vector<ProjectedVertex> proj_verts_;
    std::array<i32, kNumBuckets> bucket_heads_{};
    std::vector<BucketTri> bucket_items_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_HD_IN_GAME_MENU_RENDERER_HPP
