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

bool LisaSystem::valid_frame(const LisaRasterContext& ctx) const {
    const auto [left, top, right, bottom] = ctx.clip;
    if (left < 0 || top < 0 || left > right || top > bottom || right >= raster_.width ||
        bottom >= raster_.height || ctx.framebuffer.size() < std::size_t(raster_.width) * raster_.height)
        return false;
    return true;
}

bool LisaSystem::begin_raster(const LisaRasterContext& ctx) {
    if (!valid_frame(ctx)) return false;
    const auto [left, top, right, bottom] = ctx.clip;
    raster_clip_left_fixed = left << 8;
    raster_clip_top_bound = top << 8;
    raster_clip_right_bound = (right + 1) << 8;
    raster_clip_bottom_bound = (bottom + 1) << 8;
    return true;
}

bool LisaSystem::draw_packet(const LisaRasterContext& ctx, const LisaRasterCommand& cmd, RdRasterHandler handler) const {
    const auto page = lookup_page(ctx, cmd.lookup);
    if (handler == RD_PERSPECTIVE_TRIANGLE) {
        if (cmd.opcode == 20) return draw_perspective(ctx, cmd, {});
        return page.size() >= page_size && draw_perspective(ctx, cmd, page);
    }
    if (handler == RD_AFFINE) {
        if (cmd.opcode == 17 || cmd.opcode == 22) return draw_affine(ctx, cmd, {});
        return page.size() >= page_size && draw_affine(ctx, cmd, page);
    }
    if (page.size() < page_size) return false;
    const RdRasterTarget target{ctx.framebuffer.data(), page.data(), raster_.rows, raster_.width,
                                ctx.clip.left, ctx.clip.top, ctx.clip.right, ctx.clip.bottom};
    const auto& v = cmd.vertices[0];
    switch (handler) {
    case RD_CLEAR: {
        rd_raster_clear(&target, cmd.payload, cmd.shading_word);
        return true;
    }
    case RD_POINT: {
        rd_raster_point(ctx.framebuffer.data(), page.data(), raster_.rows,
                        raster_clip_left_fixed, raster_clip_top_bound, raster_clip_right_bound - 1,
                        raster_clip_bottom_bound - 1, v.x, v.y, cmd.payload, cmd.shading_word, cmd.opcode == 2);
        return true;
    }
    case RD_LINE: {
        const auto& b = cmd.vertices[1];
        rd_raster_line(&target, cmd.opcode, v.x, v.y, b.x, b.y, cmd.payload, cmd.shading_word,
                       cmd.line_attributes.data());
        return true;
    }
    case RD_TRIANGLE: {
        const auto& [a, b, c] = cmd.vertices;
        const i32 xy[] = {a.x, a.y, b.x, b.y, c.x, c.y};
        rd_raster_triangle(&target, raster_.reciprocals.data(), cmd.opcode, xy,
                           cmd.vertex_shades.data(), cmd.payload, cmd.shading_word);
        return true;
    }
    default: return false;
    }
}

bool LisaSystem::submit(const LisaRasterContext& ctx, std::span<const LisaRasterCommand> packets,
                        bool indexed) {
    if (!begin_raster(ctx)) return false;
    struct Queue {
        LisaSystem& system;
        const LisaRasterContext& frame;
        std::span<const LisaRasterCommand> packets;
        bool indexed;
        std::size_t position = 0;
        const LisaRasterCommand* current = nullptr;
    } q{*this, ctx, packets, indexed};
    const RdRasterQueue queue{&q, [](void* data) -> const u32* {
        auto& q = *static_cast<Queue*>(data);
        const auto& indices = q.system.draw_commands;
        if (q.position == (q.indexed ? indices.size() : q.packets.size())) return nullptr;
        const auto index = q.indexed ? indices[q.position] : q.position;
        ++q.position;
        // Invalid indices must fail dispatch, never act as a list terminator.
        static constexpr u32 invalid = ~0u;
        if (index >= q.packets.size()) return &invalid;
        q.current = &q.packets[index];
        return &q.current->opcode;
    }, [](void* data, RdRasterHandler handler) -> int {
        auto& q = *static_cast<Queue*>(data);
        return q.system.draw_packet(q.frame, *q.current, handler);
    }};
    return rd_race_execute(&queue) == 0;
}

bool LisaSystem::execute_raster_commands(const LisaRasterContext& ctx) {
    return submit(ctx, raster_packet_storage, true);
}

bool LisaSystem::execute_raster_commands(const LisaRasterContext& ctx,
                                         std::span<const LisaRasterCommand> packets) {
    return submit(ctx, packets, false);
}

bool LisaSystem::execute_immediate(const LisaRasterContext& ctx) {
    const auto& packet = immediate_packet;
    LisaRasterCommand cmd{};
    cmd.opcode = packet[0];
    if (cmd.opcode == 0) {
        cmd.payload = packet[1];
        cmd.shading_word = packet[2];
    } else if (cmd.opcode == 1 || cmd.opcode == 11) {
        cmd.vertices[0] = {i32(packet[1]), i32(packet[2]), 0};
        if (cmd.opcode == 11) cmd.vertices[1] = {i32(packet[4]), i32(packet[5]), 0};
        const int color = cmd.opcode == 11 ? 7 : 4;
        cmd.payload = packet[color];
        cmd.shading_word = packet[color + 1];
    } else return false;
    buckets_pending_ = false;
    raster_packet_storage.assign(1, cmd);
    draw_commands.assign(1, 0);
    return execute_raster_commands(ctx);
}

bool LisaSystem::reset_scene(const LisaRasterContext& ctx) {
    rd_scene_reset(immediate_packet.data());
    return execute_immediate(ctx);
}

bool LisaSystem::draw_immediate_point(const LisaRasterContext& ctx, i32 x, i32 y, u32 color) {
    rd_immediate_point(immediate_packet.data(), x, y, color);
    return execute_immediate(ctx);
}

bool LisaSystem::draw_immediate_line(const LisaRasterContext& ctx, i32 x1, i32 y1, i32 x2, i32 y2, u32 color) {
    rd_immediate_line(immediate_packet.data(), x1, y1, x2, y2, color);
    return execute_immediate(ctx);
}

bool LisaSystem::mirror_viewport(const LisaRasterContext& ctx) {
    const auto [left, top, right, bottom] = ctx.clip;
    if (!valid_frame(ctx)) return false;
    rd_mirror_view(ctx.framebuffer.data(), raster_.width, left, top, right + 1, bottom + 1);
    return true;
}
} // namespace rd::gfx
