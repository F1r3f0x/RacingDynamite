#ifndef RD_ENHANCED_GL_RACE_RENDERER_HPP
#define RD_ENHANCED_GL_RACE_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/enhanced/gl_texture_page_store.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/enhanced/perf_stats.hpp>
#include <rd/enhanced/track_seam_stitcher.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/ignition_menu_renderer.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace rd::assets {
struct TfxPatchBundle;
}

namespace rd::enhanced {

struct RaceRenderTarget {
    GLuint target_fbo = 0;
    bool draw_hud = true;
    const gfx::LisaCamera* camera_override = nullptr;
    rd::ui::GlideRenderOptions glide{};
};

class GlRaceRenderer {
  public:
    GlRaceRenderer() = default;
    ~GlRaceRenderer();

    GlRaceRenderer(const GlRaceRenderer&) = delete;
    GlRaceRenderer& operator=(const GlRaceRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr,
              ui::IgnitionMenuRenderer* menus = nullptr);
    void set_artwork_override(std::string_view id, const rd::assets::RgbaImage* image);
    void set_artwork_store(const GlArtworkStore* store) noexcept;
    void set_texture_store(const GlTexturePageStore* store) noexcept;
    void set_tfx_patch(const rd::assets::TfxPatchBundle* bundle) noexcept;
    void set_artwork_enabled(bool enabled) noexcept;
    bool ensure_tfx_race_textures(const EngineContext& ctx);
    bool has_tfx_race_textures() const noexcept { return tfx_cache_.valid; }
    const gfx::LisaTextures& tfx_race_textures() const noexcept { return tfx_race_textures_; }
    bool last_frame_hd_scene() const noexcept { return pipeline_.hd_scene_active(); }
    bool last_frame_3dfx() const noexcept { return last_frame_3dfx_; }
    void shutdown();

    void render_race(EngineContext& ctx, int fb_w, int fb_h, const EnhancedConfig& cfg,
                     const InterpolationState* interp = nullptr, f64 alpha = 1.0,
                     const RaceRenderTarget& target = {});

    const RaceRenderStats& last_stats() const noexcept { return last_stats_; }

  private:
    static constexpr i32 kNumBuckets = 16384;

    using SceneVertex = rd::ui::IndexedVertex;
    using OverlayTexSlot = rd::ui::IndexedOverlaySlot;

    struct BucketItem {
        i32 next = -1;
        SceneVertex v0{}, v1{}, v2{};
        u32 group_id = 0;
    };

    struct HudBgCacheKey {
        bool valid = false;
        i32 track_idx = -1;
        const u8* sheet_ptr = nullptr;
        i32 vw = 0, vh = 0, tier = -1;
        bool paused = false;
        f64 cam_height_offset = 0.0;
        u32 ai_random = 0;
        i32 completed_laps = 0;
        i32 current_standing_rank = 0;
        bool has_quit_or_finished = false;
        i32 finish_position = 0;
        f64 race_time_snapshot = 0.0;
        f64 lap_elapsed = 0.0;
        std::array<f64, 3> splits{};
        i32 game_mode = 0;
        i32 racer_count = 0;
        bool has_ghost_opponent = false;
        i32 pursuit_remaining = 0;
        f64 countdown = 0.0;
        i32 gear = -1;
        u32 artwork_mask = 0;
        u64 font_gen = 0;

        bool operator==(const HudBgCacheKey&) const = default;
    };

    struct HudFgCacheKey {
        bool valid = false;
        i32 track_idx = -1;
        const u8* sheet_ptr = nullptr;
        i32 vw = 0, vh = 0, tier = -1;
        bool paused = false;
        f64 cam_height_offset = 0.0;
        u32 ai_random = 0;
        f64 speed = 0.0;
        i32 turbo_icon = -1;
        i32 sign_tile = -1;
        i32 start_panel = -1;
        i32 game_mode = 0;
        i32 racer_count = 0;
        i32 finish_position = 0;
        bool has_quit_or_finished = false;
        f64 timing_finish = 0.0;
        f64 timing_elapsed = 0.0;
        u64 artwork_mask = 0;
        u64 font_gen = 0;

        bool operator==(const HudFgCacheKey&) const = default;
    };

    struct HudTextSlot {
        GLuint tex = 0;
        i32 hud_slot = -1;
        u64 font_gen = 0;
        i32 target_w = 0;
        i32 target_h = 0;
        i32 raster_scale = 0;
        std::string text;
    };

    rd::ui::GlIndexedPipeline pipeline_;
    // The player shares one instance with settings, front-end menus and hints.
    std::unique_ptr<ui::IgnitionMenuRenderer> standalone_menus_;
    ui::IgnitionMenuRenderer* menus_ = nullptr;
    std::vector<u8> menu_scratch_;

