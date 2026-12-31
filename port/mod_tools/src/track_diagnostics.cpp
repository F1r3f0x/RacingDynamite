#include <rd/mod_tools/track_diagnostics.hpp>

#include <rd/core/formats/track_formats.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace rd::mod_tools {
namespace {

constexpr f64 kDegToRad = 3.14159265358979323846 / 180.0;
constexpr i32 kWorldOffset = 25600;
constexpr i32 kMaxHeightY = 1800;
constexpr i32 kSpatialBudget = 1500;
constexpr i32 kSafePlcBudget = 550;

f64 wrap_deg_360(f64 deg) noexcept {
    f64 v = std::fmod(deg, 360.0);
    if (v < 0.0) v += 360.0;
    return v;
}

bool is_drivable_material(u32 mat, bool include_raised) noexcept {
    return mat < 40u || mat == 100u || mat == 101u ||
           (include_raised && mat >= 110u && mat <= 131u);
}

bool close16(i32 u, i32 v) noexcept {
    return static_cast<u64>(static_cast<i64>(u) - static_cast<i64>(v) + 15) <= 30u;
}

struct RawWallEdge {
    i32 x1, y1, z1;
    i32 x2, y2, z2;
    i32 placement_index;
    bool paired;
};

std::vector<RawWallEdge> collect_raw_edges_for_track(const TrackData& trk,
                                                     bool include_raised_terrain) {
    std::vector<RawWallEdge> all;
    const auto& objs = trk.placements.objects;
    for (std::size_t i = 0; i < objs.size(); ++i) {
        const auto& po = objs[i];
        if (po.model_type >= 100 || po.submesh_offset < 0) continue;
        formats::MshSubmesh sub{};
        if (!formats::parse_msh_submesh(trk.meshes, static_cast<u32>(po.submesh_offset), sub)) {
            continue;
        }
        const i32 ox = static_cast<i32>(static_cast<u32>(po.pos_x) + static_cast<u32>(kWorldOffset));
        const i32 oy = po.pos_y;
        const i32 oz = static_cast<i32>(static_cast<u32>(po.pos_z) + static_cast<u32>(kWorldOffset));
        for (const auto& p : sub.polygons) {
            const u32 mat = p.header >> 16;
            if (!is_drivable_material(mat, include_raised_terrain)) continue;
            if (p.vi0 >= sub.vertices.size() || p.vi1 >= sub.vertices.size() ||
                p.vi2 >= sub.vertices.size()) {
                continue;
            }
            const u32 ids[3] = {p.vi0, p.vi1, p.vi2};
            for (int e = 0; e < 3; ++e) {
                const auto& a = sub.vertices[ids[e]];
                const auto& b = sub.vertices[ids[(e + 1) % 3]];
                all.push_back({ox + a.x, oy - a.y, oz + a.z, ox + b.x, oy - b.y, oz + b.z,
                               static_cast<i32>(i), false});
            }
        }
    }
    if (all.empty()) return all;

    // Spatial hash bucket (cell size 64) for O(E) edge pairing instead of O(E^2)
    constexpr i32 kCell = 64;
    auto cell_key = [](i32 cx, i32 cz) -> std::uint64_t {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) |
               static_cast<std::uint32_t>(cz);
    };
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> grid;
    grid.reserve(all.size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        const i32 cx = static_cast<i32>(std::floor(static_cast<double>(all[i].x1) / kCell));
        const i32 cz = static_cast<i32>(std::floor(static_cast<double>(all[i].z1) / kCell));
        grid[cell_key(cx, cz)].push_back(i);
    }

