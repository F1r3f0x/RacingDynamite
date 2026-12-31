#ifndef RD_MOD_TOOLS_VIEWPORT_PICKING_HPP
#define RD_MOD_TOOLS_VIEWPORT_PICKING_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/mod_tools/editable_track.hpp>

#include <array>
#include <limits>
#include <vector>

namespace rd::mod_tools {

struct WorldRay {
    std::array<f64, 3> origin{};
    std::array<f64, 3> dir{}; // normalized
};

struct PickResult {
    bool hit = false;
    i32 placement_index = -1;
    i32 poly_index = -1;
    i32 vertex_index = -1;
    f64 distance = std::numeric_limits<f64>::max();
    std::array<f64, 3> world_pos{};
};

enum class PickFilter : int {
    all = 0,
    props_only = 1,
    road_only = 2,
};

bool placement_matches_pick_filter(i32 model_type, PickFilter filter) noexcept;

WorldRay screen_to_world_ray(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y) noexcept;

bool intersect_ray_aabb(const WorldRay& ray, const std::array<f64, 3>& bmin,
                        const std::array<f64, 3>& bmax, f64& out_t) noexcept;

bool intersect_ray_triangle(const WorldRay& ray, const std::array<f64, 3>& v0,
                            const std::array<f64, 3>& v1, const std::array<f64, 3>& v2,
                            f64& out_t) noexcept;

bool intersect_ray_plane_y(const WorldRay& ray, f64 plane_y, std::array<f64, 3>& out_hit) noexcept;

bool intersect_ray_plane(const WorldRay& ray, const std::array<f64, 3>& plane_origin,
                         const std::array<f64, 3>& plane_normal, std::array<f64, 3>& out_hit,
                         f64* out_t = nullptr) noexcept;

// Closest point parameter t along axis ray (origin + axis_dir * t) relative to view ray.
bool closest_axis_param(const WorldRay& view_ray, const std::array<f64, 3>& axis_origin,
                        const std::array<f64, 3>& axis_dir, f64& out_t) noexcept;

// 3D translate gizmo picking (3 axes + 3 planar squares):
// -1 none, 0 X, 1 Y, 2 Z, 3 XY plane (normal Z), 4 XZ plane (normal Y), 5 YZ plane (normal X).
i32 pick_translate_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                         f64 axis_length) noexcept;

// 3D rotate gizmo picking (3 rings): -1 none, 0 X ring, 1 Y ring, 2 Z ring.
i32 pick_rotate_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                      f64 axis_length) noexcept;

// 3D scale gizmo picking: -1 none, 0..2 X/Y/Z handles, 3..5 XY/XZ/YZ planes, 6 uniform center cube.
i32 pick_scale_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                     f64 axis_length) noexcept;

PickResult pick_track_geometry(
    const TrackData& track, const WorldRay& ray, bool pick_hidden_scenery = true,
    const std::array<bool, 8>* group_visible = nullptr, PickFilter filter = PickFilter::all,
    const std::vector<gfx::LisaObjectDescriptor>* live_placements = nullptr,
    bool allow_prop_aabb_fallback = false);

// Project a shifted world point (0..51200) to viewport pixel coordinates (vp_x, vp_y) and camera Z.
bool project_world_to_screen(const enhanced::CameraBasis& basis,
                             const std::array<f64, 3>& world_shifted, f64& out_sx, f64& out_sy,
                             f64& out_cam_z) noexcept;

struct VertexSnapHit {
    bool hit = false;
    i32 placement_index = -1;
    i32 vertex_index = -1;
    std::array<i32, 3> world_unshifted{};
    f64 screen_dist_px = 0.0;
    f64 cam_z = 0.0;
};

// Pick the closest vertex handle of placement_index within max_px_radius of (vp_x, vp_y).
i32 pick_submesh_vertex_handle(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y,
                               const EditableTrackDocument& doc, i32 placement_index,
                               f64 max_px_radius = 18.0) noexcept;

// Screen-space magnetic snap to the best foreground mesh vertex within max_px_radius of (vp_x, vp_y).
VertexSnapHit snap_screen_to_mesh_vertex(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y,
                                         const EditableTrackDocument& doc, i32 ignore_placement,
                                         f64 max_px_radius = 26.0,
                                         PickFilter filter = PickFilter::all) noexcept;

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_VIEWPORT_PICKING_HPP
