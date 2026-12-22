#ifndef RD_CORE_GFX_RENDERER_2D_HPP
#define RD_CORE_GFX_RENDERER_2D_HPP

#include <array>
#include <span>
#include <rd/core/gfx/resource_queue.h>
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/core/types.hpp>

namespace rd::gfx {

struct Point2i {
    i32 x = 0;
    i32 y = 0;
};

struct SpriteTransform {
    f32 scale = 1.0f;
    f32 angle_radians = 0.0f;
};

struct SpriteCoefficients {
    i32 cosine_0 = 0;
    i32 sine_1 = 0;
    i32 sine_2 = 0;
    i32 cosine_3 = 0;
};

struct SpriteState {
    i32 width = 0;
    i32 height = 0;
    u32 option = 0;
    i32 clip_left = 0;
    i32 clip_top = 0;
    i32 clip_right = 0;
    i32 clip_bottom = 0;
    i32 stride = 0;
    i32 format = 3;
    u8* pixels = nullptr;
};

struct TexturedTrianglePacket {
    i32 x0 = 0;
    i32 y0 = 0;
    i32 x1 = 0;
    i32 y1 = 0;
    i32 x2 = 0;
    i32 y2 = 0;
    u32 u0 = 0;
    u32 v0 = 0;
    u32 u1 = 0;
    u32 v1 = 0;
    u32 u2 = 0;
    u32 v2 = 0;
    const u8* texture_page = nullptr; // 256x256 (65,536-byte) page
    const u8* lookup_table = nullptr; // 256x256 (65,536-byte) LUT (optional for opaque)
};

struct TriangleSpanEdgeRecord {
    u32 texture_v = 0;
    u32 texture_u = 0;
    i32 x = 0;
};

struct TriangleEdgePacket {
    i32 x0 = 0;
    i32 y0 = 0;
    i32 x1 = 0;
    i32 y1 = 0;
    u32 texture_u0 = 0;
    u32 texture_v0 = 0;
    u32 texture_u1 = 0;
    u32 texture_v1 = 0;
};

struct TriangleEdgeBuffer {
    static constexpr std::size_t kMaxRows = 700;
    i32 start_y = 0;
    i32 count = 0;
    std::array<TriangleSpanEdgeRecord, kMaxRows> records{};
};

// 64-bit-clean port of decomp/src/renderer.c and decomp/src/graphics_sprite.c.
class Renderer2D {
public:
    i32 configure(u8* pixels, i32 stride, i32 width, i32 height, u32 option) noexcept;
    i32 set_clip(i32 left, i32 top, i32 right, i32 bottom) noexcept;
    i32 get_state(SpriteState& out) const noexcept;
    i32 set_state(const SpriteState& in) noexcept;

    void set_render_lookup(const u8* lookup_64k) noexcept { render_lookup_ = lookup_64k; }
    const u8* render_lookup() const noexcept { return render_lookup_; }

    i32 set_view_distance(i32 dist) noexcept {
        view_distance_ = dist;
        return 1;
    }
    i32 view_distance() const noexcept { return view_distance_; }

    i32 draw_sprite(const SpriteAtlas& atlas, SpriteHandleId handle,
                    Point2i pos_fixed, const SpriteTransform* transform = nullptr) noexcept;

    int draw_list(std::span<const RdDrawGroup> groups) noexcept;
    void rasterize_textured_triangle(const TexturedTrianglePacket& packet) noexcept;
    void rasterize_clipped_triangle(const TexturedTrianglePacket& packet) noexcept;
    void rasterize_opaque_triangle(const TexturedTrianglePacket& packet) noexcept;
    void rasterize_opaque_clipped_triangle(const TexturedTrianglePacket& packet) noexcept;

private:
    struct ViewportState {
        i32 clip_top_fixed = 0;
        i32 clip_bottom_integer = 0;
        i32 clip_top_integer = 0;
        i32 clip_right_integer = 0;
        i32 clip_left_integer = 0;
        i32 clip_bottom_fixed = 0;
        i32 row_stride = 0;
        i32 clip_left_fixed = 0;
        i32 clip_right_fixed = 0;
    };

    struct TriangleVertices {
        i32 x0 = 0, y0 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        u32 u0 = 0, v0 = 0, u1 = 0, v1 = 0, u2 = 0, v2 = 0;
    };

