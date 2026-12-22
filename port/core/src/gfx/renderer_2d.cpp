#include <cmath>
#include <cstdint>
#include <limits>
#include <rd/core/gfx/renderer_2d.hpp>

namespace rd::gfx {

namespace {

inline u32 sar32(u32 value, u32 shift) noexcept {
    return (value >> shift) | ((0u - (value >> 31)) << (32u - shift));
}

inline u32 mul_shift16(i32 a, i32 b) noexcept {
    const u64 prod = static_cast<u64>(static_cast<i64>(a) * static_cast<i64>(b));
    return static_cast<u32>(prod >> 16);
}

inline u32 mul_high32(i32 a, i32 b) noexcept {
    const u64 prod = static_cast<u64>(static_cast<i64>(a) * static_cast<i64>(b));
    return static_cast<u32>(prod >> 32);
}

// Guarded replacement for GFX_EDGE_IDIV_WORDS (no intentional fault traps).
inline u32 edge_idiv_words(u32 high, u32 low, u32 denom_word) noexcept {
    const i32 denom = static_cast<i32>(denom_word);
    if (denom == 0) {
        return 0u;
    }
    const i64 num = static_cast<i64>((static_cast<u64>(high) << 32) | static_cast<u64>(low));
    if (num == std::numeric_limits<i64>::min() && denom == -1) {
        return 0u;
    }
    const i64 q = num / static_cast<i64>(denom);
    if (q < std::numeric_limits<i32>::min() || q > std::numeric_limits<i32>::max()) {
        return 0u;
    }
    return static_cast<u32>(static_cast<i32>(q));
}

// Guarded replacement for GFX_EDGE_UDIV_WORDS (no intentional fault traps).
inline u32 edge_udiv_words(u32 high, u32 low, u32 denom) noexcept {
    if (denom == 0u || high >= denom) {
        return 0u;
    }
    const u64 num = (static_cast<u64>(high) << 32) | static_cast<u64>(low);
    return static_cast<u32>(num / static_cast<u64>(denom));
}

inline i32 compute_edge_slope(i32 x0, i32 y0, i32 x1, i32 y1) noexcept {
    if (y0 == y1) {
        return (x1 < x0) ? static_cast<i32>(0x80010000u) : 0x7FFF0000;
    }
    const i32 num = static_cast<i32>((static_cast<u32>(x0) - static_cast<u32>(x1)) << 8);
    const i32 denom = static_cast<i32>(static_cast<u32>(y0) - static_cast<u32>(y1));
    if (denom == 0 || (num == std::numeric_limits<i32>::min() && denom == -1)) {
        return 0;
    }
    return num / denom;
}

inline u16 advance_span_uv(u32& packed_uv, u32 packed_step, u16 uv_offset, u8 byte_step) noexcept {
    const u32 previous = packed_uv;
    packed_uv += packed_step;
    const u32 carry = (packed_uv < previous) ? 1u : 0u;
    const u32 u = (static_cast<u32>(uv_offset & 0xFFu) + static_cast<u32>(byte_step) + carry) & 0xFFu;
    return static_cast<u16>((packed_uv & 0xFF00u) | u);
}

inline u8 sample_lut(const u8* lookup_table, u8 texel, u8 bg) noexcept {
    return (lookup_table != nullptr)
        ? lookup_table[(static_cast<std::size_t>(texel) << 8) | bg]
        : texel;
}

} // namespace

i32 Renderer2D::configure(u8* pixels, i32 stride, i32 width, i32 height, u32 option) noexcept {
    framebuffer_ = pixels;
    sprite_stride_ = stride;
    sprite_width_ = width;
    sprite_height_ = height;
    sprite_option_ = option;

    const i32 right_fixed = static_cast<i32>(static_cast<u32>(width) << 8);
    const i32 bottom_fixed = static_cast<i32>(static_cast<u32>(height) << 8);

    sprite_clip_left_ = 0;
    sprite_clip_top_ = 0;
    sprite_clip_right_ = width;
    sprite_clip_bottom_ = height;

    viewport_.clip_left_integer = 0;
    viewport_.clip_top_integer = 0;
    viewport_.clip_right_integer = width;
    viewport_.clip_bottom_integer = height;
    viewport_.clip_left_fixed = 0;
    viewport_.clip_top_fixed = 0;
    viewport_.clip_right_fixed = right_fixed;
    viewport_.clip_bottom_fixed = bottom_fixed;
    viewport_.row_stride = stride;
    return 1;
}

i32 Renderer2D::set_clip(i32 left, i32 top, i32 right, i32 bottom) noexcept {
    if (left < 0 || top < 0 || right <= left || bottom <= top) {
        return 0;
    }
    if (right > sprite_width_ || bottom > sprite_height_) {
        return 0;
    }

    sprite_clip_left_ = left;
    sprite_clip_top_ = top;
    sprite_clip_right_ = right;
    sprite_clip_bottom_ = bottom;

    viewport_.clip_left_integer = left;
    viewport_.clip_top_integer = top;
    viewport_.clip_right_integer = right;
    viewport_.clip_bottom_integer = bottom;
    viewport_.clip_left_fixed = static_cast<i32>(static_cast<u32>(left) << 8);
    viewport_.clip_top_fixed = static_cast<i32>(static_cast<u32>(top) << 8);
    viewport_.clip_right_fixed = static_cast<i32>(static_cast<u32>(right) << 8);
    viewport_.clip_bottom_fixed = static_cast<i32>(static_cast<u32>(bottom) << 8);
    return 1;
}

i32 Renderer2D::get_state(SpriteState& out) const noexcept {
    out.width = sprite_width_;
    out.height = sprite_height_;
    out.option = sprite_option_;
    out.format = 3;
    out.stride = sprite_stride_;
    out.pixels = framebuffer_;
    out.clip_left = sprite_clip_left_;
    out.clip_top = sprite_clip_top_;
    out.clip_right = sprite_clip_right_;
    out.clip_bottom = sprite_clip_bottom_;
    return 1;
}

i32 Renderer2D::set_state(const SpriteState& in) noexcept {
    configure(in.pixels, in.stride, in.width, in.height, in.option);
    set_clip(in.clip_left, in.clip_top, in.clip_right, in.clip_bottom);
    return 1;
}

void Renderer2D::compute_triangle_gradients() noexcept {
    const u32 h01 = static_cast<u32>(verts_.y1) - static_cast<u32>(verts_.y0);
    const u32 orig_h02 = static_cast<u32>(verts_.y2) - static_cast<u32>(verts_.y0);
    const u32 h02 = (orig_h02 == 0u) ? 1u : orig_h02;

    u32 ratio = 0u;
    if (orig_h02 == h01) {
        ratio = 0x7FFFFFFFu;
    } else {
        ratio = edge_udiv_words(h01, 0u, h02) >> 1;
    }

    const u32 dx01 = static_cast<u32>(verts_.x1) - static_cast<u32>(verts_.x0);
    const u32 interp_x = mul_high32(static_cast<i32>((static_cast<u32>(verts_.x2) - static_cast<u32>(verts_.x0)) << 1),
                                    static_cast<i32>(ratio));
    const u32 interp_u = mul_high32(static_cast<i32>((verts_.u2 - verts_.u0) << 1), static_cast<i32>(ratio));
    const u32 interp_v = mul_high32(static_cast<i32>((verts_.v2 - verts_.v0) << 1), static_cast<i32>(ratio));

    u32 denom = interp_x - dx01;
    if (static_cast<i32>(denom) >= -2 && static_cast<i32>(denom) <= 2) {
        denom = ((static_cast<u32>(static_cast<i32>(denom) >> 2)) | 1u) << 2;
    }

    const u32 num_u = (interp_u - verts_.u1) + verts_.u0;
    grad_u_ = static_cast<i32>(edge_idiv_words(sar32(num_u, 16), num_u << 16, denom));
    u32 step = sar32(0u - static_cast<u32>(grad_u_), 3);
    u32 acc = 0u;
    for (std::size_t i = 0; i < 8; ++i) {
        edge_u_corr_[i] = acc;
        acc += step;
    }

    const u32 num_v = (interp_v - verts_.v1) + verts_.v0;
    grad_v_ = static_cast<i32>(edge_idiv_words(sar32(num_v, 16), num_v << 16, denom));
    step = sar32(0u - static_cast<u32>(grad_v_), 3);
    acc = 0u;
    for (std::size_t i = 0; i < 8; ++i) {
        edge_v_corr_[i] = acc;
        acc += step;
    }
}

void Renderer2D::clamp_edge_right(TriangleEdgePacket& edge) noexcept {
    if (viewport_.clip_right_fixed < edge.x1) {
        const i32 dist = static_cast<i32>(static_cast<u32>(edge.x1) - static_cast<u32>(viewport_.clip_right_fixed));
        edge.texture_u1 -= mul_shift16(dist, grad_u_);
        edge.texture_v1 -= mul_shift16(dist, grad_v_);
        edge.x1 = viewport_.clip_right_fixed;
    }
}

void Renderer2D::init_edge_steps(const TriangleEdgePacket& edge) noexcept {
    u32 denom = static_cast<u32>(edge.y1) - static_cast<u32>(edge.y0);
    if (denom <= 64u) {
        const u32 dx = static_cast<u32>(edge.x1) - static_cast<u32>(edge.x0);
        const u32 mag = (static_cast<i32>(dx) > 0) ? dx : (0u - dx);
        if (mag <= 65536u) {
            denom = 65u;
        } else if (denom <= 3u) {
            denom = 3u;
        }
    }

    const u32 dv = edge.texture_v1 - edge.texture_v0;
    edge_steps_.v_step = edge_idiv_words(sar32(dv, 31), dv << 16, denom);

    const u32 du = edge.texture_u1 - edge.texture_u0;
    edge_steps_.u_step = edge_idiv_words(sar32(du, 31), du << 16, denom);

    const u32 dx = static_cast<u32>(edge.x1) - static_cast<u32>(edge.x0);
    edge_steps_.x_step = edge_idiv_words(sar32(dx, 16), dx << 16, denom);

    const u32 frac = 256u - (static_cast<u32>(edge.y0) & 255u);
    edge_steps_.initial_u = (edge.texture_u0 << 8) + sar32(frac * edge_steps_.u_step, 8);
    edge_steps_.initial_v = (edge.texture_v0 << 8) + sar32(frac * edge_steps_.v_step, 8);
    edge_steps_.initial_x = (static_cast<u32>(edge.x0) << 8) + frac * sar32(edge_steps_.x_step, 8);
}

void Renderer2D::clip_and_split_edge(TriangleEdgePacket& edge) noexcept {
    auto interp_add = [](u32 dst, u32 end_v, u32 start_v, u32 ratio) -> u32 {
        return dst + mul_high32(static_cast<i32>((end_v - start_v) << 1), static_cast<i32>(ratio));
    };
    auto interp_sub = [](u32 dst, u32 end_v, u32 start_v, u32 ratio) -> u32 {
        return dst - mul_high32(static_cast<i32>((end_v - start_v) << 1), static_cast<i32>(ratio));
    };

    if (viewport_.clip_top_fixed > edge.y0) {
        const u32 denom = static_cast<u32>(edge.y1) - static_cast<u32>(edge.y0);
        const u32 dist = static_cast<u32>(viewport_.clip_top_fixed) - static_cast<u32>(edge.y0);
        const u32 ratio = edge_udiv_words(dist, 0u, denom) >> 1;
        edge.texture_v0 = interp_add(edge.texture_v0, edge.texture_v1, edge.texture_v0, ratio);
        edge.texture_u0 = interp_add(edge.texture_u0, edge.texture_u1, edge.texture_u0, ratio);
        edge.x0 = static_cast<i32>(interp_add(static_cast<u32>(edge.x0), static_cast<u32>(edge.x1), static_cast<u32>(edge.x0), ratio));
        edge.y0 = viewport_.clip_top_fixed;
    }

    if (viewport_.clip_bottom_fixed < edge.y1) {
        const u32 denom = static_cast<u32>(edge.y1) - static_cast<u32>(edge.y0);
        const u32 dist = static_cast<u32>(edge.y1) - static_cast<u32>(viewport_.clip_bottom_fixed);
        const u32 ratio = edge_udiv_words(dist, 0u, denom) >> 1;
        edge.texture_v1 = interp_sub(edge.texture_v1, edge.texture_v1, edge.texture_v0, ratio);
        edge.texture_u1 = interp_sub(edge.texture_u1, edge.texture_u1, edge.texture_u0, ratio);
        edge.x1 = static_cast<i32>(interp_sub(static_cast<u32>(edge.x1), static_cast<u32>(edge.x1), static_cast<u32>(edge.x0), ratio));
        edge.y1 = viewport_.clip_bottom_fixed;
    }

    edge_split_.active = 0u;
    if (viewport_.clip_right_fixed < edge.x0) {
        if (viewport_.clip_right_fixed <= edge.x1) {
            const i32 dist = static_cast<i32>(static_cast<u32>(edge.x1) - static_cast<u32>(viewport_.clip_right_fixed));
            edge.texture_u1 -= mul_shift16(dist, grad_u_);
            edge.texture_v1 -= mul_shift16(dist, grad_v_);
            edge.x1 = viewport_.clip_right_fixed;
        } else {
            edge_split_.active = 1u;
            edge_split_.saved_x1 = edge.x1;
            edge_split_.saved_y1 = edge.y1;
            edge_split_.saved_u1 = edge.texture_u1;
            edge_split_.saved_v1 = edge.texture_v1;
            const u32 denom = static_cast<u32>(edge.x0) - static_cast<u32>(edge.x1);
            const u32 dist = static_cast<u32>(viewport_.clip_right_fixed) - static_cast<u32>(edge.x1);
            const u32 ratio = edge_udiv_words(dist, 0u, denom) >> 1;
            edge.texture_u1 = interp_sub(edge.texture_u1, edge.texture_u1, edge.texture_u0, ratio);
            edge.texture_v1 = interp_sub(edge.texture_v1, edge.texture_v1, edge.texture_v0, ratio);
            edge.y1 = static_cast<i32>(interp_sub(static_cast<u32>(edge.y1), static_cast<u32>(edge.y1), static_cast<u32>(edge.y0), ratio));
            edge.x1 = viewport_.clip_right_fixed;
        }
        const i32 dist = static_cast<i32>(static_cast<u32>(edge.x0) - static_cast<u32>(viewport_.clip_right_fixed));
        edge.texture_u0 -= mul_shift16(dist, grad_u_);
        edge.texture_v0 -= mul_shift16(dist, grad_v_);
        edge.x0 = viewport_.clip_right_fixed;
    }

    if (viewport_.clip_right_fixed < edge.x1) {
        edge_split_.active = 1u;
        edge_split_.saved_x1 = edge.x1;
        edge_split_.saved_y1 = edge.y1;
        edge_split_.saved_u1 = edge.texture_u1;
        edge_split_.saved_v1 = edge.texture_v1;
        const u32 dist = static_cast<u32>(edge.x1) - static_cast<u32>(viewport_.clip_right_fixed);
        const u32 denom = static_cast<u32>(edge.x1) - static_cast<u32>(edge.x0);
        const u32 ratio = ((dist == denom) ? 0xFFFFFFFFu : edge_udiv_words(dist, 0u, denom)) >> 1;
        edge.texture_u1 = interp_sub(edge.texture_u1, edge.texture_u1, edge.texture_u0, ratio);
        edge.texture_v1 = interp_sub(edge.texture_v1, edge.texture_v1, edge.texture_v0, ratio);
        edge.y1 = static_cast<i32>(interp_sub(static_cast<u32>(edge.y1), static_cast<u32>(edge.y1), static_cast<u32>(edge.y0), ratio));
        edge.x1 = viewport_.clip_right_fixed;
    }
}

void Renderer2D::emit_raw_edge(EdgeEmission& e) const noexcept {
    u32 u = e.texture_u;
    u32 v = e.texture_v;
    u32 x = e.x;
    u32 count = e.count;
    std::size_t idx = e.index;
    u32 prev_count = 0;

    do {
        if (idx < TriangleEdgeBuffer::kMaxRows) {
            e.output->records[idx].texture_u = sar32(u, 16);
            e.output->records[idx].texture_v = sar32(v, 16);
            e.output->records[idx].x = static_cast<i32>(sar32(x, 16));
        }
        u += edge_steps_.u_step;
        v += edge_steps_.v_step;
        x += edge_steps_.x_step;
        ++idx;
        prev_count = count;
        count = (count & 0xFFFF0000u) | ((count - 1u) & 0xFFFFu);
    } while (static_cast<i16>(prev_count) > 1);

    e.texture_u = u;
    e.texture_v = v;
    e.x = x;
    e.index = idx;
    e.count = count;
}

void Renderer2D::emit_corrected_edge(EdgeEmission& e) const noexcept {
    u32 u = e.texture_u;
    u32 v = e.texture_v;
    u32 x = e.x;
    u32 count = e.count;
    std::size_t idx = e.index;
    u32 prev_count = 0;

    do {
        const std::size_t bucket = (x >> 13) & 7u;
        if (idx < TriangleEdgeBuffer::kMaxRows) {
            e.output->records[idx].texture_u = sar32(edge_u_corr_[bucket] + u, 8);
            e.output->records[idx].texture_v = sar32(edge_v_corr_[bucket] + v, 8);
            e.output->records[idx].x = static_cast<i32>(sar32(x, 16));
        }
        u += edge_steps_.u_step;
        v += edge_steps_.v_step;
        x += edge_steps_.x_step;
        ++idx;
        prev_count = count;
        --count;
    } while (static_cast<i32>(prev_count) > 1);

    e.texture_u = u;
    e.texture_v = v;
    e.x = x;
    e.index = idx;
    e.count = count;
}

void Renderer2D::build_raw_edge(const TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept {
    const u32 sy = sar32(static_cast<u32>(edge.y0), 8);
    const u32 ey = sar32(static_cast<u32>(edge.y1), 8);
    out.start_y = static_cast<i32>(sy);
    const i32 count = static_cast<i32>(ey - sy);
    out.count = count;
    if (count <= 0) {
        return;
    }
    init_edge_steps(edge);
    EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, 0, static_cast<u32>(count)};
    emit_raw_edge(em);
}

void Renderer2D::build_corrected_edge(const TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept {
    const u32 sy = sar32(static_cast<u32>(edge.y0), 8);
    const u32 ey = sar32(static_cast<u32>(edge.y1), 8);
    out.start_y = static_cast<i32>(sy);
    const i32 count = static_cast<i32>(ey - sy);
    out.count = count;
    if (count <= 0) {
        return;
    }
    init_edge_steps(edge);
    EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, 0, static_cast<u32>(count)};
    emit_corrected_edge(em);
}

void Renderer2D::build_clipped_raw_edge(TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept {
    if (viewport_.clip_top_fixed >= edge.y1) {
        out.count = 0;
        out.start_y = viewport_.clip_top_integer;
        return;
    }
    if (viewport_.clip_bottom_fixed <= edge.y0) {
        out.count = 0;
        out.start_y = viewport_.clip_bottom_integer;
        return;
    }
    clip_and_split_edge(edge);
    raw_advanced_index_ = 0;
    const u32 sy = sar32(static_cast<u32>(edge.y0), 8);
    const u32 ey = sar32(static_cast<u32>(edge.y1), 8);
    out.start_y = static_cast<i32>(sy);
    const i32 count = static_cast<i32>(ey - sy);
    out.count = count;
    if (count > 0) {
        init_edge_steps(edge);
        EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, 0, static_cast<u32>(count)};
        emit_raw_edge(em);
        raw_advanced_index_ = em.index;
    }
    if (edge_split_.active != 1u) {
        return;
    }
    edge.x0 = edge.x1;
    edge.y0 = edge.y1;
    edge.texture_u0 = edge.texture_u1;
    edge.texture_v0 = edge.texture_v1;
    edge.x1 = edge_split_.saved_x1;
    edge.y1 = edge_split_.saved_y1;
    edge.texture_u1 = edge_split_.saved_u1;
    edge.texture_v1 = edge_split_.saved_v1;
    clamp_edge_right(edge);
    const i32 cont = static_cast<i32>(sar32(static_cast<u32>(edge.y1), 8) - sar32(static_cast<u32>(edge.y0), 8));
    if (cont > 0) {
        out.count += cont;
        init_edge_steps(edge);
        EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, raw_advanced_index_, static_cast<u32>(cont)};
        emit_raw_edge(em);
    }
}

