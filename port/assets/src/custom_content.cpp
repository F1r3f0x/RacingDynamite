#include <rd/assets/custom_content.hpp>

#include <rd/core/context.hpp>
#include <rd/core/formats/track_formats.hpp>

#include <array>
#include <cstdint>
#include <unordered_set>

namespace rd::assets {
namespace {

constexpr std::array<int, 7> kTrackTexPages = {16, 16, 17, 16, 17, 17, 16};
constexpr int kCarTexPages = 7;
constexpr int kMenuCarTexPages = 7;
constexpr rd::i32 kWorldOffset = 25600;
constexpr rd::i32 kMaxHeightY = 1800;
constexpr std::size_t kMaxPlcObjects = 550;
constexpr std::size_t kSpatialBudget = 1500;
constexpr std::size_t kMaxWheelDwords = 520;

bool validate_submesh_polygons(const rd::formats::MshSubmesh& sub, rd::u32 max_page_bytes,
                               std::string& error) {
    if (sub.vertices.empty()) {
        error = "submesh has zero vertices";
        return false;
    }
    for (std::size_t pi = 0; pi < sub.polygons.size(); ++pi) {
        const auto& p = sub.polygons[pi];
        if (p.vi0 >= sub.vertices.size() || p.vi1 >= sub.vertices.size() ||
            p.vi2 >= sub.vertices.size()) {
            error = "polygon " + std::to_string(pi) + " has out-of-range vertex index";
            return false;
        }
        if (p.page_offset >= max_page_bytes) {
            error = "polygon " + std::to_string(pi) + " page_offset " +
                    std::to_string(p.page_offset) + " exceeds theme texture bank";
            return false;
        }
    }
    return true;
}

} // namespace

int retail_track_tex_page_count(int base_theme) noexcept {
    if (base_theme < 0 || base_theme >= static_cast<int>(kTrackTexPages.size())) return 0;
    return kTrackTexPages[static_cast<std::size_t>(base_theme)];
}

bool validate_compiled_track(int base_theme, std::span<const std::uint8_t> plc_bytes,
                             std::span<const std::uint8_t> msh_bytes,
                             std::span<const std::uint8_t> srf_bytes,
                             std::span<const std::uint8_t> tri_bytes,
                             std::span<const std::uint8_t> pos_bytes, std::string& error,
                             CustomTrackBundle* stats_out) {
    error.clear();
    const int tex_pages = retail_track_tex_page_count(base_theme);
    if (tex_pages <= 0) {
        error = "invalid base_theme (expected 0..6)";
        return false;
    }
    const rd::u32 max_page_bytes = static_cast<rd::u32>(tex_pages) * 65536u;

    rd::TrackData track{};
    if (!rd::formats::load_plc_file(plc_bytes, track.placements) ||
        track.placements.object_count == 0) {
        error = "invalid or empty .PLC file";
        return false;
    }
    if (track.placements.object_count > kMaxPlcObjects ||
        902u + 48u + track.placements.object_count > kSpatialBudget) {
        error = ".PLC object count " + std::to_string(track.placements.object_count) +
                " exceeds vanilla budget (" + std::to_string(kMaxPlcObjects) + ")";
        return false;
    }

    // Unpack segment attributes into a local copy so raw model_type checks match road.cpp.
    track.attributes = rd::formats::unpack_plc_segments(track.placements);
    std::size_t total_polygons = 0;
    std::unordered_set<rd::u32> seen_offsets;
    rd::i32 road_pass0_count = 0;

    for (std::size_t i = 0; i < track.placements.objects.size(); ++i) {
        const auto& po = track.placements.objects[i];
        if (po.model_type < 100) ++road_pass0_count;
        if (po.model_type == 151 || (po.model_type >= 155 && po.model_type <= 199)) {
            error = "PLC #" + std::to_string(i) + " uses unsupported obstacle tag " +
                    std::to_string(po.model_type);
            return false;
        }
        if (po.pos_x < -kWorldOffset || po.pos_x >= kWorldOffset ||
            po.pos_z < -kWorldOffset || po.pos_z >= kWorldOffset) {
            error = "PLC #" + std::to_string(i) + " position outside +-25600 XZ world bounds";
            return false;
        }
        if (po.submesh_offset < 0) {
            error = "PLC #" + std::to_string(i) + " has negative .MSH submesh_offset";
            return false;
        }
        rd::formats::MshSubmesh sub{};
        const rd::u32 off = static_cast<rd::u32>(po.submesh_offset);
        if (!rd::formats::parse_msh_submesh(msh_bytes, off, sub)) {
            error = "PLC #" + std::to_string(i) + " references invalid .MSH submesh offset";
            return false;
        }
        std::string sub_err;
        if (!validate_submesh_polygons(sub, max_page_bytes, sub_err)) {
            error = "PLC #" + std::to_string(i) + ": " + sub_err;
            return false;
        }
        if (seen_offsets.insert(off).second) {
            total_polygons += sub.polygons.size();
        }
        for (const auto& v : sub.vertices) {
            const rd::i64 wx = static_cast<rd::i64>(po.pos_x) + static_cast<rd::i64>(v.x);
            const rd::i64 wz = static_cast<rd::i64>(po.pos_z) + static_cast<rd::i64>(v.z);
            if (wx < -kWorldOffset || wx >= kWorldOffset ||
                wz < -kWorldOffset || wz >= kWorldOffset) {
                error = "PLC #" + std::to_string(i) +
                        " vertex extends outside +-25600 XZ world bounds";
                return false;
            }
        }
        if (po.model_type < 100) {
            for (const auto& p : sub.polygons) {
                const rd::u32 mat = p.header >> 16;
                if (mat >= 30u) continue;
                for (rd::u32 vi : {p.vi0, p.vi1, p.vi2}) {
                    const rd::i64 ry =
                        static_cast<rd::i64>(po.pos_y) - static_cast<rd::i64>(sub.vertices[vi].y);
                    if (ry > kMaxHeightY) {
                        error = "PLC #" + std::to_string(i) +
                                " drivable surface exceeds Y=1800 reset ceiling";
                        return false;
                    }
                }
            }
        }
    }

    // Validate .POS animations against object count.
    if (!rd::formats::load_pos_file(pos_bytes, track.placements.object_count, track.animations)) {
        error = "invalid .POS file";
        return false;
    }
    for (const auto& stream : track.animations.tracks) {
        if (stream.frame_count <= 0 || stream.current_frame < 0 ||
            stream.current_frame > stream.frame_count) {
            error = ".POS animation stream has invalid frame_count/current_frame";
            return false;
        }
    }

    // Copy .MSH bytes into local TrackData so build_road_sequence() recentering never mutates
    // the caller's raw .MSH buffer.
    track.meshes.assign(msh_bytes.begin(), msh_bytes.end());
    if (!track.build_road_sequence() || track.sequence.empty()) {
        error = "failed to build valid road sequence from .PLC/.MSH";
        return false;
    }
    for (std::size_t s = 0; s < track.sequence.size(); ++s) {
        const auto& step = track.sequence[s];
        if (step.forward.placement < 0 ||
            static_cast<std::size_t>(step.forward.placement) >= track.placements.objects.size()) {
            error = "road step " + std::to_string(s) + " has out-of-range forward placement";
            return false;
        }
        if (step.alternate.placement >= 0 &&
            static_cast<std::size_t>(step.alternate.placement) >= track.placements.objects.size()) {
            error = "road step " + std::to_string(s) + " has out-of-range alternate placement";
            return false;
        }
    }

    if (!rd::formats::load_tri_file(tri_bytes, track.road) || track.road.chunks.empty() ||
        !track.build_splines()) {
        error = "invalid .TRI file or failed to build AI splines";
        return false;
    }

    if (!rd::formats::load_srf_file(srf_bytes, track.surface) ||
        track.surface.cells.size() != 10201u) {
        error = "invalid .SRF spatial surface file";
        return false;
    }
    for (const auto& tri : track.surface.triangles) {
        const rd::i32 obj_idx = tri.object_index();
        if (obj_idx < 0 || obj_idx >= road_pass0_count) {
            error = ".SRF triangle references out-of-range road placement index";
            return false;
        }
    }

    if (stats_out) {
        stats_out->plc_object_count = track.placements.object_count;
        stats_out->polygon_count = total_polygons;
        stats_out->road_step_count = track.sequence.size();
    }
    return true;
}

bool validate_compiled_car(int base_slot, std::span<const std::uint8_t> plc_bytes,
                           std::span<const std::uint8_t> msh_bytes,
                           std::span<const std::uint8_t> menucar_plc_bytes,
                           std::span<const std::uint8_t> menucar_msh_bytes, std::string& error,
                           CustomCarBundle* stats_out) {
    error.clear();
    if (base_slot < 0 || base_slot >= 11) {
        error = "invalid base_slot (expected 0..10)";
        return false;
    }
    rd::formats::PlcFile plc{};
    if (!rd::formats::load_plc_file(plc_bytes, plc) || plc.objects.size() != 5u) {
        error = "car .PLC must contain exactly 5 parts (body + 4 wheels)";
        return false;
    }

    std::array<const rd::formats::PlcObject*, 5> parts{};
    for (const auto& obj : plc.objects) {
        int part_idx = -1;
        if (obj.model_type >= 0 && obj.model_type <= 4) {
            part_idx = obj.model_type;
        } else if (obj.model_type >= base_slot * 10 && obj.model_type <= base_slot * 10 + 4) {
            part_idx = obj.model_type - base_slot * 10;
        } else {
            error = "car .PLC contains unexpected model_type " + std::to_string(obj.model_type);
            return false;
        }
        if (parts[static_cast<std::size_t>(part_idx)] != nullptr) {
            error = "car .PLC has duplicate part index " + std::to_string(part_idx);
            return false;
        }
        parts[static_cast<std::size_t>(part_idx)] = &obj;
    }
    for (int i = 0; i < 5; ++i) {
        if (!parts[static_cast<std::size_t>(i)]) {
            error = "car .PLC missing part index " + std::to_string(i);
            return false;
        }
    }

    const rd::u32 max_car_page = static_cast<rd::u32>(kCarTexPages) * 65536u;
    std::size_t body_polys = 0;
    std::size_t wheel_polys = 0;
    for (int i = 0; i < 5; ++i) {
        const auto* obj = parts[static_cast<std::size_t>(i)];
        if (obj->submesh_offset < 0) {
            error = "car part " + std::to_string(i) + " has negative submesh_offset";
            return false;
        }
        rd::formats::MshSubmesh sub{};
        if (!rd::formats::parse_msh_submesh(msh_bytes, static_cast<rd::u32>(obj->submesh_offset),
                                            sub)) {
            error = "car part " + std::to_string(i) + " has invalid .MSH submesh";
            return false;
        }
        if (sub.polygons.empty()) {
            error = "car part " + std::to_string(i) + " has zero polygons";
            return false;
        }
        std::string sub_err;
        if (!validate_submesh_polygons(sub, max_car_page, sub_err)) {
            error = "car part " + std::to_string(i) + ": " + sub_err;
            return false;
        }
        if (i == 0) {
            body_polys = sub.polygons.size();
        } else {
            const std::size_t dwords = 2u + 3u * sub.vertices.size() + 11u * sub.polygons.size();
            if (dwords > kMaxWheelDwords) {
                error = "car wheel " + std::to_string(i) + " exceeds 520-DWORD engine limit (" +
                        std::to_string(dwords) + " DWORDs)";
                return false;
            }
            wheel_polys += sub.polygons.size();
        }
    }

    if (!menucar_plc_bytes.empty() && menucar_msh_bytes.empty()) {
        error = "menucar .PLC provided without menucar .MSH";
        return false;
    }
    if (!menucar_msh_bytes.empty()) {
        rd::u32 menu_off = 0;
        if (!menucar_plc_bytes.empty()) {
            rd::formats::PlcFile mplc{};
            if (!rd::formats::load_plc_file(menucar_plc_bytes, mplc) ||
                mplc.objects.size() != 1u || mplc.objects[0].submesh_offset < 0) {
                error = "menucar .PLC must contain exactly 1 object with non-negative offset";
                return false;
            }
            menu_off = static_cast<rd::u32>(mplc.objects[0].submesh_offset);
        }
        rd::formats::MshSubmesh msub{};
        if (!rd::formats::parse_msh_submesh(menucar_msh_bytes, menu_off, msub) ||
            msub.polygons.empty()) {
            error = "invalid menucar .MSH submesh";
            return false;
        }
        std::string m_err;
        if (!validate_submesh_polygons(msub, static_cast<rd::u32>(kMenuCarTexPages) * 65536u,
                                       m_err)) {
            error = "menucar: " + m_err;
            return false;
        }
    }

    if (stats_out) {
        stats_out->body_polygons = body_polys;
        stats_out->wheel_polygons = wheel_polys;
    }
    return true;
}

} // namespace rd::assets