    struct EdgeStepState {
        u32 initial_u = 0;
        u32 initial_v = 0;
        u32 u_step = 0;
        u32 v_step = 0;
        std::size_t advanced_corrected_index = 0;
        u32 initial_x = 0;
        u32 x_step = 0;
    };

    struct EdgeSplitState {
        u32 active = 0;
        i32 saved_x1 = 0;
        i32 saved_y1 = 0;
        u32 saved_u1 = 0;
        u32 saved_v1 = 0;
    };

    struct EdgeEmission {
        u32 texture_v = 0;
        u32 texture_u = 0;
        u32 x = 0;
        TriangleEdgeBuffer* output = nullptr;
        std::size_t index = 0;
        u32 count = 0;
    };

    struct SpanState {
        u8 byte_step = 0;
        u32 packed_step = 0;
        const u8* texture_page = nullptr;
        const u8* lookup_table = nullptr;
        u8 left_sample = 0;
    };

    struct SpritePrepared {
        i32 origin_x = 0;
        i32 origin_y = 0;
        u32 u0 = 0;
        u32 v0 = 0;
        u32 u1 = 0;
        u32 v1 = 0;
        const u8* texture_page = nullptr;
        const u8* lookup_table = nullptr;
    };

    void compute_triangle_gradients() noexcept;
    void clamp_edge_right(TriangleEdgePacket& edge) noexcept;
    void init_edge_steps(const TriangleEdgePacket& edge) noexcept;
    void clip_and_split_edge(TriangleEdgePacket& edge) noexcept;
    void emit_raw_edge(EdgeEmission& emission) const noexcept;
    void emit_corrected_edge(EdgeEmission& emission) const noexcept;
    void build_raw_edge(const TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept;
    void build_corrected_edge(const TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept;
    void build_clipped_raw_edge(TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept;
    void build_clipped_corrected_edge(TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept;

    void set_span_state(SpanState& span, u32 grad_v, u32 grad_u,
                        const u8* texture_page, const u8* lookup_table) const noexcept;
    void draw_composited_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                              u32 integer_u, const TriangleSpanEdgeRecord& left) noexcept;
    void draw_composited_clipped_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                      u32 integer_u) const noexcept;
    void draw_opaque_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                          u32 integer_u, const TriangleSpanEdgeRecord& left) noexcept;
    void draw_opaque_clipped_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                  u32 integer_u) const noexcept;

    void rasterize_sprite_untransformed(const SpritePrepared& prepared, Point2i pos) noexcept;
    void rasterize_sprite_transformed(const SpritePrepared& prepared, Point2i pos,
                                      const SpriteCoefficients& coeff) noexcept;
    void sort_and_compute_bounds(const TexturedTrianglePacket& packet,
                                 i32& min_x, i32& max_x) noexcept;
    void rasterize_composited_core(const TexturedTrianglePacket& packet, bool clipped) noexcept;
    void rasterize_opaque_core(const TexturedTrianglePacket& packet, bool clipped) noexcept;

    u8* framebuffer_ = nullptr;
    i32 sprite_stride_ = 0;
    i32 sprite_width_ = 0;
    i32 sprite_height_ = 0;
    u32 sprite_option_ = 0;
    i32 sprite_clip_left_ = 0;
    i32 sprite_clip_top_ = 0;
    i32 sprite_clip_right_ = 0;
    i32 sprite_clip_bottom_ = 0;
    ViewportState viewport_{};
    const u8* render_lookup_ = nullptr;
    i32 view_distance_ = 0;

    TriangleVertices verts_{};
    i32 grad_u_ = 0;
    i32 grad_v_ = 0;
    std::array<u32, 8> edge_u_corr_{};
    std::array<u32, 8> edge_v_corr_{};
    EdgeStepState edge_steps_{};
    EdgeSplitState edge_split_{};
    std::size_t raw_advanced_index_ = 0;

    SpanState span_b_{};
    SpanState span_a_{};
    std::array<TriangleEdgeBuffer, 3> workspace_b_{};
    std::array<TriangleEdgeBuffer, 3> workspace_a_{};
};

} // namespace rd::gfx

#endif // RD_CORE_GFX_RENDERER_2D_HPP
