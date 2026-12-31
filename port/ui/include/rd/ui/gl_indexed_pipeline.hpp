#ifndef RD_UI_GL_INDEXED_PIPELINE_HPP
#define RD_UI_GL_INDEXED_PIPELINE_HPP

#include <rd/core/gfx/lisa/lisa_textures.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace rd::ui {

struct PixelRect {
    i32 x = 0;
    i32 y = 0;
    i32 w = 0;
    i32 h = 0;
};

struct IndexedVertex {
    f32 x, y, z, w;
    f32 u, v;
    i32 mode;
    i32 lut_id;
    i32 byte_offset;
    i32 flags;
};

struct IndexedOverlaySlot {
    GLuint tex = 0;
    i32 w = 0;
    i32 h = 0;
};

struct HdPageBinding {
    GLuint tex = 0;         // GL_TEXTURE_2D (straight RGBA8, GL_REPEAT)
    bool has_alpha = false; // true if any texel has alpha < 255
};

struct GlideRenderOptions {
    bool effects_enabled = false;
    bool bilinear_filter = false;
};

struct IndexedPipelineCounters {
    u32 opaque_tris = 0;
    u32 blend_tris = 0;
    u32 draw_calls = 0;
    u32 blend_batches = 0;
    u32 texture_barriers = 0;
    u32 snapshot_blits = 0;
    f64 snapshot_mpix = 0.0;
    u32 sheet_uploads = 0;
    u32 lut_uploads = 0;
    u32 overlay_uploads = 0;
};

class GlIndexedPipeline {
  public:
    struct ResolveParams {
        i32 dst_w = 0;
        i32 dst_h = 0;
        PixelRect canvas{};
        i32 divider_x0 = 0;
        i32 divider_x1 = 0;
        bool cover_crop = false;
        GLuint target_fbo = 0;
        bool clear_target = true;
        // Resolve a top-down slot into canvas instead of the frame. Index 0 is transparent.
        IndexedOverlaySlot overlay{};
    };

    GlIndexedPipeline() = default;
    ~GlIndexedPipeline();