void Renderer2D::build_clipped_corrected_edge(TriangleEdgePacket& edge, TriangleEdgeBuffer& out) noexcept {
    if (viewport_.clip_top_fixed >= edge.y1) {
        out.count = 0;
        out.start_y = viewport_.clip_top_integer;
        return;
    }
    if (viewport_.clip_bottom_fixed <= edge.y0) {
        out.count = 0;
        out.start_y = viewport_.clip_bottom_integer;
        return;
    }
    clip_and_split_edge(edge);
    edge_steps_.advanced_corrected_index = 0;
    const u32 sy = sar32(static_cast<u32>(edge.y0), 8);
    const u32 ey = sar32(static_cast<u32>(edge.y1), 8);
    out.start_y = static_cast<i32>(sy);
    const i32 count = static_cast<i32>(ey - sy);
    out.count = count;
    if (count > 0) {
        init_edge_steps(edge);
        EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, 0, static_cast<u32>(count)};
        emit_corrected_edge(em);
        edge_steps_.advanced_corrected_index = em.index;
    }
    if (edge_split_.active != 1u) {
        return;
    }
    edge.x0 = edge.x1;
    edge.y0 = edge.y1;
    edge.texture_u0 = edge.texture_u1;
    edge.texture_v0 = edge.texture_v1;
    edge.x1 = edge_split_.saved_x1;
    edge.y1 = edge_split_.saved_y1;
    edge.texture_u1 = edge_split_.saved_u1;
    edge.texture_v1 = edge_split_.saved_v1;
    clamp_edge_right(edge);
    const i32 cont = static_cast<i32>(sar32(static_cast<u32>(edge.y1), 8) - sar32(static_cast<u32>(edge.y0), 8));
    if (cont > 0) {
        out.count += cont;
        init_edge_steps(edge);
        EdgeEmission em{edge_steps_.initial_v, edge_steps_.initial_u, edge_steps_.initial_x, &out, edge_steps_.advanced_corrected_index, static_cast<u32>(cont)};
        emit_corrected_edge(em);
    }
}

