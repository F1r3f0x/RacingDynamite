#include <rd/core/formats/track_formats.hpp>

namespace rd::formats {

bool parse_msh_submesh(std::span<const u8> msh_bytes, u32 dword_offset, MshSubmesh& out) {
    out = MshSubmesh{};
    const std::size_t byte_off = static_cast<std::size_t>(dword_offset) * 4u;
    if (byte_off + 8u > msh_bytes.size()) {
        return false;
    }
    BinaryReader br(msh_bytes.subspan(byte_off));
    i32 vcount = 0, pcount = 0;
    if (!br.read_i32_le(vcount) || !br.read_i32_le(pcount) || vcount < 0 || pcount < 0) {
        return false;
    }
    const std::size_t need = static_cast<std::size_t>(vcount) * 12u + static_cast<std::size_t>(pcount) * 44u;
    if (need > br.remaining()) {
        return false;
    }
    out.vertices.resize(static_cast<std::size_t>(vcount));
    for (auto& v : out.vertices) {
        br.read_i32_le(v.x);
        br.read_i32_le(v.y);
        br.read_i32_le(v.z);
    }
    out.polygons.resize(static_cast<std::size_t>(pcount));
    for (auto& p : out.polygons) {
        br.read_u32_le(p.header);
        br.read_u32_le(p.vi0);
        br.read_u32_le(p.vi1);
        br.read_u32_le(p.vi2);
        br.read_i32_le(p.tu0);
        br.read_i32_le(p.tv0);
        br.read_i32_le(p.tu1);
        br.read_i32_le(p.tv1);
        br.read_i32_le(p.tu2);
        br.read_i32_le(p.tv2);
        br.read_u32_le(p.page_offset);
    }
    return true;
}

bool load_plc_file(std::span<const u8> data, PlcFile& out) {
    out = PlcFile{};
    if (data.size() < 4u) return false;
    BinaryReader br(data);
    if (!br.read_u32_le(out.object_count)) return false;
    if (data.size() != 4u + static_cast<std::size_t>(out.object_count) * 20u) {
        return false;
    }
    out.objects.resize(out.object_count);
    for (auto& obj : out.objects) {
        br.read_i32_le(obj.submesh_offset);
        br.read_i32_le(obj.model_type);
        br.read_i32_le(obj.pos_x);
        br.read_i32_le(obj.pos_y);
        br.read_i32_le(obj.pos_z);
    }
    return true;
}

std::vector<PlcSegmentAttrs> unpack_plc_segments(PlcFile& plc) {
    std::vector<PlcSegmentAttrs> attrs(plc.objects.size());
    for (std::size_t i = 0; i < plc.objects.size(); ++i) {
        const u32 raw = static_cast<u32>(plc.objects[i].model_type);
        attrs[i].nibble_12_15 = static_cast<i32>((raw >> 12) & 0x0Fu);
        attrs[i].byte_16_23 = static_cast<i32>((raw >> 16) & 0xFFu);
        attrs[i].byte_24_31 = static_cast<i32>((raw >> 24) & 0xFFu);
        attrs[i].archetype_id = static_cast<i32>(raw & 0x0FFFu);
        plc.objects[i].model_type = attrs[i].archetype_id;
    }
    return attrs;
}

bool load_tri_file(std::span<const u8> data, TriFile& out) {
    out = TriFile{};
    if (data.size() < 4u || ((data.size() - 4u) % 500u) != 0u) {
        return false;
    }
    BinaryReader br(data);
    if (!br.read_u32_le(out.ignored_header_count)) return false;
    const std::size_t count = (data.size() - 4u) / 500u;
    out.chunks.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t base = 4u + i * 500u;
        out.chunks[i].tag = data[base + 0u];
        out.chunks[i].rail0_vertex = detail::read_le_raw<i16>(data.data() + base + 1u);
        out.chunks[i].rail1_vertex = detail::read_le_raw<i16>(data.data() + base + 23u);
        out.chunks[i].split = static_cast<i8>(data[base + 109u]);
    }
    return true;
}

