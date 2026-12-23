#ifndef RD_ENHANCED_GL_RACE_RENDERER_HPP
#define RD_ENHANCED_GL_RACE_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/enhanced/perf_stats.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace rd::enhanced {

class GlRaceRenderer {
  public:
    GlRaceRenderer() = default;
    ~GlRaceRenderer();

    GlRaceRenderer(const GlRaceRenderer&) = delete;
    GlRaceRenderer& operator=(const GlRaceRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();

    void render_race(EngineContext& ctx, int fb_w, int fb_h, const EnhancedConfig& cfg,
                     const InterpolationState* interp = nullptr, f64 alpha = 1.0);

    const RaceRenderStats& last_stats() const noexcept { return last_stats_; }

  private:
    static constexpr i32 kNumBuckets = 16384;

    struct SceneVertex {
        f32 x, y, z, w;
        f32 u, v;
        i32 mode;
        i32 lut_id;
        i32 byte_offset;
        i32 flags;
    };

    struct BucketItem {
        i32 next = -1;
        SceneVertex v0{}, v1{}, v2{};
        u32 group_id = 0;
    };

    struct BlendRect {
        i32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        u32 group_id = 0;
    };

    struct OverlayTexSlot {
        GLuint tex = 0;
        i32 w = 0;
        i32 h = 0;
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
        u64 notices_hash = 0;

        bool operator==(const HudFgCacheKey&) const = default;
    };

    struct SheetCacheEntry {
        const u8* ptr = nullptr;
        std::size_t size = 0;
        u64 hash = 0;
        i32 base_layer = 0;
        i32 layer_count = 0;
    };

    struct RawLutCacheEntry {
        const u8* ptr = nullptr;
        std::size_t size = 0;
        u64 hash = 0;
        bool valid = false;
    };

    const GlApi* gl_ = nullptr;
    i32 max_array_layers_ = 256;
    bool scissor_enabled_ = false;

    // Scene 3D program (renders into RG8UI idx_fbo_)
    GLuint scene_prog_ = 0;
    GLuint scene_vao_ = 0;
    GLuint scene_vbo_ = 0;
    GLint scene_u_sheets_ = -1;
    GLint scene_u_luts_ = -1;
    GLint scene_u_dst_idx_ = -1;
    GLint scene_u_total_layers_ = -1;

    // Enclosed-crack seam-seal program (RG8UI snap_tex_ -> idx_fbo_)
    GLuint seam_prog_ = 0;
    GLuint seam_vao_ = 0;
    GLuint seam_vbo_ = 0;
    GLint seam_u_src_idx_ = -1;
    GLint seam_u_vp_bounds_ = -1;
    GLint seam_u_radius_ = -1;

    // Indexed 2D overlay program (HUD / Pause / Results / Corners -> idx_fbo_)
    GLuint overlay_prog_ = 0;
    GLuint overlay_vao_ = 0;
    GLuint overlay_vbo_ = 0;
    std::array<OverlayTexSlot, 2> hud_bg_tex_{};
    std::array<OverlayTexSlot, 2> hud_fg_tex_{};
    std::array<OverlayTexSlot, 4> corner_tex_{};
    bool corners_cached_ = false;
    OverlayTexSlot misc_overlay_tex_{};
    std::array<HudBgCacheKey, 2> hud_bg_keys_{};
    std::array<HudFgCacheKey, 2> hud_fg_keys_{};
    GLint overlay_u_tex_ = -1;
    GLint overlay_u_luts_ = -1;
    GLint overlay_u_dst_idx_ = -1;
    GLint overlay_u_lut_row_ = -1;

    // GPU wave transition program (-> idx_fbo_)
    GLuint wave_prog_ = 0;
    GLuint wave_vao_ = 0;
    GLuint wave_vbo_ = 0;
    GLuint wave_tex_ = 0;
    GLint wave_u_grad_ = -1;
    GLint wave_u_luts_ = -1;
    GLint wave_u_dst_idx_ = -1;
    GLint wave_u_canvas_ = -1;
    GLint wave_u_progress_ = -1;

    // Final palette resolve + aspect-fit blit program (idx_tex_ -> default FBO 0)
    GLuint resolve_prog_ = 0;
    GLuint resolve_vao_ = 0;
    GLuint resolve_vbo_ = 0;
    GLint resolve_u_idx_tex_ = -1;
    GLint resolve_u_palette_ = -1;
    GLint resolve_u_src_size_ = -1;
    GLint resolve_u_canvas_gl_ = -1;
    GLint resolve_u_divider_x_ = -1;
    GLint resolve_u_filter_linear_ = -1;

    // Offscreen RG8UI palette-indexed framebuffer pair (idx + snapshot)
    GLuint idx_fbo_ = 0;
    GLuint idx_tex_ = 0;
    GLuint snap_fbo_ = 0;
    GLuint snap_tex_ = 0;
    i32 idx_w_ = 0;
    i32 idx_h_ = 0;

    // Texture caches
    GLuint sheets_tex_ = 0;
    i32 total_layers_ = 0;
    std::vector<SheetCacheEntry> sheet_cache_;
    std::vector<i32> sheet_base_bytes_;
    std::vector<u8> sheet_staging_;

    GLuint palette_tex_ = 0;
    bool palette_valid_ = false;
    hal::Palette256 cached_palette_{};
    std::array<u8, 256 * 4> palette_rgba_{};

    // Raw 256x256x4 GL_R8UI LUT array: 0=.TAB, 1=.SHD, 2=transparency, 3=.PAN
    GLuint luts_tex_ = 0;
    std::array<RawLutCacheEntry, 4> lut_cache_{};
    std::vector<u8> lut_identity_;

    // Reusable per-frame buffers
    std::vector<u8> id_lut_;
    std::vector<u32> candidates_;
    std::vector<ProjectedVertex> proj_verts_;
    std::array<i32, kNumBuckets> bucket_heads_{};
    std::vector<BucketItem> bucket_items_;
    std::vector<SceneVertex> opaque_verts_;
    std::vector<SceneVertex> blend_verts_;
    std::vector<BlendRect> blend_rects_;
    std::vector<u8> hud_bg_;
    std::vector<u8> hud_fg_;
    std::vector<u8> overlay_scratch_;
    RaceRenderStats last_stats_{};

    void sync_sheets(const gfx::LisaTextures& textures);
    void sync_palette_and_luts(const EngineContext& ctx);
    bool ensure_idx_fbos(i32 w, i32 h);
    GLuint dst_read_tex() const noexcept;
    void sync_dst_for_blend(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1);
    void snapshot_rect(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1);
    void resolve_to_screen(i32 fb_w, i32 fb_h, const EnhancedViewportLayout& layout);

    void set_viewport_top_down(i32 target_h, const RectI& r, bool scissor);
    void draw_scene_batch(const std::vector<SceneVertex>& verts, bool bind_snapshot);
    void flush_opaque();
    void push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1,
                      f32 v1, i32 mode, i32 lut_id, i32 byte_offset, i32 flags);
    void push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                         const SceneVertex& c, u32 group_id = 0);
    void run_seam_seal_pass(i32 target_h, const EnhancedViewportLayout& layout);

    void render_scene_viewport(const EngineContext& ctx, std::size_t view_idx, i32 target_h,
                               const RectI& vp, f64 scale_x, f64 scale_y, f64 depth_bias,
                               const InterpolationState* interp, f64 alpha);
    void init_overlay_slot(OverlayTexSlot& slot);
    void delete_overlay_slot(OverlayTexSlot& slot);
    void upload_overlay_slot(OverlayTexSlot& slot, std::span<const u8> pixels, i32 tex_w,
                             i32 tex_h);
    void draw_overlay_slot(i32 target_h, const RectI& dst, const OverlayTexSlot& slot,
                           i32 lut_row = 3);
    void draw_overlay_buffer(i32 target_h, const RectI& dst, OverlayTexSlot& slot,
                             std::span<const u8> pixels, i32 tex_w, i32 tex_h, i32 lut_row = 3);
    void draw_wave_overlay(i32 target_h, const RectI& canvas, f32 progress);
    void draw_hud_viewport(EngineContext& ctx, std::size_t view_idx, i32 target_h, const RectI& vp,
                           HudScale hud_scale_setting, const InterpolationState* interp, f64 alpha);
    void draw_results_overlay(EngineContext& ctx, i32 target_h, const RectI& canvas);
    void draw_corners_overlay(EngineContext& ctx, i32 target_h, const RectI& canvas,
                              HudScale hud_scale_setting);
    void draw_pause_overlay(const EngineContext& ctx, i32 target_h, const RectI& canvas);
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_RACE_RENDERER_HPP