void Renderer2D::set_span_state(SpanState& span, u32 grad_v, u32 grad_u,
                                const u8* texture_page, const u8* lookup_table) const noexcept {
    const u32 bu = 0u - grad_u;
    const u32 bv = 0u - grad_v;
    span.lookup_table = lookup_table;
    span.texture_page = texture_page;
    span.byte_step = static_cast<u8>(bu >> 16);
    span.packed_step = (bu << 16) | ((bv >> 8) & 0xFFFFu);
}

void Renderer2D::draw_composited_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                      u32 integer_u, const TriangleSpanEdgeRecord& left) noexcept {
    if (framebuffer_ == nullptr || span_b_.texture_page == nullptr) {
        return;
    }
    if (row_y < viewport_.clip_top_integer || row_y >= viewport_.clip_bottom_integer) {
        return;
    }
    if (row_y < 0 || row_y >= sprite_height_) {
        return;
    }

    const u8 left_u = static_cast<u8>(left.texture_u & 0xFFu);
    const u8 left_v = static_cast<u8>(left.texture_v & 0xFFu);
    span_b_.left_sample = span_b_.texture_page[(static_cast<std::size_t>(left_v) << 8) | left_u];

    u16 uv_offset = static_cast<u16>(integer_u & 0xFFFFu);
    u8* row_ptr = framebuffer_ + static_cast<std::ptrdiff_t>(row_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride);

    i32 index = count - 1;
    while (index >= 0) {
        uv_offset = advance_span_uv(packed_uv, span_b_.packed_step, uv_offset, span_b_.byte_step);
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            const u8 texel = span_b_.texture_page[uv_offset];
            const u8 prev = row_ptr[px];
            row_ptr[px] = sample_lut(span_b_.lookup_table, texel, prev);
        }
        --index;
    }
    if (index + 1 >= 0) {
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            const u8 prev = row_ptr[px];
            row_ptr[px] = sample_lut(span_b_.lookup_table, span_b_.left_sample, prev);
        }
    }
}

