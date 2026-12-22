#include <rd/core/gfx/lisa/lisa_packets.h>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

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

} // namespace

bool LisaSystem::init_rasterizer_tables(i32 width, i32 height, i32 mode) {
    if (width <= 0 || height <= 0) return false;
    raster_.reciprocals.resize(15002);
    return rd_raster_tables(&raster_, raster_.reciprocals.data(), width, height, mode) == 0;
}

bool LisaSystem::init_rasterizer_bridge(i32 width, i32 height, i32 mode) {
    raster_.reciprocals.resize(15002);
    return rd_raster_bridge(&raster_, raster_.reciprocals.data(), width, height, mode) != 0;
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
    const RdRasterTarget target{ctx.framebuffer.data(), page.data(), raster_.rows, raster_.width,
                                ctx.clip.left, ctx.clip.top, ctx.clip.right, ctx.clip.bottom};
    const auto& v = cmd.vertices[0];
    switch (cmd.opcode) {
    case 0: {
        rd_raster_clear(&target, cmd.payload, cmd.shading_word);
        return true;
    }
    case 1:
    case 2: {
        rd_raster_point(ctx.framebuffer.data(), page.data(), raster_.rows,
                        raster_clip_left_fixed, raster_clip_top_bound, raster_clip_right_bound - 1,
                        raster_clip_bottom_bound - 1, v.x, v.y, cmd.payload, cmd.shading_word, cmd.opcode == 2);
        return true;
    }
    case 11:
    case 12:
    case 13: {
        const auto& b = cmd.vertices[1];
        rd_raster_line(&target, cmd.opcode, v.x, v.y, b.x, b.y, cmd.payload, cmd.shading_word,
                       cmd.line_attributes.data());
        return true;
    }
    case 15:
    case 16:
    case 19: {
        const auto& [a, b, c] = cmd.vertices;
        const i32 xy[] = {a.x, a.y, b.x, b.y, c.x, c.y};
        rd_raster_triangle(&target, raster_.reciprocals.data(), cmd.opcode, xy,
                           cmd.vertex_shades.data(), cmd.payload, cmd.shading_word);
        return true;
    }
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
