#ifndef RD_MOD_TOOLS_TRACK_DIAGNOSTICS_HPP
#define RD_MOD_TOOLS_TRACK_DIAGNOSTICS_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace rd::mod_tools {

enum class WarningSeverity : u8 {
    info,
    warning,
    error,
};

struct TrackValidationWarning {
    WarningSeverity severity = WarningSeverity::info;
    i32 placement_index = -1;
    std::string message;
};

struct EdgeSegment3D {
    std::array<f64, 3> a{};
    std::array<f64, 3> b{};
    i32 placement_index = -1;
};

struct TrackStats {
    i32 track_index = -1;
    std::string name;
    std::size_t plc_objects = 0;
    std::size_t msh_bytes = 0;
    std::size_t unique_submeshes = 0;
    std::size_t total_vertices = 0;
    std::size_t total_polygons = 0;
    std::size_t srf_cells = 0;
    std::size_t srf_triangles = 0;
    std::size_t srf_table1_entries = 0;
    std::size_t srf_table2_entries = 0;
    std::size_t tri_chunks = 0;
    i32 road_candidates = 0;
    std::size_t road_steps = 0;
    std::size_t spline_nodes = 0;
    std::size_t pos_tracks = 0;
    std::size_t spatial_objects_linked = 0;
    std::size_t remaining_spatial_slots = 0;
    std::size_t seam_gap_count = 0;
    i32 min_drivable_y = 0;
    i32 max_drivable_y = 0;
    i32 min_x = 0;
    i32 max_x = 0;
    i32 min_z = 0;
    i32 max_z = 0;
    std::vector<TrackValidationWarning> warnings;

    std::size_t error_count() const noexcept;
    std::size_t warning_count() const noexcept;
};

TrackStats analyze_track(const EngineContext& ctx);
std::vector<EdgeSegment3D> compute_open_wall_edges(const EngineContext& ctx,
                                                   bool include_raised_terrain = false);

struct FreeFlyCamera {
    std::array<f64, 3> position{0.0, 200.0, 0.0};
    f64 yaw_deg = 0.0;
    f64 pitch_deg = -15.0;
    f64 move_speed = 1800.0;
    bool enabled = false;

    void sync_from_camera(const gfx::LisaCamera& cam) noexcept;
    void focus_on(i32 x, i32 y, i32 z) noexcept;
    void apply_input(f32 forward, f32 right, f32 up, f32 yaw_delta_deg, f32 pitch_delta_deg,
                     f32 dt_seconds, bool boost) noexcept;
    gfx::LisaCamera to_lisa_camera() const noexcept;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_DIAGNOSTICS_HPP