void Renderer2D::draw_composited_clipped_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                              u32 integer_u) const noexcept {
    if (framebuffer_ == nullptr || span_b_.texture_page == nullptr) {
        return;
    }
    if (row_y < viewport_.clip_top_integer || row_y >= viewport_.clip_bottom_integer) {
        return;
    }
    if (row_y < 0 || row_y >= sprite_height_) {
        return;
    }

    u16 uv_offset = static_cast<u16>(integer_u & 0xFFFFu);
    u8* row_ptr = framebuffer_ + static_cast<std::ptrdiff_t>(row_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride);

    for (i32 index = count - 1; index >= 0; --index) {
        uv_offset = advance_span_uv(packed_uv, span_b_.packed_step, uv_offset, span_b_.byte_step);
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            const u8 texel = span_b_.texture_page[uv_offset];
            const u8 prev = row_ptr[px];
            row_ptr[px] = sample_lut(span_b_.lookup_table, texel, prev);
        }
    }
}

void Renderer2D::draw_opaque_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                  u32 integer_u, const TriangleSpanEdgeRecord& left) noexcept {
    if (framebuffer_ == nullptr || span_a_.texture_page == nullptr) {
        return;
    }
    if (row_y < viewport_.clip_top_integer || row_y >= viewport_.clip_bottom_integer) {
        return;
    }
    if (row_y < 0 || row_y >= sprite_height_) {
        return;
    }

    const u8 left_u = static_cast<u8>(left.texture_u & 0xFFu);
    const u8 left_v = static_cast<u8>(left.texture_v & 0xFFu);
    span_a_.left_sample = span_a_.texture_page[(static_cast<std::size_t>(left_v) << 8) | left_u];

    u16 uv_offset = static_cast<u16>(integer_u & 0xFFFFu);
    u8* row_ptr = framebuffer_ + static_cast<std::ptrdiff_t>(row_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride);

    i32 index = count - 1;
    while (index >= 0) {
        uv_offset = advance_span_uv(packed_uv, span_a_.packed_step, uv_offset, span_a_.byte_step);
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            row_ptr[px] = span_a_.texture_page[uv_offset];
        }
        --index;
    }
    if (index + 1 >= 0) {
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            row_ptr[px] = span_a_.left_sample;
        }
    }
}

