#ifndef RD_CORE_FORMATS_TRACK_FORMATS_HPP
#define RD_CORE_FORMATS_TRACK_FORMATS_HPP

#include <array>
#include <rd/core/types.hpp>
#include <span>
#include <vector>

namespace rd::formats {

struct MshVertex {
    i32 x = 0;
    i32 y = 0;
    i32 z = 0;
};

struct MshPolygon {
    u32 header = 0;
    u32 vi0 = 0, vi1 = 0, vi2 = 0;
    i32 tu0 = 0, tv0 = 0;
    i32 tu1 = 0, tv1 = 0;
    i32 tu2 = 0, tv2 = 0;
    u32 page_offset = 0;

    u8 opcode() const noexcept { return static_cast<u8>(header & 0xFFu); }
};

struct MshSubmesh {
    std::vector<MshVertex> vertices;
    std::vector<MshPolygon> polygons;
};

bool parse_msh_submesh(std::span<const u8> msh_bytes, u32 dword_offset, MshSubmesh& out);

struct PlcObject {
    i32 submesh_offset = 0; // DWORD offset into paired .MSH
    i32 model_type = 0;
    i32 pos_x = 0;
    i32 pos_y = 0;
    i32 pos_z = 0;
};

struct PlcSegmentAttrs {
    i32 nibble_12_15 = 0;
    i32 byte_16_23 = 0;
    i32 byte_24_31 = 0;
    i32 archetype_id = 0;
};

struct PlcFile {
    u32 object_count = 0;
    std::vector<PlcObject> objects;
};

bool load_plc_file(std::span<const u8> data, PlcFile& out);
std::vector<PlcSegmentAttrs> unpack_plc_segments(PlcFile& plc);

struct TriChunk {
    u8 tag = 0;
    i16 rail0_vertex = 0;
    i16 rail1_vertex = 0;
    i8 split = 0;
};

struct TriFile {
    u32 ignored_header_count = 0;
    std::vector<TriChunk> chunks;
};

bool load_tri_file(std::span<const u8> data, TriFile& out);

struct SrfCell {
    i32 table2_offset = 0;
    i32 table1_offset = 0;
    i16 table1_count = 0;
    i16 table2_count = 0;
};

struct SrfTriangle {
    i32 x_base = 0;
    i32 z_base = 0;
    i32 slope1 = 0;
    i32 slope2 = 0;
    i16 flags_dz = 0;
    i16 poly_offset = 0;
    i32 v_ptr = 0;
    i32 object_index() const noexcept { return v_ptr / 42; }
};

struct SrfFile {
    i32 grid_cells_x = 0;
    i32 grid_cells_z = 0;
    i32 cell_size_z = 0;
    i32 cell_size_x = 0;
    i32 grid_stride_x = 0;
    i32 grid_stride_z = 0;
    i32 triangle_count = 0;
    i32 table1_count = 0;
    i32 table2_count = 0;
    std::vector<SrfCell> cells;
    std::vector<SrfTriangle> triangles;
    std::vector<i32> table1_indices; // divided by 24
    std::vector<i32> table2_indices; // divided by 24
};

bool load_srf_file(std::span<const u8> data, SrfFile& out);
std::vector<u8> save_srf_file(const SrfFile& grid);

struct PosKeyframe {
    i32 pos_x = 0, pos_y = 0, pos_z = 0;
    i32 rot_x = 0, rot_y = 0, rot_z = 0;
};

struct PosTrack {
    u32 object_index = 0;
    i32 frame_count = 0;
    i32 current_frame = 0;
    std::vector<PosKeyframe> frames;
};

struct PosFile {
    std::vector<i32> offsets;
    std::vector<PosTrack> tracks;
};

bool load_pos_file(std::span<const u8> data, u32 plc_object_count, PosFile& out);
void prepare_pos_cyclic_deltas(PosTrack& track) noexcept;

} // namespace rd::formats

#endif // RD_CORE_FORMATS_TRACK_FORMATS_HPP