    for (std::size_t i = 0; i < all.size(); ++i) {
        if (all[i].paired) continue;
        const auto& a = all[i];
        const i32 cx = static_cast<i32>(std::floor(static_cast<double>(a.x2) / kCell));
        const i32 cz = static_cast<i32>(std::floor(static_cast<double>(a.z2) / kCell));
        bool found = false;
        for (i32 dz = -1; dz <= 1 && !found; ++dz) {
            for (i32 dx = -1; dx <= 1 && !found; ++dx) {
                auto it = grid.find(cell_key(cx + dx, cz + dz));
                if (it == grid.end()) continue;
                for (std::size_t j : it->second) {
                    if (j <= i || all[j].paired) continue;
                    const auto& b = all[j];
                    if (close16(a.x1, b.x2) && close16(a.z1, b.z2) && close16(a.x2, b.x1) &&
                        close16(a.z2, b.z1)) {
                        all[i].paired = true;
                        all[j].paired = true;
                        found = true;
                        break;
                    }
                }
            }
        }
    }
    return all;
}

} // namespace

std::size_t TrackStats::error_count() const noexcept {
    std::size_t n = 0;
    for (const auto& w : warnings) {
        if (w.severity == WarningSeverity::error) ++n;
    }
    return n;
}

std::size_t TrackStats::warning_count() const noexcept {
    std::size_t n = 0;
    for (const auto& w : warnings) {
        if (w.severity == WarningSeverity::warning) ++n;
    }
    return n;
}

