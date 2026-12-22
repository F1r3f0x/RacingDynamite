#include <rd/core/gfx/lisa/lisa_packets.h>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>

namespace rd::gfx {
namespace {

i32 area(const std::array<i32, 6>& coordinates) {
    const auto [a, b, c, d, e, f] = coordinates;
    return i32(u32((d >> 8) + (f >> 8)) * ((e >> 8) - (c >> 8)) +
               u32((b >> 8) + (f >> 8)) * ((a >> 8) - (e >> 8)) +
               u32((b >> 8) + (d >> 8)) * ((c >> 8) - (a >> 8)));
}

u32 select_mip(const LisaRasterCommand& triangle, bool adaptive) {
    const auto& [a, b, c] = triangle.vertices;
    auto magnitude = [](i32 n) { return n < 0 ? i32(0u - n) : n; };
    const i32 screen = magnitude(i32(u32(area({a.x, a.y, b.x, b.y, c.x, c.y})) * 3) >> 1);
    const i32 texture = magnitude(area(triangle.uv));
    if (screen > texture) return 0;
    if (i32(u32(screen) * 4) > texture) return 1;
    if (adaptive && i32(u32(screen) * 16) <= texture) return 3;
    return 2;
}

} // namespace

std::span<const u8> LisaSystem::texture_page(const LisaRasterCommand& t) const {
    if (t.sheet >= textures.sheets.size()) return {};
    const auto& sheet = textures.sheets[t.sheet];
    const auto pixels =
        t.expanded_slot < 0 ? sheet.mip_level(t.mip) : sheet.expanded_plane(t.expanded_slot);
    if (t.page_offset >= pixels.size()) return {};
    // The last page of a retail bank can be shorter than 64 KiB.
    return pixels.subspan(t.page_offset, std::min<std::size_t>(65536, pixels.size() - t.page_offset));
}

bool LisaSystem::triangle_visible(const LisaRasterCommand& t, int shift) const {
    const auto& [a, b, c] = t.vertices;
    if (std::max({a.x, b.x, c.x}) < raster_clip_left_fixed ||
        std::min({a.x, b.x, c.x}) > raster_clip_right_bound ||
        std::max({a.y, b.y, c.y}) < raster_clip_top_bound ||
        std::min({a.y, b.y, c.y}) > raster_clip_bottom_bound)
        return false;
    // Textured batches downshift first. Flat, shaded and shadow triangles
    // instead multiply full 24.8 coordinates with 32-bit wraparound.
    const u32 cross = (u32(b.y >> shift) - (a.y >> shift)) * (u32(c.x >> shift) - (b.x >> shift)) +
                      (u32(c.y >> shift) - (b.y >> shift)) * (u32(a.x >> shift) - (b.x >> shift));
    return (i32(cross) ^ (mirrored_ ? -1 : 0)) > 0;
}

bool LisaSystem::emit_primitive(LisaRasterCommand t, u32 header, i16 material, BinaryReader& reader) {
    const u8 opcode = u8(header);
    auto& [a, b, c] = t.vertices;
    i32 depth = 0;
    switch (opcode) {
    case 1:
    case 2:
    case 11:
    case 12:
    case 13: {
        u32 payload[3]{}, packet[10]{};
        const int count = opcode == 13 ? 3 : 1;
        for (int i = 0; i < count; ++i)
            if (!reader.read_u32_le(payload[i])) return false;
        const u32 xyz[] = {u32(a.x), u32(a.y), u32(a.depth), u32(b.x), u32(b.y), u32(b.depth)};
        if (!rd_emit_primitive(header, material, xyz, payload, u32(LisaLookup::active_shade), packet, &depth))
            return true;
        t.opcode = packet[0];
        t.payload = opcode == 1 ? packet[4] : opcode == 2 ? packet[3] : packet[7];
        if (opcode == 2) t.lookup = LisaLookup(packet[4]);
        if (opcode == 13) t.lookup = LisaLookup::active_shade;
        t.shading_word = opcode == 1 ? packet[5] : packet[8];
        t.line_attributes = {packet[8], packet[9]};
        break;
    }
    case 7:
    case 8:
    case 15:
    case 16:
    case 18:
    case 19:
    case 20:
    case 22:
    case 23: {
        const RdSceneView view{raster_clip_left_fixed, raster_clip_top_bound, raster_clip_right_bound,
                               raster_clip_bottom_bound, camera.projection_scale_y, mirrored_ ? ~0u : 0u,
                               u32(LisaLookup::active_shade), u32(LisaLookup::shade),
                               u32(LisaLookup::transparency), camera.render_pass_options[8]};
        const i32 xyz[] = {a.x, a.y, a.depth, b.x, b.y, b.depth, c.x, c.y, c.depth};
        u32 payload[7]{}, packet[18]{};
        const bool billboard = opcode == 7 || opcode == 8;
        const bool blend = opcode == 18 || opcode == 19 || opcode == 22 || opcode == 23;
        for (int i = 0; i < (billboard || blend ? 7 : 1); ++i)
            if (!reader.read_u32_le(payload[i])) return false;
        if (!rd_emit_scene(&view, header, material, xyz, payload, packet, &depth)) return true;
        t.opcode = packet[0];
        if (billboard) {
            a.x = i32(packet[3]);
            a.y = i32(packet[4]);
            t.half_u = i32(packet[5]);
            t.half_v = i32(packet[6]);
            std::copy_n(packet + 7, 4, t.uv.begin());
            t.page_offset = packet[11];
            if (texture_page(t).empty()) return false;
            t.lookup = LisaLookup(packet[12]);
            t.width = i32(packet[13]);
            t.height = i32(packet[16]);
        } else if (blend) {
            if (t.opcode == 21) {
                for (int i = 0; i < 3; ++i) t.vertices[i].depth = i32(packet[4 + i*3]);
                std::copy_n(packet + 11, 6, t.uv.begin());
                t.page_offset = packet[1];
                t.lookup = LisaLookup(packet[17]);
            } else {
                std::copy_n(payload, 6, t.uv.begin());
                t.page_offset = packet[8];
                t.lookup = LisaLookup(packet[9]);
            }
            if (texture_page(t).empty()) return false;
        } else if (opcode == 20) {
            t.payload = packet[7];
            t.lookup = LisaLookup(packet[8]);
        } else if (opcode == 16) {
            t.vertex_shades = {packet[4], packet[8], packet[12]};
            t.payload = packet[13];
        } else {
            t.payload = packet[10];
            t.shading_word = packet[11];
        }
        break;
    }
    default: return false;
    }
    t.bucket = std::max(0, depth);
    raster_packet_storage.push_back(t);
    return true;
}

bool LisaSystem::emit_textured_triangle(LisaRasterCommand t, u32 header, i16 material, bool adaptive) {
    const auto& [a, b, c] = t.vertices;
    const i32 sum = i32(u32(a.depth) + b.depth + c.depth);
    if (sum <= 600 || !triangle_visible(t, 4)) return true;
    const i32 depth = sum >> 4;
    const u8 opcode = u8(header);
    const bool eligible = material < 100 || material == 200 || (material >= 300 && material <= 302);
    const bool adaptive_extended = opcode == 21 && adaptive;
    const bool perspective = (camera.render_pass_options[8] || adaptive_extended) && eligible && depth <= 720;
    if (t.sheet >= textures.sheets.size()) return false;
    const auto& sheet = textures.sheets[t.sheet];
    t.opcode = perspective ? 20 : 17;
    if (textures.mip_batches()) t.mip = select_mip(t, adaptive);
    if (adaptive && sheet.expanded() && !t.mip) {
        const i32 column = t.uv[0] >> 14, row = t.uv[1] >> 14;
        if (column < 0 || column >= 4 || row < 0 || row >= 4) return false;
        t.expanded_slot = column * 4;
        t.page_offset = (t.page_offset + (u32(row) << 14)) << 2;
        if (perspective) {
            for (auto& uv : t.uv)
                uv = (uv & 0x3fff) << 2;
        } else
            t.opcode = 22;
    }
    if (texture_page(t).empty()) return false;
    if (perspective && depth > 480) {
        const i32 mean = sum / 3;
        const f64 factor = f32(f64(720 - depth) * 0.004166666883975267f);
        for (auto& v : t.vertices)
            v.depth = mean + i32((v.depth - mean) * factor);
    }
    i32 bias = opcode >= 21 ? 80 : 0;
    if (material >= 100) bias += material == 210 ? 84 : 92;
    t.bucket = std::clamp(depth - bias, 0, 5999);
    raster_packet_storage.push_back(t);
    return true;
}

bool LisaSystem::render_visible_submeshes() {
    raster_packet_storage.clear();
    draw_commands.clear();
    camera.depth_command_count = camera.secondary_command_count = 0;
    buckets_pending_ = false;
    auto fail = [&] {
        raster_packet_storage.clear();
        return false;
    };
    // Lisa_SelectScenePolygonHandlers runs before the first mesh binding.
    const bool adaptive = textures.adaptive_batches();
    for (const auto& sub : visible_submeshes) {
        const auto* obj = lookup(sub.object);
        if (!obj || sub.first_vertex > vertices.size() ||
            sub.vertex_count > vertices.size() - sub.first_vertex)
            return fail();
        BinaryReader reader(obj->binding.mesh);
        u32 vertex_count_in_mesh, polygon_count_in_mesh;
        if (!reader.read_u32_le(vertex_count_in_mesh) || vertex_count_in_mesh != sub.vertex_count ||
            !reader.read_u32_le(polygon_count_in_mesh) || polygon_count_in_mesh != sub.polygon_count ||
            !reader.skip(std::size_t(sub.vertex_count) * 12))
            return fail();
        bool extended_run = false;
        for (u32 i = 0; i < sub.polygon_count; ++i) {
            u32 header;
            if (!reader.read_u32_le(header)) return fail();
            const u8 opcode = u8(header);
            int vertex_count;
            switch (opcode) {
            case 1:
            case 2:
            case 7:
            case 8: vertex_count = 1; break;
            case 11:
            case 12:
            case 13: vertex_count = 2; break;
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23: vertex_count = 3; break;
            default:
                if (opcode >= 24) return fail();
                vertex_count = 0;
            }
            if (!vertex_count) break; // Lisa_StopScenePolygons
            LisaRasterCommand packet;
            packet.sheet = obj->binding.texture_sheet;
            for (int j = 0; j < vertex_count; ++j) {
                u32 index;
                if (!reader.read_u32_le(index) || index >= sub.vertex_count) return fail();
                packet.vertices[j] = vertices[sub.first_vertex + index];
            }
            // The adaptive handler at slot 21 consumes consecutive 17s itself.
            // They keep its 80-bucket bias even if the first triangle was culled.
            if (opcode != 17) extended_run = opcode == 21 && adaptive;
            if (extended_run) header = 21;
            const auto material = i16(obj->binding.option_a);
            if (opcode != 17 && opcode != 21) {
                if (!emit_primitive(packet, header, material, reader)) return fail();
            } else {
                for (auto& coord : packet.uv)
                    if (!reader.read_i32_le(coord)) return fail();
                if (!reader.read_u32_le(packet.page_offset) ||
                    !emit_textured_triangle(packet, header, material, adaptive))
                    return fail();
            }
        }
    }
    camera.depth_command_count = i32(raster_packet_storage.size());
    buckets_pending_ = true;
    return true;
}

void LisaSystem::flatten_depth_buckets() {
    draw_commands.clear();
    if (!buckets_pending_) return;
    // Prefix ends allow decrementing on insertion, equivalent to traversing
    // head-inserted lists from bucket 5999 down to zero.
    std::array<u32, 6000> ends{};
    for (const auto& t : raster_packet_storage) {
        if (u32(t.bucket) >= ends.size()) {
            buckets_pending_ = false;
            return;
        }
        ++ends[t.bucket];
    }
    for (int i = 5998; i >= 0; --i)
        ends[i] += ends[i + 1];
    draw_commands.resize(raster_packet_storage.size());
    for (u32 i = 0; i < raster_packet_storage.size(); ++i)
        draw_commands[--ends[raster_packet_storage[i].bucket]] = i;
    buckets_pending_ = false;
}

bool LisaSystem::render_scene(LisaViewport viewport) {
    raster_clip_left_fixed = i32(u32(viewport.left) << 8);
    raster_clip_top_bound = i32(u32(viewport.top) << 8);
    raster_clip_right_bound = i32((u32(viewport.right) + 1) << 8);
    raster_clip_bottom_bound = i32((u32(viewport.bottom) + 1) << 8);
    const auto& pass = camera.render_pass_options;
    if (pass[0]) update_camera_orientation();
    if (pass[1]) collect_visible_objects();
    if (pass[2] && !transform_vertices()) {
        draw_commands.clear();
        raster_packet_storage.clear();
        buckets_pending_ = false;
        camera.depth_command_count = 0;
        return false;
    }
    if (pass[6] && !render_visible_submeshes()) return false;
    if (pass[7]) flatten_depth_buckets();
    return true;
}

} // namespace rd::gfx