    GlIndexedPipeline(const GlIndexedPipeline&) = delete;
    GlIndexedPipeline& operator=(const GlIndexedPipeline&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();

    bool begin_frame(i32 render_w, i32 render_h);
    void clear_viewport(u8 color_idx, u8 cov_flag = 0);
    void set_viewport_top_down(const PixelRect& r, bool scissor);
    void disable_scissor();

    void sync_sheets(const gfx::LisaTextures& textures);
    void sync_palette(const hal::Palette256& palette);
    void sync_luts(const std::array<std::span<const u8>, 4>& luts);

    // Hybrid RGBA8 MRT mode for Phase 6 HD 3D .TEX overrides.
    // Default (no non-zero bindings) keeps the bit-exact GL_RG8UI path with zero extra targets.
    void set_hd_pages(std::span<const HdPageBinding> pages,
                      std::array<f32, 3> env_scale = {1.0f, 1.0f, 1.0f},
                      std::array<f32, 3> env_bias = {0.0f, 0.0f, 0.0f});
    void clear_hd_pages() noexcept;
    bool hd_scene_active() const noexcept { return hd_scene_active_; }

    // 3Dfx Glide rendering options (P_8 bilinear filtering & RGB blend modes 6..11).
    // Uses the shared RGBA8 MRT target when either flag is enabled.
    void set_glide_state(const GlideRenderOptions& opts);
    GlideRenderOptions glide_state() const noexcept { return glide_state_; }

    void sync_dst_for_blend(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1);
    void draw_scene_batch(std::span<const IndexedVertex> verts, bool bind_snapshot);

    void begin_painter_batch(const PixelRect& vp, std::size_t reserve_tris = 0);
    void submit_painter_tri(const IndexedVertex& v0, const IndexedVertex& v1,
                            const IndexedVertex& v2, u32 group_id = 0);
    void end_painter_batch();

    void run_seam_seal_pass(std::span<const PixelRect> viewports);

    void init_overlay_slot(IndexedOverlaySlot& slot);
    void delete_overlay_slot(IndexedOverlaySlot& slot);
    void upload_overlay_slot(IndexedOverlaySlot& slot, std::span<const u8> pixels, i32 tex_w,
                             i32 tex_h);
    void draw_overlay_slot(const PixelRect& dst, const IndexedOverlaySlot& slot, i32 lut_row = 3);
    void draw_overlay_quad_transformed(const PixelRect& clip_rect, const IndexedOverlaySlot& slot,
                                       const std::array<f32, 8>& screen_xy, i32 lut_row = 3);
    void draw_overlay_buffer(const PixelRect& dst, IndexedOverlaySlot& slot,
                             std::span<const u8> pixels, i32 tex_w, i32 tex_h, i32 lut_row = 3);

    // Draw premultiplied menu sprites in painter order. Keep the indexed
    // backdrop separate until resolve so the iris also shades the artwork.
    // After begin_frame, check preparation before skipping an indexed sprite.
    bool prepare_rgba_layers();
    void defer_rgba_layer(GLuint texture, const PixelRect& dst);
    void defer_rgba_quad(GLuint texture, const PixelRect& clip,
                         const std::array<f32, 8>& screen_xy);

    // For HD captions over bitmap menus, return the indexed texture with the wave
    // light level in the high bits of its coverage channel. Valid until the next draw.
    GLuint draw_wave_overlay(const PixelRect& canvas, f32 progress, bool retain_light = false);
    void resolve(const ResolveParams& params);

    void reset_counters() noexcept { counters_ = IndexedPipelineCounters{}; }
    const IndexedPipelineCounters& counters() const noexcept { return counters_; }
    i32 width() const noexcept { return idx_w_; }
    i32 height() const noexcept { return idx_h_; }
    i32 sheet_base_byte(i32 sheet_idx) const noexcept;
    bool has_sheet(i32 sheet_idx) const noexcept;
    const GlApi* gl() const noexcept { return gl_; }

  private:
    struct BlendRect {
        i32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        u32 group_id = 0;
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

    // Scene program (RG8UI idx_fbo_)
    GLuint scene_prog_ = 0;
    GLuint scene_vao_ = 0;
    GLuint scene_vbo_ = 0;
    GLint scene_u_sheets_ = -1;
    GLint scene_u_luts_ = -1;
    GLint scene_u_dst_idx_ = -1;
    GLint scene_u_total_layers_ = -1;

    // Enclosed-crack seam-seal program
    GLuint seam_prog_ = 0;
    GLuint seam_vao_ = 0;
    GLuint seam_vbo_ = 0;
    GLint seam_u_src_idx_ = -1;
    GLint seam_u_vp_bounds_ = -1;
    GLint seam_u_radius_ = -1;

    // Indexed 2D overlay program
    GLuint overlay_prog_ = 0;
    GLuint overlay_vao_ = 0;
    GLuint overlay_vbo_ = 0;
    GLint overlay_u_tex_ = -1;
    GLint overlay_u_luts_ = -1;
    GLint overlay_u_dst_idx_ = -1;
    GLint overlay_u_lut_row_ = -1;

    // Native-resolution menu artwork. Allocated only on first use.
    GLuint rgba_prog_ = 0;
    GLuint rgba_mark_prog_ = 0;
    GLuint rgba_fbo_ = 0;
    GLuint rgba_tex_ = 0;
    bool rgba_active_ = false;
    bool rgba_failed_ = false;

    // GPU wave transition program
    GLuint wave_prog_ = 0;
    GLuint wave_vao_ = 0;
    GLuint wave_vbo_ = 0;
    GLuint wave_tex_ = 0;
    GLint wave_u_grad_ = -1;
    GLint wave_u_luts_ = -1;
    GLint wave_u_dst_idx_ = -1;
    GLint wave_u_canvas_ = -1;
    GLint wave_u_progress_ = -1;
    GLint wave_u_retain_light_ = -1;

    // Final palette resolve program
    GLuint resolve_prog_ = 0;
    GLuint resolve_vao_ = 0;
    GLuint resolve_vbo_ = 0;
    GLint resolve_u_idx_tex_ = -1;
    GLint resolve_u_palette_ = -1;
    GLint resolve_u_src_size_ = -1;
    GLint resolve_u_canvas_gl_ = -1;
    GLint resolve_u_divider_x_ = -1;
    GLint resolve_u_filter_linear_ = -1;
    GLint resolve_u_overlay_ = -1;
    GLint resolve_u_rgba_ = -1;
    GLint resolve_u_has_rgba_ = -1;
    GLint resolve_u_hd_scene_ = -1;
    GLint resolve_u_use_hd_scene_ = -1;

    // Lazy Phase 6 RGBA8 MRT scene resources (allocated only when HD .TEX pages are active)
    GLuint hd_scene_prog_ = 0;
    GLint hd_scene_u_sheets_ = -1;
    GLint hd_scene_u_luts_ = -1;
    GLint hd_scene_u_dst_idx_ = -1;
    GLint hd_scene_u_palette_ = -1;
    GLint hd_scene_u_dst_rgba_ = -1;
    GLint hd_scene_u_lut_blend_ = -1;
    GLint hd_scene_u_hd_page_ = -1;
    GLint hd_scene_u_total_layers_ = -1;
    GLint hd_scene_u_has_hd_page_ = -1;
    GLint hd_scene_u_hd_layer_ = -1;
    GLint hd_scene_u_hd_has_alpha_ = -1;
    GLint hd_scene_u_env_scale_ = -1;
    GLint hd_scene_u_env_bias_ = -1;
    GLint hd_scene_u_glide_bilinear_ = -1;

    GLuint hd_seam_prog_ = 0;
    GLint hd_seam_u_src_idx_ = -1;
    GLint hd_seam_u_src_rgba_ = -1;
    GLint hd_seam_u_vp_bounds_ = -1;
    GLint hd_seam_u_radius_ = -1;

    GLuint hd_overlay_prog_ = 0;
    GLint hd_overlay_u_tex_ = -1;
    GLint hd_overlay_u_luts_ = -1;
    GLint hd_overlay_u_dst_idx_ = -1;
    GLint hd_overlay_u_dst_rgba_ = -1;
    GLint hd_overlay_u_lut_blend_ = -1;
    GLint hd_overlay_u_lut_row_ = -1;

    GLuint hd_wave_prog_ = 0;
    GLint hd_wave_u_grad_ = -1;
    GLint hd_wave_u_luts_ = -1;
    GLint hd_wave_u_dst_idx_ = -1;
    GLint hd_wave_u_dst_rgba_ = -1;
    GLint hd_wave_u_lut_blend_ = -1;
    GLint hd_wave_u_canvas_ = -1;
    GLint hd_wave_u_progress_ = -1;
    GLint hd_wave_u_retain_light_ = -1;

    GLuint hd_promote_prog_ = 0;
    GLint hd_promote_u_idx_ = -1;
    GLint hd_promote_u_palette_ = -1;

    GLuint hd_scene_fbo_ = 0;
    GLuint hd_scene_tex_ = 0;
    GLuint hd_snap_fbo_ = 0;
    GLuint hd_snap_tex_ = 0;
    GLuint lut_blend_tex_ = 0;
    bool hd_scene_active_ = false;
    bool hd_failed_ = false;
    GlideRenderOptions glide_state_{};
    bool idx_touched_this_frame_ = false;
    bool lut_blend_dirty_ = true;
    std::vector<HdPageBinding> hd_pages_;
    std::array<f32, 3> env_scale_{1.0f, 1.0f, 1.0f};
    std::array<f32, 3> env_bias_{0.0f, 0.0f, 0.0f};
    std::array<std::vector<u8>, 4> lut_raw_bytes_;
    std::array<f32, 256 * 4 * 4> lut_blend_rgba_{};
    HdPageBinding opaque_hd_{};
    i32 opaque_hd_layer_ = -1;
    HdPageBinding blend_hd_{};
    i32 blend_hd_layer_ = -1;

    // Paired RG8UI framebuffers
    GLuint idx_fbo_ = 0;
    GLuint idx_tex_ = 0;
    GLuint snap_fbo_ = 0;
    GLuint snap_tex_ = 0;
    i32 idx_w_ = 0;
    i32 idx_h_ = 0;

    // Texture / LUT / palette caches
    GLuint sheets_tex_ = 0;
    i32 total_layers_ = 0;
    std::vector<SheetCacheEntry> sheet_cache_;
    std::vector<i32> sheet_base_bytes_;
    std::vector<u8> sheet_staging_;

    GLuint palette_tex_ = 0;
    bool palette_valid_ = false;
    hal::Palette256 cached_palette_{};
    std::array<u8, 256 * 4> palette_rgba_{};

    GLuint luts_tex_ = 0;
    std::array<RawLutCacheEntry, 4> lut_cache_{};
    std::vector<u8> lut_identity_;

    // Painter's-order AABB blend batcher state
    std::vector<IndexedVertex> opaque_verts_;
    std::vector<IndexedVertex> blend_verts_;
    std::vector<BlendRect> blend_rects_;
    i32 batch_vp_gl_x0_ = 0;
    i32 batch_vp_gl_y0_ = 0;
    i32 batch_vp_gl_x1_ = 0;
    i32 batch_vp_gl_y1_ = 0;
    f32 batch_f_vp_w_ = 1.0f;
    f32 batch_f_vp_h_ = 1.0f;
    i32 dirty_x0_ = 0;
    i32 dirty_y0_ = 0;
    i32 dirty_x1_ = 0;
    i32 dirty_y1_ = 0;

    IndexedPipelineCounters counters_{};

    bool ensure_fbos(i32 w, i32 h);
    bool ensure_hd_resources();
    void bind_active_scene_fbo();
    void sync_lut_blend_texture();
    void promote_indexed_to_hd_scene();
    void draw_scene_batch_internal(std::span<const IndexedVertex> verts, bool bind_snapshot,
                                   const HdPageBinding& hd, i32 hd_layer);
    void bind_overlay_quad(const PixelRect& clip, const std::array<f32, 8>& screen_xy);
    GLuint dst_read_tex() const noexcept;
    GLuint dst_rgba_read_tex() const noexcept;
    void snapshot_rect(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1);
    void flush_opaque();
    void flush_blend();
};

} // namespace rd::ui

#endif // RD_UI_GL_INDEXED_PIPELINE_HPP