TrackStats analyze_track(const EngineContext& ctx) {
    TrackStats st{};
    const auto& trk = ctx.world.track;
    st.track_index = trk.index;
    st.name = std::string(trk.name);
    st.plc_objects = trk.placements.objects.size();
    st.msh_bytes = trk.meshes.size();
    st.srf_cells = trk.surface.cells.size();
    st.srf_triangles = trk.surface.triangles.size();
    st.srf_table1_entries = trk.surface.table1_indices.size();
    st.srf_table2_entries = trk.surface.table2_indices.size();
    st.tri_chunks = trk.road.chunks.size();
    st.road_candidates = trk.road_candidates;
    st.road_steps = trk.sequence.size();
    st.pos_tracks = trk.animations.tracks.size();

    for (const auto& pair : trk.splines) {
        for (const auto& node : pair) {
            if (node.kind != SplineNode::Kind::missing) ++st.spline_nodes;
        }
    }
    std::size_t spatial_used = 0;
    for (const auto& obj : ctx.lisa.spatial_objects) {
        if (!obj.released) ++spatial_used;
        if (obj.linked && !obj.released) ++st.spatial_objects_linked;
    }
    if (ctx.lisa.spatial_objects.empty()) {
        spatial_used = 902u + 48u + st.plc_objects;
    }
    st.remaining_spatial_slots =
        spatial_used < static_cast<std::size_t>(kSpatialBudget)
            ? (static_cast<std::size_t>(kSpatialBudget) - spatial_used)
            : 0u;

    // Parse unique .MSH submeshes referenced by .PLC placements and measure bounds
    std::unordered_set<u32> seen_offsets;
    seen_offsets.reserve(st.plc_objects);
    bool have_drivable_y = false;
    bool have_xz = false;
    i32 min_dy = std::numeric_limits<i32>::max();
    i32 max_dy = std::numeric_limits<i32>::min();
    i32 min_x = std::numeric_limits<i32>::max();
    i32 max_x = std::numeric_limits<i32>::min();
    i32 min_z = std::numeric_limits<i32>::max();
    i32 max_z = std::numeric_limits<i32>::min();
    i32 first_oob_plc = -1;
    i32 first_high_y_plc = -1;

    i32 road_pass0_count = 0;
    for (std::size_t i = 0; i < trk.placements.objects.size(); ++i) {
        const auto& po = trk.placements.objects[i];
        if (po.model_type < 100) ++road_pass0_count;
        if (po.model_type == 151 || (po.model_type >= 155 && po.model_type <= 199)) {
            st.warnings.push_back(
                {WarningSeverity::error, static_cast<i32>(i),
                 "PLC #" + std::to_string(i) + " uses unsupported obstacle tag (" +
                     std::to_string(po.model_type) + ")"});
        }
        if (first_oob_plc < 0) {
            const i64 ox = static_cast<i64>(po.pos_x);
            const i64 oz = static_cast<i64>(po.pos_z);
            if (ox < -kWorldOffset || ox >= kWorldOffset ||
                oz < -kWorldOffset || oz >= kWorldOffset) {
                first_oob_plc = static_cast<i32>(i);
            }
        }
        if (po.submesh_offset < 0) {
            st.warnings.push_back(
                {WarningSeverity::error, static_cast<i32>(i),
                 "PLC #" + std::to_string(i) + " has negative .MSH submesh_offset (" +
                     std::to_string(po.submesh_offset) + ")"});
            continue;
        }
        const u32 off = static_cast<u32>(po.submesh_offset);
        formats::MshSubmesh sub{};
        const bool ok = formats::parse_msh_submesh(trk.meshes, off, sub);
        if (seen_offsets.insert(off).second) {
            if (ok) {
                ++st.unique_submeshes;
                st.total_vertices += sub.vertices.size();
                st.total_polygons += sub.polygons.size();
            } else {
                st.warnings.push_back(
                    {WarningSeverity::error, static_cast<i32>(i),
                     "PLC #" + std::to_string(i) + " references invalid .MSH submesh offset " +
                         std::to_string(off)});
            }
        }
        if (!ok) continue;

        for (const auto& v : sub.vertices) {
            const i64 wx64 = static_cast<i64>(po.pos_x) + static_cast<i64>(v.x);
            const i64 wz64 = static_cast<i64>(po.pos_z) + static_cast<i64>(v.z);
            const i32 wx = static_cast<i32>(std::clamp<i64>(
                wx64, std::numeric_limits<i32>::min(), std::numeric_limits<i32>::max()));
            const i32 wz = static_cast<i32>(std::clamp<i64>(
                wz64, std::numeric_limits<i32>::min(), std::numeric_limits<i32>::max()));
            have_xz = true;
            min_x = std::min(min_x, wx);
            max_x = std::max(max_x, wx);
            min_z = std::min(min_z, wz);
            max_z = std::max(max_z, wz);
            if (first_oob_plc < 0 &&
                (wx64 < -kWorldOffset || wx64 >= kWorldOffset || wz64 < -kWorldOffset ||
                 wz64 >= kWorldOffset)) {
                first_oob_plc = static_cast<i32>(i);
            }
        }
        if (po.model_type < 100) {
            for (const auto& p : sub.polygons) {
                const u32 mat = p.header >> 16;
                if (mat >= 30u) continue;
                for (u32 vi : {p.vi0, p.vi1, p.vi2}) {
                    if (vi >= sub.vertices.size()) continue;
                    const i32 ry = po.pos_y - sub.vertices[vi].y;
                    have_drivable_y = true;
                    min_dy = std::min(min_dy, ry);
                    max_dy = std::max(max_dy, ry);
                    if (first_high_y_plc < 0 && ry > kMaxHeightY) {
                        first_high_y_plc = static_cast<i32>(i);
                    }
                }
            }
        }
    }
    if (have_xz) {
        st.min_x = min_x;
        st.max_x = max_x;
        st.min_z = min_z;
        st.max_z = max_z;
    }
    if (have_drivable_y) {
        st.min_drivable_y = min_dy;
        st.max_drivable_y = max_dy;
    }
    if (first_oob_plc >= 0) {
        st.warnings.push_back(
            {WarningSeverity::warning, first_oob_plc,
             "Geometry extends outside vanilla +-25600 XZ world bounds (PLC #" +
                 std::to_string(first_oob_plc) + ")"});
    }
    if (first_high_y_plc >= 0) {
        st.warnings.push_back(
            {WarningSeverity::warning, first_high_y_plc,
             "Drivable surface exceeds Y=1800 reset ceiling (max Y=" + std::to_string(st.max_drivable_y) +
                 ", PLC #" + std::to_string(first_high_y_plc) + ")"});
    }
    if (st.plc_objects > kSafePlcBudget) {
        st.warnings.push_back(
            {WarningSeverity::warning, -1,
             ".PLC object count (" + std::to_string(st.plc_objects) +
                 ") exceeds recommended vanilla budget (~" + std::to_string(kSafePlcBudget) + ")"});
    }

    // Road-sequence chaining validation
    if (trk.sequence.empty()) {
        st.warnings.push_back(
            {WarningSeverity::error, -1, "Road sequence is empty (no chained road steps)"});
    } else {
        for (std::size_t s = 0; s < trk.sequence.size(); ++s) {
            const auto& step = trk.sequence[s];
            if (step.forward.placement < 0 ||
                static_cast<std::size_t>(step.forward.placement) >= st.plc_objects) {
                st.warnings.push_back(
                    {WarningSeverity::error, step.forward.placement,
                     "Road step #" + std::to_string(s) + " has invalid forward placement (" +
                         std::to_string(step.forward.placement) + ")"});
            }
            if (step.alternate.placement >= 0 &&
                static_cast<std::size_t>(step.alternate.placement) >= st.plc_objects) {
                st.warnings.push_back(
                    {WarningSeverity::warning, step.alternate.placement,
                     "Road step #" + std::to_string(s) +
                         " has out-of-range alternate placement (" +
                         std::to_string(step.alternate.placement) + ")"});
            }
        }
        if (trk.road_candidates > 0 &&
            trk.sequence.size() < static_cast<std::size_t>(trk.road_candidates)) {
            st.warnings.push_back(
                {WarningSeverity::warning, -1,
                 "Road sequence chained " + std::to_string(trk.sequence.size()) + " of " +
                     std::to_string(trk.road_candidates) + " candidate road segments"});
        }
    }

    // Rail-0 spline completeness check
    if (!trk.splines.empty()) {
        std::size_t missing_r0 = 0;
        for (const auto& pair : trk.splines) {
            if (pair[0].kind == SplineNode::Kind::missing) ++missing_r0;
        }
        if (missing_r0 > 0) {
            st.warnings.push_back(
                {WarningSeverity::warning, -1,
                 std::to_string(missing_r0) + " road step(s) missing primary rail-0 spline node"});
        }
    }

    // .SRF triangle object_index range check (pass-0 road/world slot count)
    std::size_t bad_srf = 0;
    for (const auto& tri : trk.surface.triangles) {
        const i32 obj_idx = tri.object_index();
        if (obj_idx < 0 || obj_idx >= road_pass0_count) {
            ++bad_srf;
        }
    }
    if (bad_srf > 0) {
        st.warnings.push_back(
            {WarningSeverity::warning, -1,
             std::to_string(bad_srf) + " .SRF triangle(s) reference out-of-range PLC object index"});
    }

    // Seam-gap check: count unpaired open drivable edges whose endpoints lie near
    // another chunk's open edge (gap in [16..48] units), which triggers false walls.
    if (!trk.sequence.empty() && !trk.placements.objects.empty()) {
        const auto raw = collect_raw_edges_for_track(trk, false);
        std::vector<std::size_t> open_idx;
        open_idx.reserve(raw.size() / 2);
        for (std::size_t i = 0; i < raw.size(); ++i) {
            if (!raw[i].paired) open_idx.push_back(i);
        }
        constexpr i32 kGapCell = 64;
        auto gkey = [](i32 cx, i32 cz) -> std::uint64_t {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) |
                   static_cast<std::uint32_t>(cz);
        };
        std::unordered_map<std::uint64_t, std::vector<std::size_t>> ogrid;
        for (std::size_t oi : open_idx) {
            const auto& e = raw[oi];
            const i32 cx = static_cast<i32>(std::floor(static_cast<double>(e.x1) / kGapCell));
            const i32 cz = static_cast<i32>(std::floor(static_cast<double>(e.z1) / kGapCell));
            ogrid[gkey(cx, cz)].push_back(oi);
        }
        auto near_gap = [](i32 u, i32 v) noexcept {
            return std::abs(static_cast<i64>(u) - static_cast<i64>(v)) <= 48;
        };
        i32 first_gap_plc = -1;
        for (std::size_t oi : open_idx) {
            const auto& a = raw[oi];
            const i32 cx = static_cast<i32>(std::floor(static_cast<double>(a.x2) / kGapCell));
            const i32 cz = static_cast<i32>(std::floor(static_cast<double>(a.z2) / kGapCell));
            bool matched = false;
            for (i32 dz = -1; dz <= 1 && !matched; ++dz) {
                for (i32 dx = -1; dx <= 1 && !matched; ++dx) {
                    auto it = ogrid.find(gkey(cx + dx, cz + dz));
                    if (it == ogrid.end()) continue;
                    for (std::size_t oj : it->second) {
                        if (oj <= oi) continue;
                        const auto& b = raw[oj];
                        if (b.placement_index == a.placement_index) continue;
                        if (near_gap(a.x1, b.x2) && near_gap(a.z1, b.z2) &&
                            near_gap(a.x2, b.x1) && near_gap(a.z2, b.z1)) {
                            ++st.seam_gap_count;
                            if (first_gap_plc < 0) first_gap_plc = a.placement_index;
                            matched = true;
                            break;
                        }
                    }
                }
            }
        }
        if (st.seam_gap_count > 0) {
            st.warnings.push_back(
                {WarningSeverity::info, first_gap_plc,
                 std::to_string(st.seam_gap_count) +
                     " adjacent road edge seam gap(s) in 16..48 unit range (potential wall bump)"});
        }
    }

    return st;
}