    std::array<OverlayTexSlot, 2> hud_bg_tex_{};
    std::array<OverlayTexSlot, 2> hud_fg_tex_{};
    std::array<OverlayTexSlot, 4> corner_tex_{};
    bool corners_cached_ = false;
    OverlayTexSlot misc_overlay_tex_{};
    std::array<HudBgCacheKey, 2> hud_bg_keys_{};
    std::array<HudFgCacheKey, 2> hud_fg_keys_{};
    std::array<std::array<HudTextSlot, 8>, 2> hud_text_slots_{};
    std::vector<u8> hud_text_rgba_;

    // Reusable per-frame buffers
    std::vector<u8> id_lut_;
    std::vector<u32> candidates_;
    std::vector<ProjectedVertex> proj_verts_;
    std::array<i32, kNumBuckets> bucket_heads_{};
    std::vector<BucketItem> bucket_items_;
    std::vector<SceneVertex> direct_verts_;
    std::vector<u8> hud_bg_;
    std::vector<u8> hud_fg_;
    std::vector<u8> overlay_scratch_;
    std::vector<u8> badge_scratch_;
    GlArtworkStore own_artwork_;
    const GlArtworkStore* shared_artwork_ = nullptr;
    const GlTexturePageStore* shared_textures_ = nullptr;
    const rd::assets::TfxPatchBundle* tfx_bundle_ = nullptr;
    struct TfxRaceCacheKey {
        bool valid = false;
        i32 track_idx = -1;
        const u8* sheet0_ptr = nullptr;
        std::size_t sheet0_size = 0;
        const u8* sheet8_ptr = nullptr;
        std::size_t sheet8_size = 0;
        u64 sheet8_hash = 0;
        const rd::assets::TfxPatchBundle* bundle_ptr = nullptr;
        u64 bundle_gen = 0;
        bool operator==(const TfxRaceCacheKey&) const = default;
    };
    TfxRaceCacheKey tfx_cache_{};
    gfx::LisaTextures tfx_race_textures_;
    std::vector<rd::ui::HdPageBinding> hd_page_bindings_;
    bool artwork_enabled_ = true;
    bool last_frame_3dfx_ = false;
    std::vector<u8> obj_roles_;
    TrackSeamStitcher seam_stitcher_;
    RaceRenderStats last_stats_{};

    void push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1,
                      f32 v1, i32 mode, i32 lut_id, i32 byte_offset, i32 flags);
    void push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                         const SceneVertex& c, u32 group_id = 0);

    void render_scene_viewport(const EngineContext& ctx, std::size_t view_idx, const RectI& vp,
                               f64 scale_x, f64 scale_y, f64 depth_bias,
                               const InterpolationState* interp, f64 alpha,
                               bool repair_track_seams, bool use_3dfx,
                               const gfx::LisaCamera* camera_override = nullptr);
    void draw_hud_viewport(EngineContext& ctx, std::size_t view_idx, const RectI& vp,
                           HudScale hud_scale_setting, const InterpolationState* interp, f64 alpha);
    void draw_notices(EngineContext& ctx, const EnhancedViewportLayout& layout, HudScale scale);
    struct MenuCaptions {
        RectI dst{};
        i32 width = 0, height = 0;
        std::vector<ui::MenuText> lines;
        std::vector<ui::MenuSprite> sprites;
        std::span<u8> foreground{};
    };
    GLuint artwork(std::string_view id) const noexcept;
    GLuint indexed_artwork(std::string_view prefix, i32 index) const;
    GLuint trophy_artwork(i32 tier, i32 place) const;
    GLuint hud_text_texture(std::size_t view_slot, std::size_t text_slot, i32 hud_font_slot,
                            std::string_view text, i32 target_w, i32 target_h, i32 raster_scale);
    void defer_indexed_sprites(const RectI& dst, i32 logical_w, i32 logical_h,
                               std::span<const ui::MenuSprite> sprites,
                               const RectI* clip_override = nullptr);
    void draw_results_overlay(EngineContext& ctx, const RectI& canvas, const ui::MenuLayers* hd,
                              MenuCaptions* captions);
    void draw_menu_foreground(const EngineContext& ctx, ui::MenuLayers frame, std::span<u8> pixels,
                              const MenuCaptions* captions,
                              std::span<const ui::MenuSprite> sprites = {});
    void draw_corners_overlay(EngineContext& ctx, const RectI& canvas, HudScale hud_scale_setting);
    void draw_pause_overlay(EngineContext& ctx, const RectI& canvas, const ui::MenuLayers* hd,
                            MenuCaptions* captions);
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_RACE_RENDERER_HPP
