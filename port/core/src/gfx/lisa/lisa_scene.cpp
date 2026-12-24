#include <rd/core/foundation/random.hpp>
#include <rd/core/gfx/lisa/lisa_scene.h>
#include <rd/core/gfx/lisa/lisa_packets.h>
#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>

namespace rd::gfx {
std::span<const u8> LisaSystem::texture_page(const LisaRasterCommand& t) const {
    if (t.sheet >= textures.sheets.size()) return {};
    const auto& sheet = textures.sheets[t.sheet];
    const auto pixels =
        t.expanded_slot < 0 ? sheet.mip_level(t.mip) : sheet.expanded_plane(t.expanded_slot);
    if (t.page_offset >= pixels.size()) return {};
    // The last page of a retail bank can be shorter than 64 KiB.
    return pixels.subspan(t.page_offset, std::min<std::size_t>(65536, pixels.size() - t.page_offset));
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
    t.bucket = std::max<i32>(0, depth);
    raster_packet_storage.push_back(t);
    return true;
}

bool LisaSystem::emit_textured_triangle(LisaRasterCommand t, u32 flags, i16 material) {
    auto& [a, b, c] = t.vertices;
    const i32 xyz[] = {a.x, a.y, a.depth, b.x, b.y, b.depth, c.x, c.y, c.depth};
    const RdSceneView view{raster_clip_left_fixed, raster_clip_top_bound, raster_clip_right_bound,
                           raster_clip_bottom_bound, camera.projection_scale_y, mirrored_ ? ~0u : 0u,
                           0, 0, 0, camera.render_pass_options[8]};
    const bool valid = t.sheet < textures.sheets.size();
    RdOpaque out{};
    int emitted = rd_opaque(&view, flags, material, xyz, t.uv.data(), t.page_offset,
                            valid && textures.sheets[t.sheet].expanded(), &out);
    if (!emitted) return true;
    if (!valid || emitted < 0) return false;
    t.opcode = out.opcode;
    t.mip = out.mip;
    t.expanded_slot = out.slot;
    t.page_offset = out.offset;
    t.bucket = out.bucket;
    a.depth = out.z0;
    b.depth = out.z1;
    c.depth = out.z2;
    std::copy_n(out.uv, 6, t.uv.begin());
    if (texture_page(t).empty()) return false;
    raster_packet_storage.push_back(t);
    return true;
}

bool LisaSystem::render_visible_submeshes() {
    raster_packet_storage.clear();
    draw_commands.clear();
    const auto handlers = rd_select_handlers(camera.depth_bias, !textures.expansion_enabled,
                                             camera.render_pass_options[8], textures.mip_batches());
    camera.depth_command_count = handlers.primary_count;
    camera.secondary_command_count = handlers.secondary_count;
    buckets_pending_ = false;
    auto fail = [&] {
        raster_packet_storage.clear();
        return false;
    };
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
            if (opcode != 17) extended_run = opcode == 21 && (handlers.extended & RD_ADAPTIVE);
            const auto material = i16(obj->binding.option_a);
            if (opcode != 17 && opcode != 21) {
                if (!emit_primitive(packet, header, material, reader)) return fail();
            } else {
                for (auto& coord : packet.uv)
                    if (!reader.read_i32_le(coord)) return fail();
                const auto flags = opcode == 21 || extended_run ? handlers.extended : handlers.normal;
                if (!reader.read_u32_le(packet.page_offset) ||
                    !emit_textured_triangle(packet, flags, material))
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
    buckets_pending_ = false;
    std::array<u32, 6000> heads{};
    bucket_links_.resize(raster_packet_storage.size());
    for (u32 i = 0; i < raster_packet_storage.size(); ++i) {
        const auto bucket = u32(raster_packet_storage[i].bucket);
        if (bucket >= heads.size()) return;
        bucket_links_[i] = heads[bucket];
        heads[bucket] = i + 1;
    }
    draw_commands.resize(raster_packet_storage.size());
    rd_flatten_buckets(heads.data(), bucket_links_.data(), draw_commands.data());
}

void LisaSystem::finish_scene(u32& seed) {
    if (!textures.touch_iteration || sine.size() < 2700) return;
    // Windows samples the cleared bucket heads and its 32-bit sheet pointer
    // table. Never expose host addresses through the diagnostic checksum.
    static constexpr u8 cleared[6800]{};
    std::vector<RdTouchRegion> regions{
        {cleared, 6800}, {cleared, 4000}, {reinterpret_cast<const u8*>(sine.data()), 10800}};
    for (const auto& sheet : textures.sheets) {
        for (std::size_t i = 1; i < sheet.levels_.size(); ++i) {
            const auto& level = sheet.levels_[i];
            if (!level.empty()) regions.push_back({level.data(), i32(level.size())});
        }
    }
    rd_scene_finish(regions.data(), i32(regions.size()), &touch_checksum, &seed,
                    [](u32* state) { return crt_random(*state); }, &textures.touch_iteration);
}

bool LisaSystem::render_scene(LisaViewport viewport, u32* seed) {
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
    if (seed) finish_scene(*seed);
    return true;
}

} // namespace rd::gfx