std::vector<EdgeSegment3D> compute_open_wall_edges(const EngineContext& ctx,
                                                   bool include_raised_terrain) {
    const auto raw = collect_raw_edges_for_track(ctx.world.track, include_raised_terrain);
    std::vector<EdgeSegment3D> out;
    out.reserve(raw.size() / 2);
    for (const auto& e : raw) {
        if (e.paired) continue;
        out.push_back({
            {static_cast<f64>(e.x1), static_cast<f64>(e.y1), static_cast<f64>(e.z1)},
            {static_cast<f64>(e.x2), static_cast<f64>(e.y2), static_cast<f64>(e.z2)},
            e.placement_index,
        });
    }
    return out;
}

void FreeFlyCamera::sync_from_camera(const gfx::LisaCamera& cam) noexcept {
    position = cam.position;
    pitch_deg = std::clamp(cam.rotation[0] * 0.1, -85.0, 85.0);
    yaw_deg = wrap_deg_360(cam.rotation[1] * 0.1);
}

void FreeFlyCamera::focus_on(i32 x, i32 y, i32 z) noexcept {
    position = {static_cast<f64>(x), static_cast<f64>(y) + 450.0, static_cast<f64>(z) - 900.0};
    yaw_deg = 0.0;
    pitch_deg = -25.0;
    enabled = true;
}