void Renderer2D::draw_opaque_clipped_span(i32 row_y, i32 dest_x, i32 count, u32 packed_uv,
                                          u32 integer_u) const noexcept {
    if (framebuffer_ == nullptr || span_a_.texture_page == nullptr) {
        return;
    }
    if (row_y < viewport_.clip_top_integer || row_y >= viewport_.clip_bottom_integer) {
        return;
    }
    if (row_y < 0 || row_y >= sprite_height_) {
        return;
    }

    u16 uv_offset = static_cast<u16>(integer_u & 0xFFFFu);
    u8* row_ptr = framebuffer_ + static_cast<std::ptrdiff_t>(row_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride);

    for (i32 index = count - 1; index >= 0; --index) {
        uv_offset = advance_span_uv(packed_uv, span_a_.packed_step, uv_offset, span_a_.byte_step);
        const i32 px = dest_x + index;
        if (px >= viewport_.clip_left_integer && px < viewport_.clip_right_integer &&
            px >= 0 && px < sprite_width_) {
            row_ptr[px] = span_a_.texture_page[uv_offset];
        }
    }
}

void Renderer2D::sort_and_compute_bounds(const TexturedTrianglePacket& packet,
                                         i32& min_x, i32& max_x) noexcept {
    verts_.x0 = packet.x0;
    verts_.y0 = packet.y0;
    verts_.x1 = packet.x1;
    verts_.y1 = packet.y1;
    verts_.x2 = packet.x2;
    verts_.y2 = packet.y2;
    verts_.u0 = packet.u0;
    verts_.v0 = packet.v0;
    verts_.u1 = packet.u1;
    verts_.v1 = packet.v1;
    verts_.u2 = packet.u2;
    verts_.v2 = packet.v2;

    if (verts_.x0 > verts_.x1) {
        min_x = verts_.x1;
        max_x = verts_.x0;
    } else {
        min_x = verts_.x0;
        max_x = verts_.x1;
    }
    if (verts_.x2 > max_x) {
        max_x = verts_.x2;
    } else if (verts_.x2 < min_x) {
        min_x = verts_.x2;
    }

    auto swap_v = [](i32& xa, i32& ya, u32& ua, u32& va, i32& xb, i32& yb, u32& ub, u32& vb) {
        const i32 tx = xa; xa = xb; xb = tx;
        const i32 ty = ya; ya = yb; yb = ty;
        const u32 tu = ua; ua = ub; ub = tu;
        const u32 tv = va; va = vb; vb = tv;
    };

    if (verts_.y0 > verts_.y2) {
        swap_v(verts_.x0, verts_.y0, verts_.u0, verts_.v0, verts_.x2, verts_.y2, verts_.u2, verts_.v2);
    }
    if (verts_.y0 > verts_.y1) {
        swap_v(verts_.x0, verts_.y0, verts_.u0, verts_.v0, verts_.x1, verts_.y1, verts_.u1, verts_.v1);
    } else if (verts_.y2 < verts_.y1) {
        swap_v(verts_.x2, verts_.y2, verts_.u2, verts_.v2, verts_.x1, verts_.y1, verts_.u1, verts_.v1);
    }
}

void Renderer2D::rasterize_composited_core(const TexturedTrianglePacket& packet, bool clipped) noexcept {
    if (clipped) {
        if (verts_.y2 < viewport_.clip_top_fixed || verts_.y0 > viewport_.clip_bottom_fixed) {
            return;
        }
    }

    compute_triangle_gradients();
    set_span_state(span_b_, static_cast<u32>(grad_v_), static_cast<u32>(grad_u_),
                   packet.texture_page, packet.lookup_table);

    const i32 long_slope = clipped
        ? compute_edge_slope(verts_.x1, verts_.y1, verts_.x2, verts_.y2)
        : compute_edge_slope(verts_.x0, verts_.y0, verts_.x2, verts_.y2);
    const i32 short_slope = compute_edge_slope(verts_.x0, verts_.y0, verts_.x1, verts_.y1);

    TriangleEdgePacket e01{verts_.x0, verts_.y0, verts_.x1, verts_.y1, verts_.u0, verts_.v0, verts_.u1, verts_.v1};
    TriangleEdgePacket e02{verts_.x0, verts_.y0, verts_.x2, verts_.y2, verts_.u0, verts_.v0, verts_.u2, verts_.v2};
    TriangleEdgePacket e12{verts_.x1, verts_.y1, verts_.x2, verts_.y2, verts_.u1, verts_.v1, verts_.u2, verts_.v2};

    auto draw_pair = [&](const TriangleEdgeBuffer& left_buf, std::size_t left_start,
                         const TriangleEdgeBuffer& right_buf, std::size_t right_start,
                         i32 row_y, i32 rows) {
        for (i32 r = 0; r < rows; ++r) {
            const std::size_t li = left_start + static_cast<std::size_t>(r);
            const std::size_t ri = right_start + static_cast<std::size_t>(r);
            if (li >= TriangleEdgeBuffer::kMaxRows || ri >= TriangleEdgeBuffer::kMaxRows) {
                break;
            }
            const TriangleSpanEdgeRecord& lr = left_buf.records[li];
            const TriangleSpanEdgeRecord& rr = right_buf.records[ri];
            const u32 integer_u = sar32(rr.texture_u, 8);
            const u32 packed_uv = (rr.texture_v & 0xFFFFu) + (rr.texture_u << 24);
            if (clipped && viewport_.clip_left_integer > lr.x) {
                const i32 span_count = static_cast<i32>(static_cast<u32>(rr.x) - static_cast<u32>(viewport_.clip_left_integer));
                draw_composited_clipped_span(row_y + r, viewport_.clip_left_integer, span_count, packed_uv, integer_u);
            } else {
                const i32 span_count = static_cast<i32>(static_cast<u32>(rr.x) - static_cast<u32>(lr.x) - 1u);
                draw_composited_span(row_y + r, lr.x + 1, span_count, packed_uv, integer_u, lr);
            }
        }
    };

    if (long_slope > short_slope) {
        if (clipped) {
            build_clipped_raw_edge(e01, workspace_b_[0]);
            build_clipped_corrected_edge(e02, workspace_b_[1]);
            build_clipped_raw_edge(e12, workspace_b_[2]);
        } else {
            build_raw_edge(e01, workspace_b_[0]);
            build_corrected_edge(e02, workspace_b_[1]);
            build_raw_edge(e12, workspace_b_[2]);
        }
        const i32 y0 = workspace_b_[0].start_y;
        const i32 c0 = (workspace_b_[0].count > 0) ? workspace_b_[0].count : 0;
        draw_pair(workspace_b_[0], 0, workspace_b_[1], 0, y0, c0);
        const i32 c2 = (workspace_b_[2].count > 0) ? workspace_b_[2].count : 0;
        draw_pair(workspace_b_[2], 0, workspace_b_[1], static_cast<std::size_t>(c0), y0 + c0, c2);
    } else {
        if (clipped) {
            build_clipped_corrected_edge(e01, workspace_b_[0]);
            build_clipped_raw_edge(e02, workspace_b_[1]);
            build_clipped_corrected_edge(e12, workspace_b_[2]);
        } else {
            build_corrected_edge(e01, workspace_b_[0]);
            build_raw_edge(e02, workspace_b_[1]);
            build_corrected_edge(e12, workspace_b_[2]);
        }
        const i32 y0 = workspace_b_[1].start_y;
        const i32 c0 = (workspace_b_[0].count > 0) ? workspace_b_[0].count : 0;
        draw_pair(workspace_b_[1], 0, workspace_b_[0], 0, y0, c0);
        const i32 c2 = (workspace_b_[2].count > 0) ? workspace_b_[2].count : 0;
        draw_pair(workspace_b_[1], static_cast<std::size_t>(c0), workspace_b_[2], 0, y0 + c0, c2);
    }
}

