#include <rd/mod_tools/track_serializers.hpp>

#include <rd/core/foundation/chunk_reader.hpp>

namespace rd::mod_tools {

std::vector<u8> save_msh_file(std::span<const formats::MshSubmesh> submeshes,
                              std::vector<i32>& out_dword_offsets) {
    out_dword_offsets.clear();
    out_dword_offsets.reserve(submeshes.size());
    std::size_t total_bytes = 0;
    for (const auto& sm : submeshes) {
        total_bytes += 8u + sm.vertices.size() * 12u + sm.polygons.size() * 44u;
    }
    std::vector<u8> bytes(total_bytes);
    BinaryWriter w(bytes);
    std::size_t byte_pos = 0;
    for (const auto& sm : submeshes) {
        out_dword_offsets.push_back(static_cast<i32>(byte_pos / 4u));
        w.write_i32_le(static_cast<i32>(sm.vertices.size()));
        w.write_i32_le(static_cast<i32>(sm.polygons.size()));
        for (const auto& v : sm.vertices) {
            w.write_i32_le(v.x);
            w.write_i32_le(v.y);
            w.write_i32_le(v.z);
        }
        for (const auto& p : sm.polygons) {
            w.write_u32_le(p.header);
            w.write_u32_le(p.vi0);
            w.write_u32_le(p.vi1);
            w.write_u32_le(p.vi2);
            w.write_i32_le(p.tu0);
            w.write_i32_le(p.tv0);
            w.write_i32_le(p.tu1);
            w.write_i32_le(p.tv1);
            w.write_i32_le(p.tu2);
            w.write_i32_le(p.tv2);
            w.write_u32_le(p.page_offset);
        }
        byte_pos += 8u + sm.vertices.size() * 12u + sm.polygons.size() * 44u;
    }
    return bytes;
}

std::vector<u8> save_plc_file(const EditableTrackDocument& doc,
                              std::span<const i32> submesh_dword_offsets) {
    const std::size_t n = doc.placements.size();
    std::vector<u8> bytes(4u + n * 20u);
    BinaryWriter w(bytes);
    w.write_u32_le(static_cast<u32>(n));
    for (const auto& p : doc.placements) {
        const i32 off = (p.submesh_index >= 0 &&
                         static_cast<std::size_t>(p.submesh_index) < submesh_dword_offsets.size())
                            ? submesh_dword_offsets[static_cast<std::size_t>(p.submesh_index)]
                            : 0;
        w.write_i32_le(off);
        w.write_i32_le(p.pack_model_type());
        w.write_i32_le(p.pos_x);
        w.write_i32_le(p.pos_y);
        w.write_i32_le(p.pos_z);
    }
    return bytes;
}

std::vector<u8> save_tri_file(std::span<const formats::TriChunk> chunks) {
    std::vector<u8> bytes(4u + chunks.size() * 500u, 0u);
    detail::write_le_raw<u32>(bytes.data(), static_cast<u32>(chunks.size()));
    for (std::size_t i = 0; i < chunks.size(); ++i) {
        const std::size_t base = 4u + i * 500u;
        bytes[base + 0u] = chunks[i].tag;
        detail::write_le_raw<i16>(bytes.data() + base + 1u, chunks[i].rail0_vertex);
        detail::write_le_raw<i16>(bytes.data() + base + 23u, chunks[i].rail1_vertex);
        bytes[base + 109u] = static_cast<u8>(chunks[i].split);
    }
    return bytes;
}

std::vector<u8> save_pos_file(u32 plc_object_count, std::span<const formats::PosTrack> tracks) {
    std::size_t data_bytes = 0;
    for (const auto& tr : tracks) {
        if (tr.object_index >= plc_object_count || tr.frames.empty()) continue;
        data_bytes += 8u + tr.frames.size() * 24u;
    }
    const std::size_t table_bytes = static_cast<std::size_t>(plc_object_count) * 4u;
    std::vector<u8> bytes(table_bytes + data_bytes, 0u);

    // Default every offset to -1 (no animation track).
    for (u32 i = 0; i < plc_object_count; ++i) {
        detail::write_le_raw<i32>(bytes.data() + static_cast<std::size_t>(i) * 4u, -1);
    }

    std::size_t cursor = table_bytes;
    for (const auto& tr : tracks) {
        if (tr.object_index >= plc_object_count || tr.frames.empty()) continue;
        const i64 rel_dwords = static_cast<i64>(cursor / 4u) - static_cast<i64>(tr.object_index);
        detail::write_le_raw<i32>(bytes.data() + static_cast<std::size_t>(tr.object_index) * 4u,
                                  static_cast<i32>(rel_dwords));
        BinaryWriter w(std::span<u8>(bytes).subspan(cursor));
        w.write_i32_le(static_cast<i32>(tr.frames.size()));
        w.write_i32_le(tr.current_frame);
        for (const auto& kf : tr.frames) {
            w.write_i32_le(kf.pos_x);
            w.write_i32_le(kf.pos_y);
            w.write_i32_le(kf.pos_z);
            w.write_i32_le(kf.rot_x);
            w.write_i32_le(kf.rot_y);
            w.write_i32_le(kf.rot_z);
        }
        cursor += 8u + tr.frames.size() * 24u;
    }
    return bytes;
}

} // namespace rd::mod_tools