void FreeFlyCamera::apply_input(f32 forward, f32 right, f32 up, f32 yaw_delta_deg,
                                f32 pitch_delta_deg, f32 dt_seconds, bool boost) noexcept {
    yaw_deg = wrap_deg_360(yaw_deg + static_cast<f64>(yaw_delta_deg));
    pitch_deg = std::clamp(pitch_deg + static_cast<f64>(pitch_delta_deg), -85.0, 85.0);

    const f64 dt = std::clamp(static_cast<f64>(dt_seconds), 0.0, 0.25);
    const f64 spd = move_speed * (boost ? 3.0 : 1.0) * dt;

    const f64 yaw = yaw_deg * kDegToRad;
    const f64 pitch = pitch_deg * kDegToRad;
    const f64 cp = std::cos(pitch);
    const f64 sp = std::sin(pitch);
    const f64 sy = std::sin(yaw);
    const f64 cy = std::cos(yaw);

    // LISA world forward (+Z when yaw=0, +X when yaw=90 deg, +Y up)
    const f64 fx = sy * cp;
    const f64 fy = sp;
    const f64 fz = cy * cp;
    const f64 rx = cy;
    const f64 rz = -sy;

    position[0] += (fx * forward + rx * right) * spd;
    position[1] += (fy * forward + static_cast<f64>(up)) * spd;
    position[2] += (fz * forward + rz * right) * spd;
}

gfx::LisaCamera FreeFlyCamera::to_lisa_camera() const noexcept {
    gfx::LisaCamera cam{};
    cam.position = position;
    cam.rotation = {pitch_deg * 10.0, yaw_deg * 10.0, 0.0};
    cam.zoom = 1.0;
    return cam;
}

} // namespace rd::mod_tools