void Renderer2D::rasterize_opaque_core(const TexturedTrianglePacket& packet, bool clipped) noexcept {
    if (clipped) {
        if (verts_.y2 < viewport_.clip_top_fixed || verts_.y0 > viewport_.clip_bottom_fixed) {
            return;
        }
    }

    compute_triangle_gradients();
    set_span_state(span_a_, static_cast<u32>(grad_v_), static_cast<u32>(grad_u_),
                   packet.texture_page, nullptr);

    const i32 long_slope = clipped
        ? compute_edge_slope(verts_.x1, verts_.y1, verts_.x2, verts_.y2)
        : compute_edge_slope(verts_.x0, verts_.y0, verts_.x2, verts_.y2);
    const i32 short_slope = compute_edge_slope(verts_.x0, verts_.y0, verts_.x1, verts_.y1);

    TriangleEdgePacket e01{verts_.x0, verts_.y0, verts_.x1, verts_.y1, verts_.u0, verts_.v0, verts_.u1, verts_.v1};
    TriangleEdgePacket e02{verts_.x0, verts_.y0, verts_.x2, verts_.y2, verts_.u0, verts_.v0, verts_.u2, verts_.v2};
    TriangleEdgePacket e12{verts_.x1, verts_.y1, verts_.x2, verts_.y2, verts_.u1, verts_.v1, verts_.u2, verts_.v2};

    auto draw_pair = [&](const TriangleEdgeBuffer& left_buf, std::size_t left_start,
                         const TriangleEdgeBuffer& right_buf, std::size_t right_start,
                         i32 row_y, i32 rows) {
        for (i32 r = 0; r < rows; ++r) {
            const std::size_t li = left_start + static_cast<std::size_t>(r);
            const std::size_t ri = right_start + static_cast<std::size_t>(r);
            if (li >= TriangleEdgeBuffer::kMaxRows || ri >= TriangleEdgeBuffer::kMaxRows) {
                break;
            }
            const TriangleSpanEdgeRecord& lr = left_buf.records[li];
            const TriangleSpanEdgeRecord& rr = right_buf.records[ri];
            const u32 integer_u = sar32(rr.texture_u, 8);
            const u32 packed_uv = (rr.texture_v & 0xFFFFu) + (rr.texture_u << 24);
            if (clipped && viewport_.clip_left_integer > lr.x) {
                const i32 span_count = static_cast<i32>(static_cast<u32>(rr.x) - static_cast<u32>(viewport_.clip_left_integer));
                draw_opaque_clipped_span(row_y + r, viewport_.clip_left_integer, span_count, packed_uv, integer_u);
            } else {
                const i32 span_count = static_cast<i32>(static_cast<u32>(rr.x) - static_cast<u32>(lr.x) - 1u);
                draw_opaque_span(row_y + r, lr.x + 1, span_count, packed_uv, integer_u, lr);
            }
        }
    };

    if (long_slope > short_slope) {
        if (clipped) {
            build_clipped_raw_edge(e01, workspace_a_[0]);
            build_clipped_corrected_edge(e02, workspace_a_[1]);
            build_clipped_raw_edge(e12, workspace_a_[2]);
        } else {
            build_raw_edge(e01, workspace_a_[0]);
            build_corrected_edge(e02, workspace_a_[1]);
            build_raw_edge(e12, workspace_a_[2]);
        }
        const i32 y0 = workspace_a_[0].start_y;
        const i32 c0 = (workspace_a_[0].count > 0) ? workspace_a_[0].count : 0;
        draw_pair(workspace_a_[0], 0, workspace_a_[1], 0, y0, c0);
        const i32 c2 = (workspace_a_[2].count > 0) ? workspace_a_[2].count : 0;
        draw_pair(workspace_a_[2], 0, workspace_a_[1], static_cast<std::size_t>(c0), y0 + c0, c2);
    } else {
        if (clipped) {
            build_clipped_corrected_edge(e01, workspace_a_[0]);
            build_clipped_raw_edge(e02, workspace_a_[1]);
            build_clipped_corrected_edge(e12, workspace_a_[2]);
        } else {
            build_corrected_edge(e01, workspace_a_[0]);
            build_raw_edge(e02, workspace_a_[1]);
            build_corrected_edge(e12, workspace_a_[2]);
        }
        const i32 y0 = workspace_a_[1].start_y;
        const i32 c0 = (workspace_a_[0].count > 0) ? workspace_a_[0].count : 0;
        draw_pair(workspace_a_[1], 0, workspace_a_[0], 0, y0, c0);
        const i32 c2 = (workspace_a_[2].count > 0) ? workspace_a_[2].count : 0;
        draw_pair(workspace_a_[1], static_cast<std::size_t>(c0), workspace_a_[2], 0, y0 + c0, c2);
    }
}

