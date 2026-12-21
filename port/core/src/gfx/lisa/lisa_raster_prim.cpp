#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <limits>

namespace rd::gfx {
namespace {
constexpr std::size_t page_size = 65536;

std::span<const u8> lookup_page(const LisaRasterContext& ctx, LisaLookup lookup) {
    switch (lookup) {
    case LisaLookup::active_shade: return ctx.active_shade;
    case LisaLookup::shade: return ctx.shade;
    case LisaLookup::transparency: return ctx.transparency;
    case LisaLookup::none: return ctx.lookup;
    }
    return {};
}

struct Endpoint {
    i32 x, y;
    u32 shade;
};

// Clip one end and its shade together. The inclusive length and the signed
// high half of a doubled delta reproduce Lisa_ClipRatio31 and Lisa_MulHi32.
void trim(Endpoint& a, Endpoint& b, bool first, bool horizontal, i32 bound) {
    auto& start = horizontal ? a.x : a.y;
    auto& end = horizontal ? b.x : b.y;
    auto& other0 = horizontal ? a.y : a.x;
    auto& other1 = horizontal ? b.y : b.x;
    const u32 denom = std::abs(end - start) + 1;
    const u32 numer = std::abs((first ? end : start) - bound) + 1;
    const i64 ratio = numer < denom ? (u64(numer) << 31) / denom : 0;
    auto interpolate = [&](u32 lo, u32 hi) {
        const u32 delta = u32((i64(i32((hi - lo) << 1)) * ratio) >> 32);
        return first ? hi - delta : lo + delta;
    };
    (first ? other0 : other1) = i32(interpolate(other0, other1));
    (first ? a.shade : b.shade) = interpolate(a.shade, b.shade);
    (first ? start : end) = bound;
}

bool clip_line(Endpoint& a, Endpoint& b, LisaViewport clip) {
    if (a.x > b.x) std::swap(a, b);
    if (b.x < clip.left || a.x > clip.right) return false;
    if (a.x < clip.left) trim(a, b, true, true, clip.left);
    if (b.x > clip.right) trim(a, b, false, true, clip.right);
    const bool descending = a.y > b.y;
    const auto& low = descending ? b : a;
    const auto& high = descending ? a : b;
    if (low.y > clip.bottom || high.y < clip.top) return false;
    if (high.y > clip.bottom) trim(a, b, descending, false, clip.bottom);
    if (low.y < clip.top) trim(a, b, !descending, false, clip.top);
    return true;
}

void draw_line(const LisaRasterTables& tables, const LisaRasterContext& ctx, const LisaRasterCommand& cmd,
               std::span<const u8> page) {
    auto endpoint = [&](int i) {
        const auto& v = cmd.vertices[i];
        return Endpoint{v.x >> 8, v.y >> 8, cmd.line_attributes[i]};
    };
    auto a = endpoint(0), b = endpoint(1);
    if (!clip_line(a, b, ctx.clip)) return;
    const i32 dx = b.x - a.x + 1, dy = std::abs(b.y - a.y) + 1;
    const i32 major = std::max(dx, dy), minor = std::min(dx, dy);
    const i32 vertical = b.y < a.y ? -tables.width : tables.width;
    const i32 major_step = dx > dy ? 1 : vertical, minor_step = dx > dy ? vertical : 1;
    const i32 run = major / minor;
    const u32 fraction = (u32(major % minor) << 16) / minor;
    const u16 shade_step = u16(i32(b.shade - a.shade) / major);
    u16 shade = u16(a.shade);
    i32 offset = tables.rows[a.y] + a.x;
    const u32 color = (cmd.payload & 255) << 8;
    u32 error = 0x7fff;
    for (int row = 0; row < minor; ++row) {
        error += fraction;
        const int length = run + int(error >> 16);
        error &= 65535;
        for (int i = 0; i < length; ++i) {
            auto& pixel = ctx.framebuffer[offset];
            if (cmd.opcode == 13)
                pixel = page[(shade & 0xff00) | pixel];
            else if (cmd.opcode == 12)
                pixel = page[color | (shade >> 8)];
            else
                pixel = page[color | u8(cmd.shading_word >> 8)];
            shade = u16(shade + shade_step);
            offset += major_step;
        }
        offset += minor_step;
    }
}

struct Edge {
    u32 start, step;
    u32 shade = 0, shade_step = 0;
    i32 at(i32 row) const { return i32(start + step * row) >> 16; }
    u32 shade_at(i32 row) const { return shade + shade_step * row; }
};

template <class Vertex> void order_by_y(Vertex& top, Vertex& mid, Vertex& bot) {
    if (top.y > mid.y) std::swap(top, mid);
    if (bot.y <= mid.y) {
        std::swap(bot, mid);
        if (mid.y <= top.y) std::swap(top, mid);
    }
}

void draw_lookup_triangle(const LisaRasterTables& tables, const LisaRasterContext& ctx,
                          const LisaRasterCommand& cmd, std::span<const u8> page) {
    auto [top, mid, bot] = cmd.vertices;
    order_by_y(top, mid, bot);
    for (auto v : cmd.vertices)
        if (v.x < -8192000 || v.x > 8192000) return;
    if (bot.y > 8192000 || (top.y >> 8) == (bot.y >> 8)) return;
    auto edge = [](LisaVertex a, LisaVertex b) {
        i64 height = i64(b.y) - a.y;
        const i32 dx = b.x - a.x;
        if (height <= 64) height = std::abs(dx) <= 65536 ? 65 : std::max<i64>(3, height);
        const i64 quotient = i64(dx) * 65536 / height;
        const i32 step =
            quotient < std::numeric_limits<i32>::min() || quotient > std::numeric_limits<i32>::max()
                ? 0
                : i32(quotient);
        return Edge{(u32(a.x) << 8) + (256 - (u32(a.y) & 255)) * u32(step >> 8), u32(step)};
    };
    const u32 color = (cmd.payload & 255) << 8;
    auto draw = [&](i32 start, i32 end, Edge left, Edge right, bool upper) {
        if (upper ? i32(left.step) > i32(right.step) : i32(left.step) < i32(right.step))
            std::swap(left, right);
        for (i32 y = std::max(start, ctx.clip.top); y < std::min(end, ctx.clip.bottom + 1); ++y) {
            const i32 x0 = std::max(left.at(y - start), ctx.clip.left);
            const i32 x1 = std::min(right.at(y - start), ctx.clip.right + 1);
            for (i32 x = x1 - 1; x >= x0; --x) {
                auto& dst = ctx.framebuffer[tables.rows[y] + x];
                dst = page[color | dst];
            }
        }
    };
    const i32 y0 = top.y >> 8, y1 = mid.y >> 8, y2 = bot.y >> 8;
    auto long_edge = edge(top, bot);
    if (y1 > y0) draw(y0, y1, edge(top, mid), long_edge, true);
    long_edge.start += long_edge.step * (y1 - y0);
    if (y2 > y1) draw(y1, y2, long_edge, edge(mid, bot), false);
}

void draw_color_triangle(const LisaRasterTables& tables, const LisaRasterContext& ctx,
                         const LisaRasterCommand& cmd, std::span<const u8> page) {
    const bool shaded = cmd.opcode == 16;
    auto vertex = [&](int i) {
        const auto& v = cmd.vertices[i];
        if (shaded)
            return Endpoint{std::clamp(v.x >> 8, -16000, 16000), std::clamp(v.y >> 8, -16000, 16000),
                            cmd.vertex_shades[i]};
        return Endpoint{std::clamp(v.x >> 8, -32000, 32000), v.y >> 8, 0};
    };
    auto top = vertex(0), mid = vertex(1), bot = vertex(2);
    order_by_y(top, mid, bot);
    const i32 height = bot.y - top.y;
    if (height > 15000 || top.y > ctx.clip.bottom || bot.y < ctx.clip.top) return;
    const u32 color = (cmd.payload & 255) << 8;
    auto span = [&](i32 y, i32 x0, i32 x1, u32 s0, u32 s1) {
        const i32 left = std::max(x0, ctx.clip.left);
        const i32 right = std::min(x1, ctx.clip.right);
        // The shaded span is a do-while. An inverted last row still writes
        // its right endpoint when that endpoint is inside the clip.
        if (left > right) {
            if (shaded && x1 >= ctx.clip.left && x1 <= ctx.clip.right)
                ctx.framebuffer[tables.rows[y] + x1] = page[color | u8(s1 >> 16)];
            return;
        }
        auto* row = ctx.framebuffer.data() + tables.rows[y];
        if (!shaded) {
            std::fill_n(row + left, right - left + 1, page[color | u8(cmd.shading_word >> 8)]);
            return;
        }
        // The original divides by the difference of zero-extended 16-bit X words.
        const i32 width = i32(u16(x1)) - i32(u16(x0));
        u32 step = width ? u32(i64(i32(s0 - s1)) / width) : 0;
        u32 shade = std::rotr(s1 + step * (x1 - right), 8);
        step = std::rotr(step, 8);
        u32 carry = 0;
        for (i32 x = right; x >= left; --x) {
            row[x] = page[color | u8(shade >> 8)];
            const u64 next = u64(shade) + step + carry;
            shade = u32(next);
            carry = u32(next >> 32);
        }
    };
    if (!height) {
        if (top.x > mid.x) std::swap(top, mid);
        if (bot.x <= mid.x) {
            if (bot.x <= top.x) top = bot;
            bot = mid;
        }
        span(top.y, top.x, bot.x, top.shade << 8, bot.shade << 8);
        return;
    }
    // The long and upper edges bias a vertical delta toward the outside.
    // The lower edge and single-phase triangles reverse that tie rule.
    const bool single = top.y == mid.y || mid.y == bot.y;
    auto edge = [&](Endpoint a, Endpoint b, bool right, bool upper) {
        const i32 delta = b.x - a.x, rows = b.y - a.y;
        const bool positive = delta > 0 || (delta == 0 && right == upper);
        const u32 step = u32(delta + (positive ? 1 : -1)) * tables.reciprocals[rows];
        u32 start = (u32(a.x) << 16) | (positive ? 0 : 65535);
        if (right == positive) start += step;
        const u32 gradient = (b.shade - a.shade) * tables.reciprocals[rows - int(!single)];
        return Edge{start, step, a.shade << 8, u32(i32(gradient) >> 8)};
    };
    auto draw = [&](i32 y0, i32 y1, Edge left, Edge right, bool lower = false) {
        const i32 first = std::max(y0 + int(lower && !shaded), ctx.clip.top);
        const i32 last = std::min(y1, ctx.clip.bottom);
        for (i32 y = first; y <= last; ++y) {
            const i32 n = y - y0;
            span(y, left.at(n), right.at(n), left.shade_at(n), right.shade_at(n));
        }
    };
    if (single) {
        if (top.y == mid.y && top.x > mid.x) std::swap(top, mid);
        if (mid.y == bot.y && mid.x > bot.x) std::swap(mid, bot);
        draw(top.y, bot.y, edge(top, mid.y == bot.y ? mid : bot, false, false),
             edge(top.y == mid.y ? mid : top, bot, true, false));
        return;
    }
    const i32 upper = mid.y - top.y;
    const u32 scaled = u32(bot.x - top.x) * tables.reciprocals[height] * upper;
    const i32 split = top.x + (i32(scaled + 0x8000) >> 16);
    const bool long_right = split >= mid.x;
    auto long_edge = edge(top, bot, long_right, true);
    auto short_edge = edge(top, mid, !long_right, true);
    if (long_right)
        draw(top.y, mid.y, short_edge, long_edge);
    else
        draw(top.y, mid.y, long_edge, short_edge);
    // Restart the long edge at its rounded split. The two orientations
    // use different reciprocal slots to seed the lower half's shade.
    long_edge.start += u32(split - top.x) << 16;
    const u32 shade_delta = (bot.shade - top.shade) * tables.reciprocals[height - int(!long_right)] * upper;
    long_edge.shade += u32(i32(shade_delta) >> 8);
    short_edge = edge(mid, bot, !long_right, false);
    if (long_right)
        draw(mid.y, bot.y, short_edge, long_edge, true);
    else
        draw(mid.y, bot.y, long_edge, short_edge, true);
}
} // namespace

bool LisaSystem::init_rasterizer_tables(i32 width, i32 height, i32 /*mode*/) {
    if (width <= 0 || width > 1400 || height <= 0 || height > 600) return false;
    raster_.width = width;
    raster_.height = height;
    raster_.reciprocals.resize(15002);
    for (u32 d = 1; d <= 15002; ++d)
        raster_.reciprocals[d - 1] = 65536 / d - 1;
    for (i32 y = 0; y < 600; ++y)
        raster_.rows[y] = y * width;
    for (int i = 1; i <= 16; ++i) {
        raster_.perspective_steps[i] = 15 * (16 - i);
        raster_.perspective_reciprocals[i] = 1.0f / i;
    }
    return true;
}

bool LisaSystem::init_rasterizer_bridge(i32 width, i32 height, i32 mode) {
    return init_rasterizer_tables(width, height, mode);
}

bool LisaSystem::begin_raster(const LisaRasterContext& ctx) {
    const auto [left, top, right, bottom] = ctx.clip;
    if (left < 0 || top < 0 || left > right || top > bottom || right >= raster_.width ||
        bottom >= raster_.height || ctx.framebuffer.size() < std::size_t(raster_.width) * raster_.height)
        return false;
    raster_clip_left_fixed = left << 8;
    raster_clip_top_bound = top << 8;
    raster_clip_right_bound = (right + 1) << 8;
    raster_clip_bottom_bound = (bottom + 1) << 8;
    return true;
}

bool LisaSystem::draw_packet(const LisaRasterContext& ctx, const LisaRasterCommand& cmd) const {
    const auto page = lookup_page(ctx, cmd.lookup);
    if (cmd.opcode == 20) return draw_perspective(ctx, cmd, {});
    if (cmd.opcode == 17 || cmd.opcode == 22) return draw_affine(ctx, cmd, {});
    if (page.size() < page_size) return false;
    if (cmd.opcode == 21) return draw_perspective(ctx, cmd, page);
    if (cmd.opcode == 7 || cmd.opcode == 18) return draw_affine(ctx, cmd, page);
    const auto color = (cmd.payload & 255) << 8;
    const auto& v = cmd.vertices[0];
    switch (cmd.opcode) {
    case 0: {
        const u8 fill = page[color | u8(cmd.shading_word >> 8)];
        for (i32 y = ctx.clip.top; y <= ctx.clip.bottom; ++y)
            std::fill_n(ctx.framebuffer.data() + raster_.rows[y] + ctx.clip.left,
                        ctx.clip.right - ctx.clip.left + 1, fill);
        return true;
    }
    case 1:
    case 2: {
        if (v.x < raster_clip_left_fixed || v.x >= raster_clip_right_bound || v.y < raster_clip_top_bound ||
            v.y >= raster_clip_bottom_bound)
            return true;
        auto& pixel = ctx.framebuffer[raster_.rows[v.y >> 8] + (v.x >> 8)];
        pixel = page[color | (cmd.opcode == 1 ? u8(cmd.shading_word >> 8) : pixel)];
        return true;
    }
    case 11:
    case 12:
    case 13: draw_line(raster_, ctx, cmd, page); return true;
    case 15:
    case 16: draw_color_triangle(raster_, ctx, cmd, page); return true;
    case 19: draw_lookup_triangle(raster_, ctx, cmd, page); return true;
    default: return false;
    }
}

bool LisaSystem::execute_raster_commands(const LisaRasterContext& ctx) {
    if (!begin_raster(ctx)) return false;
    for (auto index : draw_commands)
        if (index >= raster_packet_storage.size() || !draw_packet(ctx, raster_packet_storage[index]))
            return false;
    return true;
}

bool LisaSystem::execute_raster_commands(const LisaRasterContext& ctx,
                                         std::span<const LisaRasterCommand> packets) {
    if (!begin_raster(ctx)) return false;
    for (const auto& cmd : packets)
        if (!draw_packet(ctx, cmd)) return false;
    return true;
}
} // namespace rd::gfx
