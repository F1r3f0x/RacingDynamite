#ifndef RD_ENHANCED_GL_RACE_RENDERER_HPP
#define RD_ENHANCED_GL_RACE_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/enhanced/lut_blend.hpp>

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

  private:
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
    };

    struct SheetCacheEntry {
        const u8* ptr = nullptr;
        std::size_t size = 0;
        u64 hash = 0;
        i32 base_layer = 0;
        i32 layer_count = 0;
    };

    struct LutCacheEntry {
        const u8* ptr = nullptr;
        std::size_t size = 0;
        u64 hash = 0;
        std::array<LutBlendEntry, 256> fitted{};
    };

    const GlApi* gl_ = nullptr;
    i32 max_array_layers_ = 256;

    // Scene 3D program
    GLuint scene_prog_ = 0;
    GLuint scene_vao_ = 0;
    GLuint scene_vbo_ = 0;
    GLint scene_u_sheets_ = -1;
    GLint scene_u_palette_ = -1;
    GLint scene_u_active_shade_ = -1;
    GLint scene_u_lut_blend_ = -1;
    GLint scene_u_total_layers_ = -1;

    // Indexed 2D overlay program (HUD / Pause / Results / Corners)
    GLuint overlay_prog_ = 0;
    GLuint overlay_vao_ = 0;
    GLuint overlay_vbo_ = 0;
    GLuint overlay_tex_ = 0;
    GLint overlay_u_tex_ = -1;
    GLint overlay_u_lut_blend_ = -1;
    GLint overlay_u_lut_row_ = -1;
    i32 overlay_tex_w_ = 0;
    i32 overlay_tex_h_ = 0;

    // GPU wave transition program
    GLuint wave_prog_ = 0;
    GLuint wave_vao_ = 0;
    GLuint wave_vbo_ = 0;
    GLuint wave_tex_ = 0;
    GLint wave_u_grad_ = -1;
    GLint wave_u_lut_blend_ = -1;
    GLint wave_u_canvas_ = -1;
    GLint wave_u_progress_ = -1;

    // Offscreen FBO blit program
    GLuint blit_prog_ = 0;
    GLuint blit_vao_ = 0;
    GLuint blit_vbo_ = 0;
    GLint blit_u_tex_ = -1;
    GLuint fbo_ = 0;
    GLuint fbo_tex_ = 0;
    i32 fbo_w_ = 0;
    i32 fbo_h_ = 0;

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

    GLuint active_shade_raw_tex_ = 0;
    u64 active_shade_raw_hash_ = 0;
    const u8* active_shade_raw_ptr_ = nullptr;
    std::size_t active_shade_raw_size_ = 0;

    GLuint lut_blend_tex_ = 0;
    std::array<LutCacheEntry, 4> lut_cache_{};
    std::array<f32, 256 * 4 * 4> lut_rgba_{};

    // Reusable per-frame buffers
    std::vector<u8> id_lut_;
    std::vector<u32> candidates_;
    std::vector<ProjectedVertex> proj_verts_;
    std::array<i32, 6000> bucket_heads_{};
    std::vector<BucketItem> bucket_items_;
    std::vector<SceneVertex> scene_verts_;
    std::vector<u8> hud_bg_;
    std::vector<u8> hud_fg_;
    std::vector<u8> overlay_scratch_;

    void sync_sheets(const gfx::LisaTextures& textures);
    void sync_palette_and_luts(const EngineContext& ctx);
    bool ensure_fbo(i32 w, i32 h);
    void blit_fbo_to_screen(i32 fb_w, i32 fb_h);

    void set_viewport_top_down(i32 target_h, const RectI& r, bool scissor);
    void flush_scene_verts();
    void push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1,
                      f32 v1, i32 mode, i32 lut_id, i32 byte_offset);
    void push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                         const SceneVertex& c);

    void render_scene_viewport(const EngineContext& ctx, std::size_t view_idx, const RectI& vp,
                               f64 scale_x, f64 scale_y, f64 depth_bias,
                               const InterpolationState* interp, f64 alpha);
    void draw_overlay_buffer(i32 target_h, const RectI& dst, std::span<const u8> pixels, i32 tex_w,
                             i32 tex_h, i32 lut_row = 3);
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
