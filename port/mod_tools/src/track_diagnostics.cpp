#include <rd/mod_tools/track_diagnostics.hpp>

#include <rd/core/formats/track_formats.hpp>

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace rd::mod_tools {
namespace {

constexpr f64 kDegToRad = 3.14159265358979323846 / 180.0;

f64 wrap_deg_360(f64 deg) noexcept {
    f64 v = std::fmod(deg, 360.0);
    if (v < 0.0) v += 360.0;
    return v;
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
    for (const auto& obj : ctx.lisa.spatial_objects) {
        if (obj.linked && !obj.released) ++st.spatial_objects_linked;
    }

    // Parse unique .MSH submeshes referenced by .PLC placements
    std::unordered_set<u32> seen_offsets;
    seen_offsets.reserve(st.plc_objects);
    for (std::size_t i = 0; i < trk.placements.objects.size(); ++i) {
        const auto& po = trk.placements.objects[i];
        if (po.submesh_offset < 0) {
            st.warnings.push_back(
                {WarningSeverity::error, static_cast<i32>(i),
                 "PLC #" + std::to_string(i) + " has negative .MSH submesh_offset (" +
                     std::to_string(po.submesh_offset) + ")"});
            continue;
        }
        const u32 off = static_cast<u32>(po.submesh_offset);
        if (!seen_offsets.insert(off).second) continue;

        formats::MshSubmesh sub{};
        if (formats::parse_msh_submesh(trk.meshes, off, sub)) {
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

    // .SRF triangle object_index range check
    std::size_t bad_srf = 0;
    for (const auto& tri : trk.surface.triangles) {
        const i32 obj_idx = tri.object_index();
        if (obj_idx < 0 || static_cast<std::size_t>(obj_idx) >= st.plc_objects) {
            ++bad_srf;
        }
    }
    if (bad_srf > 0) {
        st.warnings.push_back(
            {WarningSeverity::warning, -1,
             std::to_string(bad_srf) + " .SRF triangle(s) reference out-of-range PLC object index"});
    }

    return st;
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
