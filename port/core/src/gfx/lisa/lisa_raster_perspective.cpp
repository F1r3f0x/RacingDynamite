#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>

namespace rd::gfx {
namespace {
// Match the reference's binary32 bias, including the low bits used for packed steps.
i32 rounded(float x) { return i32(std::bit_cast<u32>(x + 12582912.0f) - 0x4b400000u); }
i32 rounded(double x) {
    const double n = std::nearbyint(x);
    return n >= -2147483648.0 && n < 2147483648.0 ? i32(n) : std::numeric_limits<i32>::min();
}
struct Point {
    i32 x, y, z, u, v;
};
struct Edge {
    Point a, b;
    float slope, scale, length, delta;
    Edge(Point from, Point to) : a(from), b(to) {
        const double dx = double(b.x) - a.x, dy = double(b.y) - a.y;
        const double extent = std::max(std::abs(dx), dy);
        const double inv = 1.0 / a.z;
        slope = dy ? float(dx * (1.0 / dy)) : 0;
        scale = dy ? float(extent * (1.0 / dy)) : 0;
        length = float(extent * inv * b.z);
        delta = float((double(a.z) - b.z) * inv);
    }
    template <class Real> Point at(i32 y) const {
        const Real distance = Real(i64(y) - a.y);
        const Real f = float(distance * scale);
        const Real denom = f * delta + length;
        const Real t = denom ? f / denom : 0;
        auto interpolate = [&](i32 start, i32 end) {
            return rounded(t * Real(i32(u32(end) - start)) + Real(start));
        };
        return {rounded(distance * slope + Real(a.x)), y, interpolate(a.z, b.z), interpolate(a.u, b.u),
                interpolate(a.v, b.v)};
    }
};
u32 pack(u32 u, u32 v) { return (u << 16) | (v & 65535); }

template <class Real>
bool row_pixels(const LisaRasterTables& tables, const LisaRasterContext& ctx, std::span<const u8> texture,
                std::span<const u8> lookup, Point left, Point right) {
    const i32 start = std::max(ctx.clip.left, left.x >> 8);
    i32 x = std::min(ctx.clip.right + 1, right.x >> 8);
    if (x <= start || !right.z) return false;
    const Real ratio = Real(left.z) / Real(right.z);
    // Both values spill to binary32 between the edge and sampling loops.
    const Real span = float(ratio * Real(i64(right.x) - left.x));
    const Real scale = float(Real(1) - ratio);
    const Real du = Real(i32(u32(left.u) - right.u)), dv = Real(i32(u32(left.v) - right.v));
    auto factor = [&](Real pos) {
        const Real denom = pos * scale + span;
        return denom ? pos / denom : 0.0f;
    };
    const i32 offset = tables.rows[(right.y >> 8) - 1];
    auto put = [&](u32 index) {
        auto& dst = ctx.framebuffer[offset + --x];
        if (index < texture.size())
            dst = lookup.empty() ? texture[index] : lookup[(u32(texture[index]) << 8) | dst];
    };
    const i32 begin = right.x - x * 256, end = right.x - (start + 1) * 256;
    const Real first = factor(Real(begin));
    const i32 u = rounded(first * du + Real(right.u)), v = rounded(first * dv + Real(right.v));
    u32 current = pack(u, v);
    // Reproject after every 16 samples. U is read before the packed add, V after it.
    const bool blocks = x - start > 16;
    i32 pos = begin;
    while (x - start > 16) {
        pos += tables.perspective_scale;
        const Real t = factor(Real(pos));
        const u32 next_u = u32(right.u) + rounded(t * du), next_v = u32(right.v) + rounded(t * dv);
        const u32 step = pack(i32(next_u - (current >> 16)) >> 4, i32(next_v - (current & 65535)) >> 4);
        u32 uv = (current & 0xffff0000u) | ((current - step) & 65535);
        for (int i = 0; i < 16; ++i) {
            const u32 column = uv >> 24;
            uv += step;
            put((uv & 0xff00) | column);
        }
        current = pack(next_u, next_v);
    }
    const Real last = factor(Real(end)), inv = tables.perspective_reciprocals[x - start];
    auto tail_step = [&](i32 base, Real delta, i32 initial, u32 packed) {
        const u32 target = u32(base) + rounded(last * delta);
        const i32 diff = blocks ? i32((target & 65535) - packed) : i32(target - initial);
        return u32(rounded(Real(diff) * inv));
    };
    const u32 su = tail_step(right.u, du, u, current >> 16),
              sv = tail_step(right.v, dv, v, current & 65535);
    if (!lookup.empty()) {
        while (x > start) {
            put((current & 0xff00) | (current >> 24));
            current += pack(su, sv);
        }
    } else {
        // The opaque tail advances the column separately from the fractional carry.
        // After a full block the x87 loop shifts the packed UV and then
        // overwrites DX, leaving the original high V byte in bits 16..23.
        // Only the short-span path masks it out before the carry chain.
        const u32 mask = blocks ? 0xffff0000u : 0xff000000u;
        u32 frac = ((current << 8) & mask) | (current & 65535);
        u8 column = u8(current >> 24);
        while (x > start) {
            put((frac & 0xff00) | column);
            const u32 previous = frac;
            frac += (su << 24) | (sv & 65535);
            column = u8(column + (su >> 8) + (frac < previous));
        }
    }
    return true;
}
} // namespace

bool LisaSystem::draw_perspective(const LisaRasterContext& ctx, const LisaRasterCommand& cmd,
                                  std::span<const u8> lookup) const {
    auto texture = texture_page(cmd);
    if (texture.empty()) return false;
    int first = 0, last = 0;
    const auto& p = cmd.vertices;
    for (int i = 0; i < 3; ++i) {
        if (!p[i].depth) return false;
        if (p[i].y < p[first].y) first = i;
        if (p[i].y > p[last].y) last = i;
    }
    if (first == last) return true;
    auto point = [&](int i) { return Point{p[i].x, p[i].y, p[i].depth, cmd.uv[2 * i], cmd.uv[2 * i + 1]}; };
    const Point a = point(first), b = point(3 - first - last), c = point(last);
    const Edge full(a, c), upper(a, b), lower(b, c);
    const bool short_left = a.y == b.y ? b.x < a.x : upper.slope <= full.slope;
    // The upper phase starts strictly below the top vertex. The lower phase
    // includes an integral middle Y, even for a flat top. Clamp both to the viewport.
    const i32 bottom = std::min(c.y, raster_clip_bottom_bound);
    auto phase = [&](const Edge& edge, i32 first_row, i32 end) {
        // The first sampled row starts in 24-bit precision. At 0x454467 the
        // blended loop restores the saved x87 control word. Subsequent rows
        // use wider intermediates until the next phase resets precision.
        bool wide = false;
        auto draw = [&]<class Real>(i32 y) {
            const Point along = full.at<Real>(y), other = edge.at<Real>(y);
            return row_pixels<Real>(raster_, ctx, texture, lookup, short_left ? other : along,
                                    short_left ? along : other);
        };
        for (i32 y = (std::max(first_row, ctx.clip.top) + 1) * 256; y <= end; y += 256) {
            if (wide)
                draw.template operator()<double>(y);
            else if (draw.template operator()<float>(y) && !lookup.empty())
                wide = true;
        }
    };
    phase(upper, a.y >> 8, std::min(bottom, b.y - (b.y < bottom && b.y > a.y)));
    phase(lower, i32((i64(b.y) - 1) >> 8), bottom);
    return true;
}
} // namespace rd::gfx