void Renderer2D::rasterize_textured_triangle(const TexturedTrianglePacket& packet) noexcept {
    i32 min_x = 0;
    i32 max_x = 0;
    sort_and_compute_bounds(packet, min_x, max_x);
    const bool needs_clip =
        (verts_.y0 < viewport_.clip_top_fixed) ||
        (verts_.y2 > viewport_.clip_bottom_fixed) ||
        (max_x > viewport_.clip_right_fixed) ||
        (min_x < viewport_.clip_left_fixed);
    if (needs_clip) {
        if (max_x < viewport_.clip_left_fixed || min_x > viewport_.clip_right_fixed) {
            return;
        }
        rasterize_composited_core(packet, true);
        return;
    }
    rasterize_composited_core(packet, false);
}

void Renderer2D::rasterize_clipped_triangle(const TexturedTrianglePacket& packet) noexcept {
    i32 min_x = 0;
    i32 max_x = 0;
    sort_and_compute_bounds(packet, min_x, max_x);
    if (max_x < viewport_.clip_left_fixed || min_x > viewport_.clip_right_fixed) {
        return;
    }
    rasterize_composited_core(packet, true);
}

int Renderer2D::draw_list(std::span<const RdDrawGroup> groups) noexcept {
    return rd_draw_list(groups.data(), groups.size(), [](void* context, const u32* p, const u8* page) {
        TexturedTrianglePacket packet{static_cast<i32>(p[1]), static_cast<i32>(p[2]),
                                      static_cast<i32>(p[3]), static_cast<i32>(p[4]),
                                      static_cast<i32>(p[5]), static_cast<i32>(p[6]),
                                      p[7], p[8], p[9], p[10], p[11], p[12], page, nullptr};
        static_cast<Renderer2D*>(context)->rasterize_opaque_triangle(packet);
    }, this);
}

void Renderer2D::rasterize_opaque_triangle(const TexturedTrianglePacket& packet) noexcept {
    i32 min_x = 0;
    i32 max_x = 0;
    sort_and_compute_bounds(packet, min_x, max_x);
    const bool needs_clip =
        (verts_.y0 < viewport_.clip_top_fixed) ||
        (verts_.y2 > viewport_.clip_bottom_fixed) ||
        (max_x > viewport_.clip_right_fixed) ||
        (min_x < viewport_.clip_left_fixed);
    if (needs_clip) {
        if (max_x < viewport_.clip_left_fixed || min_x > viewport_.clip_right_fixed) {
            return;
        }
        rasterize_opaque_core(packet, true);
        return;
    }
    rasterize_opaque_core(packet, false);
}

void Renderer2D::rasterize_opaque_clipped_triangle(const TexturedTrianglePacket& packet) noexcept {
    i32 min_x = 0;
    i32 max_x = 0;
    sort_and_compute_bounds(packet, min_x, max_x);
    if (max_x < viewport_.clip_left_fixed || min_x > viewport_.clip_right_fixed) {
        return;
    }
    rasterize_opaque_core(packet, true);
}

void Renderer2D::rasterize_sprite_untransformed(const SpritePrepared& prepared, Point2i pos) noexcept {
    if (framebuffer_ == nullptr || prepared.texture_page == nullptr) {
        return;
    }

    i32 src_x = static_cast<i32>(prepared.u0 >> 8);
    i32 src_y = static_cast<i32>(prepared.v0 >> 8);
    i32 blit_w = static_cast<i32>(prepared.u1 >> 8) - src_x;
    i32 blit_h = static_cast<i32>(prepared.v1 >> 8) - src_y;
    i32 dst_x = static_cast<i32>(sar32(static_cast<u32>(pos.x) - static_cast<u32>(prepared.origin_x), 8));
    i32 dst_y = static_cast<i32>(sar32(static_cast<u32>(pos.y) - static_cast<u32>(prepared.origin_y), 8));

    if (blit_w <= 0 || blit_h <= 0) {
        return;
    }

    if (dst_y < viewport_.clip_top_integer) {
        const i32 delta = viewport_.clip_top_integer - dst_y;
        blit_h -= delta;
        if (blit_h <= 0) return;
        src_y += delta;
        dst_y = viewport_.clip_top_integer;
    }
    if (dst_y + blit_h > viewport_.clip_bottom_integer) {
        const i32 delta = (dst_y + blit_h) - viewport_.clip_bottom_integer;
        blit_h -= delta;
        if (blit_h <= 0) return;
    }
    if (dst_x < viewport_.clip_left_integer) {
        const i32 delta = viewport_.clip_left_integer - dst_x;
        blit_w -= delta;
        if (blit_w <= 0) return;
        src_x += delta;
        dst_x = viewport_.clip_left_integer;
    }
    if (dst_x + blit_w > viewport_.clip_right_integer) {
        const i32 delta = (dst_x + blit_w) - viewport_.clip_right_integer;
        blit_w -= delta;
        if (blit_w <= 0) return;
    }

    // Pure alignment-safe byte loop replacing packed 32-bit stores (ARM & UBSan clean).
    const u8* src_row = prepared.texture_page + static_cast<std::size_t>(src_y) * kSpriteAtlasPageSize + static_cast<std::size_t>(src_x);
    u8* dst_row = framebuffer_ + static_cast<std::ptrdiff_t>(dst_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride) + dst_x;
    for (i32 r = 0; r < blit_h; ++r) {
        for (i32 x = 0; x < blit_w; ++x) {
            dst_row[x] = sample_lut(prepared.lookup_table, src_row[x], dst_row[x]);
        }
        src_row += kSpriteAtlasPageSize;
        dst_row += viewport_.row_stride;
    }
}

