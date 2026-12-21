#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <limits>

namespace rd::gfx {
namespace {

struct Corner {
    i32 x, y;
    u32 u, v;
};

struct Gradient {
    i32 du, dv;
};

struct Row {
    i32 left, right;
    u32 u, v;
};

i32 fixed_product(i32 a, i32 b) { return i32((i64(a) * b) >> 16); }

// Both the triangle split and the clipping routines use a 31-bit fraction.
// Doubling wraps before the signed high-word multiply.
u32 ratio(u32 numerator, u32 denominator) {
    if (!denominator || numerator > denominator) return 0;
    if (numerator == denominator) return 0x7fffffff;
    return u32((u64(numerator) << 31) / denominator);
}

u32 scaled(u32 delta, u32 fraction) { return u32((i64(i32(delta << 1)) * fraction) >> 32); }

i32 slope(i32 delta, i32 divisor, bool horizontal) {
    const i32 test = divisor ^ (divisor >> 31);
    if (test > 65536) {
        const i64 quotient = i64(delta) * 65536 / divisor;
        if (quotient < std::numeric_limits<i32>::min() || quotient > std::numeric_limits<i32>::max())
            return 0;
        return i32(quotient);
    }
    i32 reciprocal;
    if (test <= (horizontal ? 3 : 2)) {
        reciprocal = divisor < 0 ? std::numeric_limits<i32>::min() : std::numeric_limits<i32>::max();
    } else {
        reciprocal = i32((i64(1) << 32) / divisor);
    }
    return fixed_product(delta, reciprocal);
}

// Emit the edge at the next integer Y. X truncates before the multiply,
// U and V truncate afterwards with a wrapped 32-bit product.
void emit_edge(std::span<Row> rows, Corner a, Corner b, bool right, Gradient gradient) {
    const i32 start = a.y >> 8, end = b.y >> 8;
    if (end <= start) return;
    const i32 dy = b.y - a.y;
    const u32 fraction = 256 - (a.y & 255);
    const i32 dx = slope(i32(u32(b.x) - a.x), dy, false);
    u32 x = (u32(a.x) << 8) + fraction * (dx >> 8);
    if (!right) {
        for (i32 y = start; y < end; ++y, x += dx)
            rows[y].left = i32(x) >> 16;
        return;
    }
    const i32 du = slope(i32(b.u - a.u), dy, false);
    const i32 dv = slope(i32(b.v - a.v), dy, false);
    u32 u = (a.u << 8) + (i32(fraction * du) >> 8);
    u32 v = (a.v << 8) + (i32(fraction * dv) >> 8);
    const i32 cu = i32(0u - gradient.du) >> 3, cv = i32(0u - gradient.dv) >> 3;
    for (i32 y = start; y < end; ++y, x += dx, u += du, v += dv) {
        const u32 correction = (x >> 13) & 7;
        rows[y].right = i32(x) >> 16;
        rows[y].u = u + cu * correction;
        rows[y].v = v + cv * correction;
    }
}

void build_edge(std::span<Row> rows, Corner a, Corner b, bool right, Gradient gradient, LisaViewport clip) {
    const i32 top = clip.top << 8, bottom = (clip.bottom + 1) << 8, bound = (clip.right + 1) << 8;
    if (b.y <= top || a.y >= bottom) return;
    if (a.y < top) {
        const auto f = ratio(u32(top) - a.y, u32(b.y) - a.y);
        a.x = i32(u32(a.x) + scaled(u32(b.x) - a.x, f));
        a.u += scaled(b.u - a.u, f);
        a.v += scaled(b.v - a.v, f);
        a.y = top;
    }
    if (b.y > bottom) {
        const auto f = ratio(u32(b.y) - bottom, u32(b.y) - a.y);
        b.x = i32(u32(b.x) - scaled(u32(b.x) - a.x, f));
        b.u -= scaled(b.u - a.u, f);
        b.v -= scaled(b.v - a.v, f);
        b.y = bottom;
    }
    auto clamp_right = [&](Corner p) {
        if (p.x > bound) {
            p.u -= fixed_product(p.x - bound, gradient.du);
            p.v -= fixed_product(p.x - bound, gradient.dv);
            p.x = bound;
        }
        return p;
    };
    // A crossing has two different slopes. The off-screen portion follows
    // the right boundary, with UVs moved horizontally onto that boundary.
    if ((a.x > bound && b.x < bound) || (a.x <= bound && b.x > bound)) {
        const u32 f =
            a.x > bound ? ratio(u32(bound) - b.x, u32(a.x) - b.x) : ratio(u32(b.x) - bound, u32(b.x) - a.x);
        Corner split{bound, i32(u32(b.y) - scaled(u32(b.y) - a.y, f)), b.u - scaled(b.u - a.u, f),
                     b.v - scaled(b.v - a.v, f)};
        emit_edge(rows, clamp_right(a), split, right, gradient);
        emit_edge(rows, split, clamp_right(b), right, gradient);
    } else {
        emit_edge(rows, clamp_right(a), clamp_right(b), right, gradient);
    }
}

void draw_span(std::span<u8> frame, Row row, Gradient gradient, LisaViewport clip,
               std::span<const u8> texture, std::span<const u8> lookup) {
    const i32 left = std::max(row.left, clip.left);
    if (row.right <= left) return;
    const u32 du = 0u - gradient.du, dv = 0u - gradient.dv;
    // The carry from the packed V coordinate feeds the U fraction, then
    // the carry from that addition increments the texture column.
    const u32 step = (du << 16) | ((dv >> 8) & 65535);
    u32 fraction = (row.u << 16) | ((row.v >> 8) & 65535);
    u8 column = u8(row.u >> 16);
    for (i32 x = row.right - 1; x >= left; --x) {
        const u32 index = (fraction & 0xff00) | column;
        if (x <= clip.right && index < texture.size()) {
            const u8 texel = texture[index];
            frame[x] = lookup.empty() ? texel : lookup[(u32(texel) << 8) | frame[x]];
        }
        const u32 old = fraction;
        fraction += step;
        column = u8(column + (du >> 16) + (fraction < old));
    }
}

void triangle(const LisaRasterTables& tables, const LisaRasterContext& ctx, std::span<const u8> texture,
              std::span<const u8> lookup, Corner a, Corner b, Corner c) {
    if (c.y < a.y) std::swap(c, a);
    if (a.y > b.y)
        std::swap(a, b);
    else if (c.y < b.y)
        std::swap(c, b);
    const auto clip = ctx.clip;
    const i32 start = std::max(clip.top, a.y >> 8), end = std::min(clip.bottom + 1, c.y >> 8);
    if (end <= start || std::max({a.x, b.x, c.x}) < (clip.left << 8) ||
        std::min({a.x, b.x, c.x}) > ((clip.right + 1) << 8))
        return;
    const auto f = ratio(u32(b.y) - a.y, u32(c.y) - a.y);
    auto gap = [&](u32 first, u32 middle, u32 last) {
        return i32(scaled(last - first, f) - middle + first);
    };
    const i32 denom = gap(a.x, b.x, c.x);
    Gradient gradient{slope(gap(a.u, b.u, c.u), denom, true), slope(gap(a.v, b.v, c.v), denom, true)};
    std::array<Row, 600> rows;
    build_edge(rows, a, c, denom > 0, gradient, clip);
    build_edge(rows, a, b, denom <= 0, gradient, clip);
    build_edge(rows, b, c, denom <= 0, gradient, clip);
    for (i32 y = start; y < end; ++y)
        draw_span(ctx.framebuffer.subspan(tables.rows[y], tables.width), rows[y], gradient, clip, texture,
                  lookup);
}
} // namespace

bool LisaSystem::draw_affine(const LisaRasterContext& ctx, const LisaRasterCommand& cmd,
                             std::span<const u8> lookup) const {
    const auto texture = texture_page(cmd);
    if (texture.empty()) return false;
    if (cmd.opcode != 7) {
        auto uv = [&](i32 value) { return cmd.opcode == 22 ? (u32(value) & 0x3fff) << 2 : u32(value); };
        auto corner = [&](int i) {
            return Corner{cmd.vertices[i].x, cmd.vertices[i].y, uv(cmd.uv[2 * i]), uv(cmd.uv[2 * i + 1])};
        };
        triangle(raster_, ctx, texture, lookup, corner(0), corner(1), corner(2));
        return true;
    }
    const auto& center = cmd.vertices[0];
    const u32 u0 = cmd.uv[0], v0 = cmd.uv[1], u1 = cmd.uv[2], v1 = cmd.uv[3];
    auto axis = [&](i32 center, i32 u, i32 v) {
        const u32 start =
            u32(center) + fixed_product(i32(0u - cmd.half_u), u) + fixed_product(i32(0u - cmd.half_v), v);
        const u32 dx = fixed_product(i32(u1 - u0), u), dy = fixed_product(i32(v1 - v0), v);
        return std::array<i32, 4>{i32(start), i32(start + dx), i32(start + dy), i32(start + dx + dy)};
    };
    const auto x = axis(center.x, cmd.width, cmd.v_axis_x), y = axis(center.y, cmd.u_axis_y, cmd.height);
    const Corner a{x[0], y[0], u0, v0}, b{x[1], y[1], u1, v0}, c{x[2], y[2], u0, v1}, d{x[3], y[3], u1, v1};
    triangle(raster_, ctx, texture, lookup, a, b, c);
    triangle(raster_, ctx, texture, lookup, b, c, d);
    return true;
}
} // namespace rd::gfx