bool load_srf_file(std::span<const u8> data, SrfFile& out) {
    out = SrfFile{};
    if (data.size() < 36u) return false;
    BinaryReader br(data);
    if (!br.read_i32_le(out.grid_cells_x) || !br.read_i32_le(out.grid_cells_z) ||
        !br.read_i32_le(out.cell_size_z) || !br.read_i32_le(out.cell_size_x) ||
        !br.read_i32_le(out.grid_stride_x) || !br.read_i32_le(out.grid_stride_z) ||
        !br.read_i32_le(out.triangle_count) || !br.read_i32_le(out.table1_count) ||
        !br.read_i32_le(out.table2_count)) {
        return false;
    }
    if (out.cell_size_x <= 0 || out.cell_size_z <= 0 || out.grid_stride_x <= 0 || out.grid_stride_z <= 0 ||
        out.triangle_count < 0 || out.table1_count < 0 || out.table2_count < 0) {
        return false;
    }
    const std::size_t cell_count =
        static_cast<std::size_t>(out.grid_stride_x) * static_cast<std::size_t>(out.grid_stride_z);
    if (cell_count > br.remaining() / 12) return false;
    const std::size_t expected =
        36u + cell_count * 12u +
        static_cast<std::size_t>(out.triangle_count) * 24u +
        static_cast<std::size_t>(out.table1_count) * 4u +
        static_cast<std::size_t>(out.table2_count) * 4u;
    if (data.size() != expected) {
        return false;
    }

    out.cells.resize(cell_count);
    for (auto& c : out.cells) {
        br.read_i32_le(c.table2_offset);
        br.read_i32_le(c.table1_offset);
        br.read_i16_le(c.table1_count);
        br.read_i16_le(c.table2_count);
    }
    out.triangles.resize(static_cast<std::size_t>(out.triangle_count));
    for (auto& t : out.triangles) {
        br.read_i32_le(t.x_base);
        br.read_i32_le(t.z_base);
        br.read_i32_le(t.slope1);
        br.read_i32_le(t.slope2);
        br.read_i16_le(t.flags_dz);
        br.read_i16_le(t.poly_offset);
        br.read_i32_le(t.v_ptr);
    }
    out.table1_indices.resize(static_cast<std::size_t>(out.table1_count));
    for (auto& idx : out.table1_indices) {
        i32 off = 0;
        br.read_i32_le(off);
        if (off < 0 || off % 24 || off / 24 >= out.triangle_count) return false;
        idx = off / 24;
    }
    out.table2_indices.resize(static_cast<std::size_t>(out.table2_count));
    for (auto& idx : out.table2_indices) {
        i32 off = 0;
        br.read_i32_le(off);
        if (off < 0 || off % 24 || off / 24 >= out.triangle_count) return false;
        idx = off / 24;
    }
    return true;
}