void Renderer2D::rasterize_sprite_transformed(const SpritePrepared& prepared, Point2i pos,
                                              const SpriteCoefficients& coeff) noexcept {
    // Matches Gfx_PrepareTransformedSprite (IGN_WIN.EXE @ 0x00468C70).
    const u32 param_u0 = prepared.v0;
    const u32 param_v0 = prepared.v1 - 16u;
    const u32 param_u1 = prepared.u0;
    const u32 param_v1 = prepared.u1 - 16u;

    i32 c0x = static_cast<i32>(mul_shift16(-prepared.origin_x, coeff.cosine_0) +
                               mul_shift16(-prepared.origin_y, coeff.sine_2));
    i32 c0y = static_cast<i32>(mul_shift16(-prepared.origin_x, coeff.sine_1) +
                               mul_shift16(-prepared.origin_y, coeff.cosine_3));

    const i32 span_u = static_cast<i32>(prepared.u1 - 16u - prepared.u0);
    i32 c1y = static_cast<i32>(mul_shift16(coeff.sine_1, span_u));
    i32 c1x = static_cast<i32>(mul_shift16(coeff.cosine_0, span_u));

    const i32 span_v = static_cast<i32>(prepared.v1 - 16u - prepared.v0);
    const i32 dv_y = static_cast<i32>(mul_shift16(coeff.cosine_3, span_v));
    i32 c2y = dv_y + c0y;
    i32 c3y = c2y + c1y;
    c1y += c0y;

    const i32 dv_x = static_cast<i32>(mul_shift16(coeff.sine_2, span_v));
    i32 c2x = dv_x + c0x;
    i32 c3x = c2x + c1x;
    c1x += c0x;

    c0x += pos.x; c0y += pos.y;
    c1x += pos.x; c1y += pos.y;
    c2x += pos.x; c2y += pos.y;
    c3x += pos.x; c3y += pos.y;

    TexturedTrianglePacket tri{};
    tri.x0 = c0x; tri.y0 = c0y;
    tri.x1 = c1x; tri.y1 = c1y;
    tri.x2 = c2x; tri.y2 = c2y;
    tri.v0 = param_u0; tri.v1 = param_u0; tri.v2 = param_v0;
    tri.u0 = param_u1; tri.u1 = param_v1; tri.u2 = param_u1;
    tri.texture_page = prepared.texture_page;
    tri.lookup_table = prepared.lookup_table;
    rasterize_textured_triangle(tri);

    tri.x0 = c1x; tri.y0 = c1y;
    tri.x1 = c2x; tri.y1 = c2y;
    tri.x2 = c3x; tri.y2 = c3y;
    tri.v0 = param_u0; tri.v1 = param_v0; tri.v2 = param_v0;
    tri.u0 = param_v1; tri.u1 = param_u1; tri.u2 = param_v1;
    tri.texture_page = prepared.texture_page;
    tri.lookup_table = prepared.lookup_table;
    rasterize_textured_triangle(tri);
}

i32 Renderer2D::draw_sprite(const SpriteAtlas& atlas, SpriteHandleId handle,
                            Point2i pos_fixed, const SpriteTransform* transform) noexcept {
    const SpriteHandleRecord* rec = atlas.get_handle(handle);
    if (rec == nullptr || rec->image_id == 0) {
        return 1;
    }
    const SpriteImageEntry* img = atlas.get_image(rec->image_id);
    if (img == nullptr || img->width <= 0 || img->height <= 0) {
        return 1;
    }

    if (img->atlas_page == nullptr) {
        // Fallback for oversized standalone sprites (untransformed clipped blit).
        if (transform == nullptr && !img->standalone_pixels.empty() && framebuffer_ != nullptr) {
            i32 dst_x = static_cast<i32>(sar32(static_cast<u32>(pos_fixed.x) - static_cast<u32>(rec->origin_x), 8));
            i32 dst_y = static_cast<i32>(sar32(static_cast<u32>(pos_fixed.y) - static_cast<u32>(rec->origin_y), 8));
            i32 src_x = 0, src_y = 0;
            i32 w = img->width, h = img->height;
            if (dst_y < viewport_.clip_top_integer) {
                const i32 d = viewport_.clip_top_integer - dst_y;
                h -= d; src_y += d; dst_y = viewport_.clip_top_integer;
            }
            if (dst_y + h > viewport_.clip_bottom_integer) h = viewport_.clip_bottom_integer - dst_y;
            if (dst_x < viewport_.clip_left_integer) {
                const i32 d = viewport_.clip_left_integer - dst_x;
                w -= d; src_x += d; dst_x = viewport_.clip_left_integer;
            }
            if (dst_x + w > viewport_.clip_right_integer) w = viewport_.clip_right_integer - dst_x;
            if (w > 0 && h > 0) {
                const u8* srow = img->standalone_pixels.data() + static_cast<std::size_t>(src_y) * static_cast<std::size_t>(img->stride) + static_cast<std::size_t>(src_x);
                u8* drow = framebuffer_ + static_cast<std::ptrdiff_t>(dst_y) * static_cast<std::ptrdiff_t>(viewport_.row_stride) + dst_x;
                for (i32 r = 0; r < h; ++r) {
                    for (i32 x = 0; x < w; ++x) {
                        drow[x] = sample_lut(render_lookup_, srow[x], drow[x]);
                    }
                    srow += img->stride;
                    drow += viewport_.row_stride;
                }
            }
        }
        return 1;
    }

    SpritePrepared prepared{};
    prepared.origin_x = rec->origin_x;
    prepared.origin_y = rec->origin_y;
    prepared.u0 = static_cast<u32>(img->atlas_u) << 8;
    prepared.v0 = static_cast<u32>(img->atlas_v) << 8;
    prepared.u1 = prepared.u0 + (static_cast<u32>(img->width) << 8);
    prepared.v1 = prepared.v0 + (static_cast<u32>(img->height) << 8);
    prepared.texture_page = img->atlas_page;
    prepared.lookup_table = render_lookup_;

    if (transform != nullptr) {
        // Matches Gfx_DrawSpriteNative (IGN_WIN.EXE @ 0x004571B0), preserving duplicate +sine.
        constexpr f64 kFixedScale = 65536.0;
        const i32 scale = static_cast<i32>(static_cast<i64>(static_cast<f64>(transform->scale) * kFixedScale));
        const f64 angle = static_cast<f64>(transform->angle_radians);
        const i32 cosine = static_cast<i32>(static_cast<i64>(std::cos(angle) * static_cast<f64>(scale)));
        const i32 sine = static_cast<i32>(static_cast<i64>(std::sin(angle) * static_cast<f64>(scale)));
        const SpriteCoefficients coeff{cosine, sine, sine, cosine};
        rasterize_sprite_transformed(prepared, pos_fixed, coeff);
    } else {
        rasterize_sprite_untransformed(prepared, pos_fixed);
    }
    return 1;
}

} // namespace rd::gfx
