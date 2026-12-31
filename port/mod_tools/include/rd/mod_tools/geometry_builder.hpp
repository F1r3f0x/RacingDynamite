#ifndef RD_MOD_TOOLS_GEOMETRY_BUILDER_HPP
#define RD_MOD_TOOLS_GEOMETRY_BUILDER_HPP

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/types.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/editor_commands.hpp>

#include <array>
#include <span>
#include <string>
#include <vector>

namespace rd::mod_tools {

struct GeometryBrush {
    u32 material = 0; // Surface material (0..29 drivable, 40..79 offroad, >= 80 wall)
    u8 opcode = 0x11; // Valid 44-byte textured opcode: 0x11/12/13/15/16/17
    u32 tex_page = 0; // 256x256 texture page index
    std::array<f32, 4> uv_rect{0.0f, 0.0f, 64.0f, 64.0f}; // u0, v0, u1, v1 in texels [0..256]
};

struct WorldTriangle {
    // Unshifted integer world coordinates (wx, wy_up, wz).
    std::array<std::array<i32, 3>, 3> v{};
    // 8.8 fixed-point texel UVs (texel * 256).
    std::array<std::array<i32, 2>, 3> uv{};
    u32 header = 0x11u;
    u32 page_offset = 0u;
};

enum class PrimitiveKind : int {
    road_quad = 0,
    ramp = 1,
    box_wall = 2,
};

struct PrimitiveParams {
    f64 width = 384.0;
    f64 length = 512.0;
    f64 height = 160.0;
    f64 yaw_deg = 0.0;
    bool side_walls = false;
    f64 wall_height = 128.0;
};

enum class PlotMode : int {
    triangles = 0,
    quads = 1,
    quad_strip = 2,
};

// Orient triangle (A, B, C) so dot(cross(B - A, C - A), desired_normal) >= 0.
void orient_world_triangle(WorldTriangle& tri, const std::array<f64, 3>& desired_normal) noexcept;

// Automatically stitch the facing open drivable edges between chunk_a and chunk_b
// with exact shared integer vertices (0 seam gap < 16u) and optional side barrier walls.
bool build_auto_bridge_between_chunks(const EditableTrackDocument& doc, i32 chunk_a, i32 chunk_b,
                                      const GeometryBrush& road_brush,
                                      const GeometryBrush& wall_brush, bool include_side_walls,
                                      f64 wall_height, std::vector<WorldTriangle>& out_tris,
                                      std::string* error = nullptr);

// Generate an editable primitive (road quad, ramp, or box/wall) centered at origin_unshifted.
void build_primitive_triangles(PrimitiveKind kind, const std::array<i32, 3>& origin_unshifted,
                               const PrimitiveParams& params, const GeometryBrush& road_brush,
                               const GeometryBrush& wall_brush,
                               std::vector<WorldTriangle>& out_tris);

// Build triangles from arbitrary plotted world points using triangles, quads, or quad strips.
bool build_plotted_triangles(std::span<const std::array<i32, 3>> world_pts, PlotMode mode,
                             const GeometryBrush& brush, const std::array<f64, 3>& camera_forward,
                             std::vector<WorldTriangle>& out_tris, std::string* error = nullptr);

// Append world triangles into an existing submesh relative to target_plc's origin,
// deduplicating exact matching local vertices so seams stay shared.
formats::MshSubmesh append_world_triangles_to_submesh(const EditablePlacement& target_plc,
                                                      const formats::MshSubmesh& base_sub,
                                                      std::span<const WorldTriangle> tris);

// Create a standalone MshSubmesh centered at the integer bounding-box center of tris.
void create_standalone_submesh_from_world_triangles(std::span<const WorldTriangle> tris,
                                                    formats::MshSubmesh& out_sub,
                                                    std::array<i32, 3>& out_origin);

struct SelectedFace {
    i32 placement_index = -1;
    i32 poly_index = -1;
    bool operator==(const SelectedFace&) const = default;
};

struct SelectedVertexRef {
    i32 placement_index = -1;
    i32 vertex_index = -1;
    bool operator==(const SelectedVertexRef&) const = default;
};

// Collect unique (placement_index, vertex_index) referenced by faces and compute their
// integer world bounding-box center (unshifted).
bool collect_unique_vertices_from_faces(const EditableTrackDocument& doc,
                                        std::span<const SelectedFace> faces,
                                        std::vector<SelectedVertexRef>& out_verts,
                                        std::array<i32, 3>& out_center);

// Build deduplicated VertexEdits moving all vertices of the selected faces by world delta
// (dx, dy_up, dz), optionally expanding to Seam-Lock neighbors within 15 units.
std::vector<VertexEdit> build_face_group_vertex_edits(const EditableTrackDocument& doc,
                                                      std::span<const SelectedFace> faces,
                                                      i32 dx, i32 dy_up, i32 dz,
                                                      bool seam_lock = false);

// Rotate an unshifted integer world point around world axis (0=X, 1=Y, 2=Z) through pivot.
std::array<i32, 3> rotate_point_around_axis(const std::array<i32, 3>& pt,
                                            const std::array<f64, 3>& pivot, int axis,
                                            f64 angle_rad) noexcept;

// Scale an unshifted integer world point around pivot (each scale axis clamped to [0.05, 20.0]).
std::array<i32, 3> scale_point_around_pivot(const std::array<i32, 3>& pt,
                                            const std::array<f64, 3>& pivot,
                                            const std::array<f64, 3>& scale) noexcept;

// Bake rotation and/or scale into all vertices of a submesh around an unshifted world pivot.
formats::MshSubmesh transform_submesh_around_pivot(const EditablePlacement& plc,
                                                   const formats::MshSubmesh& base_sub,
                                                   const std::array<f64, 3>& pivot_unshifted,
                                                   int rotate_axis, f64 rotate_angle_rad,
                                                   const std::array<f64, 3>& scale);

// Build deduplicated VertexEdits rotating and/or scaling all vertices of selected faces
// around an unshifted world pivot, optionally expanding to Seam-Lock neighbors within 15u.
std::vector<VertexEdit> build_face_group_transform_edits(const EditableTrackDocument& doc,
                                                         std::span<const SelectedFace> faces,
                                                         const std::array<f64, 3>& pivot_unshifted,
                                                         int rotate_axis, f64 rotate_angle_rad,
                                                         const std::array<f64, 3>& scale,
                                                         bool seam_lock = false);

// Extract world-space triangles (preserving exact UVs, material, opcode, tex page) from selected faces.
bool extract_world_triangles_from_faces(const EditableTrackDocument& doc,
                                        std::span<const SelectedFace> faces,
                                        std::vector<WorldTriangle>& out_tris,
                                        std::array<i32, 3>& out_center);

// Translate a set of world triangles by an integer delta while preserving UVs and headers.
std::vector<WorldTriangle> translate_world_triangles(std::span<const WorldTriangle> tris,
                                                     const std::array<i32, 3>& delta);

// Basic mesh edit operations (single and multi-polygon).
bool delete_polygons_from_submesh(const formats::MshSubmesh& base_sub,
                                  std::span<const i32> poly_indices,
                                  formats::MshSubmesh& out_sub);
bool flip_polygons_winding(const formats::MshSubmesh& base_sub,
                           std::span<const i32> poly_indices,
                           formats::MshSubmesh& out_sub);
bool delete_polygon_from_submesh(const formats::MshSubmesh& base_sub, i32 poly_index,
                                 formats::MshSubmesh& out_sub);
bool flip_polygon_winding(const formats::MshSubmesh& base_sub, i32 poly_index,
                          formats::MshSubmesh& out_sub);
bool subdivide_polygon(const formats::MshSubmesh& base_sub, i32 poly_index,
                       formats::MshSubmesh& out_sub);

// Find the closest existing mesh vertex in doc within max_radius of world_unshifted.
bool find_nearest_mesh_vertex(const EditableTrackDocument& doc,
                              const std::array<f64, 3>& world_unshifted, f64 max_radius,
                              i32 ignore_placement, std::array<i32, 3>& out_world_pt,
                              i32* out_placement = nullptr, i32* out_vertex = nullptr);

// Return the vis_region of the nearest road/world placement (archetype_id <= 50), or 0 if none.
i32 find_nearest_road_vis_region(const EditableTrackDocument& doc,
                                 const std::array<f64, 3>& world_unshifted);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_GEOMETRY_BUILDER_HPP
