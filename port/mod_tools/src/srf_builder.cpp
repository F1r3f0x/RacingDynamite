#include <rd/mod_tools/srf_builder.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace rd::mod_tools {
namespace {

constexpr i32 kGridCellsX = 200;
constexpr i32 kGridCellsZ = 200;
constexpr i32 kCellSize = 512;
constexpr i32 kGridStride = 101;
constexpr i32 kWorldOffset = 25600;

constexpr i64 floor_div(i64 a, i64 b) noexcept {
    i64 q = a / b;
    const i64 r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

i32 menu_div16(i32 dx, i32 dz) noexcept {
    if (dz == 0) return 0;
    const i64 num = static_cast<i64>(dx) * 65536ll;
    return static_cast<i32>(num / static_cast<i64>(dz));
}

bool cell_accepts_node(const formats::SrfTriangle& node, i32 cell_x, i32 cell_z, i32 cell_w,
                       i32 cell_h) noexcept {
    i32 span = static_cast<i32>(node.flags_dz);
    const i32 origin_z = node.z_base;
    const i32 limit = static_cast<i32>(static_cast<u32>(cell_z) + static_cast<u32>(cell_h));
    const i32 end = static_cast<i32>(static_cast<u32>(origin_z) + static_cast<u32>(span));

    if (span > 0) {
        if (limit < origin_z || end < cell_z) return false;
        if (end >= limit) {
            span = static_cast<i32>(static_cast<u32>(cell_h) - static_cast<u32>(origin_z) +
                                    static_cast<u32>(cell_z));
        }
        i32 slope = node.slope1;
        i32 delta = (slope < 0) ? span
                    : (origin_z > cell_z)
                        ? 0
                        : static_cast<i32>(static_cast<u32>(origin_z) - static_cast<u32>(cell_z));
        i32 edge = static_cast<i32>(static_cast<u32>(delta) * static_cast<u32>(slope)) >> 16;
        edge = static_cast<i32>(static_cast<u32>(edge) + static_cast<u32>(node.x_base));
        if (static_cast<i32>(static_cast<u32>(cell_x) + static_cast<u32>(cell_w)) < edge) {
            return false;
        }
        slope = node.slope2;
        delta = (slope > 0) ? span
                : (origin_z > cell_z)
                    ? 0
                    : static_cast<i32>(static_cast<u32>(origin_z) - static_cast<u32>(cell_z));
        edge = static_cast<i32>(static_cast<u32>(delta) * static_cast<u32>(slope)) >> 16;
        if (static_cast<i32>(static_cast<u32>(edge) + static_cast<u32>(node.x_base)) < cell_x) {
            return false;
        }
        return true;
    }

    if (end > limit || origin_z < cell_z) return false;
    if (end < cell_z) {
        span = static_cast<i32>(static_cast<u32>(cell_z) - static_cast<u32>(origin_z));
    }
    i32 slope = node.slope1;
    i32 delta = (slope > 0) ? span
                : (limit > origin_z)
                    ? 0
                    : static_cast<i32>(static_cast<u32>(cell_h) - static_cast<u32>(origin_z) +
                                       static_cast<u32>(cell_z));
    i32 edge = static_cast<i32>(static_cast<u32>(delta) * static_cast<u32>(slope)) >> 16;
    edge = static_cast<i32>(static_cast<u32>(edge) + static_cast<u32>(node.x_base));
    if (static_cast<i32>(static_cast<u32>(cell_x) + static_cast<u32>(cell_w)) < edge) {
        return false;
    }
    slope = node.slope2;
    delta = (slope < 0) ? span
            : (limit > origin_z)
                ? 0
                : static_cast<i32>(static_cast<u32>(cell_h) - static_cast<u32>(origin_z) +
                                   static_cast<u32>(cell_z));
    edge = static_cast<i32>(static_cast<u32>(delta) * static_cast<u32>(slope)) >> 16;
    if (static_cast<i32>(static_cast<u32>(edge) + static_cast<u32>(node.x_base)) < cell_x) {
        return false;
    }
    return true;
}

} // namespace

bool build_srf_grid(const formats::PlcFile& recentered_plc, std::span<const u8> recentered_msh,
                    formats::SrfFile& out) {
    out = formats::SrfFile{};
    out.grid_cells_x = kGridCellsX;
    out.grid_cells_z = kGridCellsZ;
    out.cell_size_z = kCellSize;
    out.cell_size_x = kCellSize;
    out.grid_stride_x = kGridStride;
    out.grid_stride_z = kGridStride;

    const std::size_t cell_count = static_cast<std::size_t>(kGridStride) * kGridStride;
    std::vector<std::vector<i32>> cell_t1(cell_count);
    std::vector<std::vector<i32>> cell_t2(cell_count);
    out.triangles.reserve(recentered_plc.objects.size() * 64u);

    // Match scene.cpp pass == 0 slot ordering (0-based index among tag < 100 placements).
    i32 lisa_slot = 0;
    formats::MshSubmesh sub{};
    for (const auto& po : recentered_plc.objects) {
        if (po.model_type >= 100) continue;
        const i32 slot = lisa_slot++;
        if (po.submesh_offset < 0) continue;
        if (!formats::parse_msh_submesh(recentered_msh, static_cast<u32>(po.submesh_offset), sub)) {
            return false;
        }
        const i32 off_x =
            static_cast<i32>(static_cast<u32>(po.pos_x) + static_cast<u32>(kWorldOffset));
        const i32 off_z =
            static_cast<i32>(static_cast<u32>(po.pos_z) + static_cast<u32>(kWorldOffset));
        const i32 vcount = static_cast<i32>(sub.vertices.size());

        for (std::size_t p = 0; p < sub.polygons.size(); ++p) {
            const auto& poly = sub.polygons[p];
            if (poly.vi0 >= sub.vertices.size() || poly.vi1 >= sub.vertices.size() ||
                poly.vi2 >= sub.vertices.size()) {
                continue;
            }
            const formats::MshVertex* top = &sub.vertices[poly.vi0];
            const formats::MshVertex* middle = &sub.vertices[poly.vi1];
            const formats::MshVertex* bottom = &sub.vertices[poly.vi2];
            if (top->z > middle->z) std::swap(top, middle);
            if (middle->z > bottom->z) std::swap(middle, bottom);
            if (top->z > middle->z) std::swap(top, middle);

            const std::size_t poly_word_off_raw =
                (8u + static_cast<std::size_t>(vcount) * 12u + p * 44u) >> 2;
            if (poly_word_off_raw > std::numeric_limits<u16>::max()) {
                return false;
            }
            const u16 poly_word_off = static_cast<u16>(poly_word_off_raw);

            for (int lower = 0; lower < 2; ++lower) {
                const formats::MshVertex* start = lower ? middle : top;
                const formats::MshVertex* end = lower ? bottom : middle;
                const formats::MshVertex* tip = lower ? bottom : top;
                if (start->z == end->z) continue;

                const i64 dz_mid_tip = static_cast<i64>(middle->z) - static_cast<i64>(tip->z);
                if (dz_mid_tip < std::numeric_limits<i16>::min() ||
                    dz_mid_tip > std::numeric_limits<i16>::max()) {
                    return false;
                }

                i32 first = menu_div16(end->x - start->x, end->z - start->z);
                i32 second = menu_div16(bottom->x - top->x, bottom->z - top->z);
                if (lower ? (first < second) : (first > second)) {
                    std::swap(first, second);
                }

                formats::SrfTriangle node{};
                node.x_base = static_cast<i32>(static_cast<u32>(tip->x) + static_cast<u32>(off_x));
                node.z_base = static_cast<i32>(static_cast<u32>(tip->z) + static_cast<u32>(off_z));
                node.slope1 = first;
                node.slope2 = second;
                node.flags_dz = static_cast<i16>(dz_mid_tip);
                node.poly_offset = static_cast<i16>(poly_word_off);
                node.v_ptr = 42 * slot;

                const i32 tri_idx = static_cast<i32>(out.triangles.size());
                out.triangles.push_back(node);

                // Stamp only into the 512x512 cells overlapping the full triangle XZ AABB.
                const i64 min_wx =
                    static_cast<i64>(std::min({top->x, middle->x, bottom->x})) + off_x;
                const i64 max_wx =
                    static_cast<i64>(std::max({top->x, middle->x, bottom->x})) + off_x;
                const i64 min_wz =
                    static_cast<i64>(std::min({top->z, middle->z, bottom->z})) + off_z;
                const i64 max_wz =
                    static_cast<i64>(std::max({top->z, middle->z, bottom->z})) + off_z;

                const i32 c0 = static_cast<i32>(
                    std::clamp<i64>(floor_div(min_wx, kCellSize) - 1, 0, kGridStride - 1));
                const i32 c1 = static_cast<i32>(
                    std::clamp<i64>(floor_div(max_wx, kCellSize) + 1, 0, kGridStride - 1));
                const i32 r0 = static_cast<i32>(
                    std::clamp<i64>(floor_div(min_wz, kCellSize) - 1, 0, kGridStride - 1));
                const i32 r1 = static_cast<i32>(
                    std::clamp<i64>(floor_div(max_wz, kCellSize) + 1, 0, kGridStride - 1));

                const bool positive = (static_cast<i32>(node.flags_dz) > 0);
                for (i32 row = r0; row <= r1; ++row) {
                    const i32 cz = row * kCellSize;
                    for (i32 col = c0; col <= c1; ++col) {
                        const i32 cx = col * kCellSize;
                        if (cell_accepts_node(node, cx, cz, kCellSize, kCellSize)) {
                            const std::size_t ci =
                                static_cast<std::size_t>(row) * kGridStride + static_cast<std::size_t>(col);
                            if (positive) {
                                cell_t2[ci].push_back(tri_idx);
                            } else {
                                cell_t1[ci].push_back(tri_idx);
                            }
                        }
                    }
                }
            }
        }
    }

    out.cells.resize(cell_count);
    for (std::size_t ci = 0; ci < cell_count; ++ci) {
        auto& cell = out.cells[ci];
        if (!cell_t1[ci].empty()) {
            if (cell_t1[ci].size() > static_cast<std::size_t>(std::numeric_limits<i16>::max())) {
                return false;
            }
            cell.table1_offset = static_cast<i32>(out.table1_indices.size() * 4u);
            cell.table1_count = static_cast<i16>(cell_t1[ci].size());
            out.table1_indices.insert(out.table1_indices.end(), cell_t1[ci].begin(),
                                      cell_t1[ci].end());
        }
        if (!cell_t2[ci].empty()) {
            if (cell_t2[ci].size() > static_cast<std::size_t>(std::numeric_limits<i16>::max())) {
                return false;
            }
            cell.table2_offset = static_cast<i32>(out.table2_indices.size() * 4u);
            cell.table2_count = static_cast<i16>(cell_t2[ci].size());
            out.table2_indices.insert(out.table2_indices.end(), cell_t2[ci].begin(),
                                      cell_t2[ci].end());
        }
    }
    out.triangle_count = static_cast<i32>(out.triangles.size());
    out.table1_count = static_cast<i32>(out.table1_indices.size());
    out.table2_count = static_cast<i32>(out.table2_indices.size());
    return true;
}

} // namespace rd::mod_tools