// Menu_SaveSpatialGrid derives counts from the live cursors. Linux retains
// cell and object byte offsets, including unused offsets on empty cells.
// Only the two node index tables need conversion back to byte offsets.
std::vector<u8> save_srf_file(const SrfFile& grid) {
    if (grid.grid_stride_x < 0 || grid.grid_stride_z < 0 ||
        u64(grid.grid_stride_x) * grid.grid_stride_z != grid.cells.size())
        return {};
    const auto& nodes = grid.triangles;
    const auto& a = grid.table1_indices;
    const auto& b = grid.table2_indices;
    constexpr u64 max_size = 0x7fffffff;
    if (grid.cells.size() > max_size / 12 || nodes.size() > max_size / 24 ||
        a.size() > max_size / 4 || b.size() > max_size / 4)
        return {};
    const auto size = 36ull + 12ull * grid.cells.size() + 24ull * nodes.size() +
                      4ull * (a.size() + b.size());
    if (size > max_size) return {};
    std::vector<u8> bytes(size);
    BinaryWriter writer(bytes);
    for (auto word : {grid.grid_cells_x, grid.grid_cells_z, grid.cell_size_z, grid.cell_size_x,
                      grid.grid_stride_x, grid.grid_stride_z, i32(nodes.size()), i32(a.size()), i32(b.size())})
        writer.write_i32_le(word);
    for (const auto& cell : grid.cells) {
        writer.write_i32_le(cell.table2_offset);
        writer.write_i32_le(cell.table1_offset);
        writer.write_i16_le(cell.table1_count);
        writer.write_i16_le(cell.table2_count);
    }
    for (const auto& node : nodes) {
        writer.write_i32_le(node.x_base);
        writer.write_i32_le(node.z_base);
        writer.write_i32_le(node.slope1);
        writer.write_i32_le(node.slope2);
        writer.write_i16_le(node.flags_dz);
        writer.write_i16_le(node.poly_offset);
        writer.write_i32_le(node.v_ptr);
    }
    for (auto table : {&a, &b}) {
        for (auto index : *table) {
            if (std::size_t(index) >= nodes.size()) return {};
            writer.write_i32_le(index * 24);
        }
    }
    return bytes;
}

bool load_pos_file(std::span<const u8> data, u32 plc_object_count, PosFile& out) {
    out = PosFile{};
    if (static_cast<std::size_t>(plc_object_count) * 4u > data.size()) {
        return false;
    }
    BinaryReader br(data);
    out.offsets.resize(plc_object_count);
    for (u32 i = 0; i < plc_object_count; ++i) {
        if (!br.read_i32_le(out.offsets[i])) return false;
    }
    for (u32 i = 0; i < plc_object_count; ++i) {
        const i32 rel_dwords = out.offsets[i];
        if (rel_dwords == -1) continue;
        const i64 byte_off = (static_cast<i64>(i) + static_cast<i64>(rel_dwords)) * 4;
        if (byte_off < 0 || static_cast<std::size_t>(byte_off) + 8u > data.size()) {
            return false;
        }
        BinaryReader tr(data.subspan(static_cast<std::size_t>(byte_off)));
        PosTrack track{};
        track.object_index = i;
        if (!tr.read_i32_le(track.frame_count) || !tr.read_i32_le(track.current_frame) ||
            track.frame_count < 0) {
            return false;
        }
        if (static_cast<std::size_t>(track.frame_count) * 24u > tr.remaining()) {
            return false;
        }
        track.frames.resize(static_cast<std::size_t>(track.frame_count));
        for (auto& kf : track.frames) {
            tr.read_i32_le(kf.pos_x);
            tr.read_i32_le(kf.pos_y);
            tr.read_i32_le(kf.pos_z);
            tr.read_i32_le(kf.rot_x);
            tr.read_i32_le(kf.rot_y);
            tr.read_i32_le(kf.rot_z);
        }
        out.tracks.push_back(std::move(track));
    }
    return true;
}

void prepare_pos_cyclic_deltas(PosTrack& track) noexcept {
    if (track.frames.empty()) return;
    const i32 first_x = track.frames[0].pos_x;
    const i32 first_y = track.frames[0].pos_y;
    const i32 first_z = track.frames[0].pos_z;
    for (std::size_t i = 0; i < track.frames.size(); ++i) {
        const bool last = (i + 1u == track.frames.size());
        const i32 nx = last ? first_x : track.frames[i + 1u].pos_x;
        const i32 ny = last ? first_y : track.frames[i + 1u].pos_y;
        const i32 nz = last ? first_z : track.frames[i + 1u].pos_z;
        track.frames[i].pos_x = static_cast<i32>(static_cast<u32>(track.frames[i].pos_x) - static_cast<u32>(nx));
        track.frames[i].pos_y = static_cast<i32>(static_cast<u32>(track.frames[i].pos_y) - static_cast<u32>(ny));
        track.frames[i].pos_z = static_cast<i32>(static_cast<u32>(track.frames[i].pos_z) - static_cast<u32>(nz));
    }
}

} // namespace rd::formats
