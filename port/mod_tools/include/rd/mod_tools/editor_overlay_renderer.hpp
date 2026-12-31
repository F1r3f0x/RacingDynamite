#ifndef RD_MOD_TOOLS_EDITOR_OVERLAY_RENDERER_HPP
#define RD_MOD_TOOLS_EDITOR_OVERLAY_RENDERER_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/lisa_projection.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/viewport_picking.hpp>
#include <rd/ui/gl_api.hpp>

#include <array>
#include <span>
#include <string>
#include <vector>

namespace rd::mod_tools {

struct OverlaySettings {
    bool show_road_sequence = true;
    bool show_ai_splines = false;
    bool show_open_walls = false;
    bool show_srf_grid = false;
    bool show_srf_materials = false;
    bool show_plc_markers = false;
    bool show_pos_paths = false;
    bool show_selection = true;
    bool show_selectable_highlight = true;
    bool show_gizmo = true;
    bool show_cursor_3d = true;
    std::array<bool, 8> group_visible{true, true, true, true, true, true, true, true};
};

enum class GizmoMode : int {
    translate = 0,
    rotate = 1,
    scale = 2,
};

struct GizmoState {
    GizmoMode mode = GizmoMode::translate;
    bool visible = false;
    std::array<f64, 3> origin{};
    f64 axis_length = 260.0;
    // Translate: -1 none, 0..2 X/Y/Z arrows, 3..5 XY/XZ/YZ planes
    // Rotate:    -1 none, 0..2 X/Y/Z rings
    // Scale:     -1 none, 0..2 X/Y/Z handles, 3..5 XY/XZ/YZ planes, 6 center uniform XYZ cube
    int hovered_axis = -1;
    int active_axis = -1;
    f64 active_angle_rad = 0.0;
    std::array<f64, 3> active_ref_dir{1.0, 0.0, 0.0};
    std::array<f64, 3> active_scale{1.0, 1.0, 1.0};
};

struct OverlayVertex {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 r = 1.0f;
    f32 g = 1.0f;
    f32 b = 1.0f;
    f32 a = 1.0f;
};

class EditorOverlayRenderer {
  public:
    EditorOverlayRenderer() = default;
    ~EditorOverlayRenderer();

    EditorOverlayRenderer(const EditorOverlayRenderer&) = delete;
    EditorOverlayRenderer& operator=(const EditorOverlayRenderer&) = delete;

    bool init(const rd::ui::GlApi& gl, std::string* error = nullptr);
    void shutdown();

    void begin(const enhanced::CameraBasis& basis);
    void add_line(const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                  const std::array<f32, 4>& rgba);
    void add_triangle(const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                      const std::array<f64, 3>& c, const std::array<f32, 4>& rgba);
    void add_box(const std::array<f64, 3>& bmin, const std::array<f64, 3>& bmax,
                 const std::array<f32, 4>& rgba);
    void add_cross(const std::array<f64, 3>& center, f64 half_size,
                   const std::array<f32, 4>& rgba);
    void draw_cursor_3d(const std::array<f64, 3>& world_pos, f64 radius = 90.0);

    void draw_track_overlays(const EngineContext& ctx, const OverlaySettings& opts,
                             std::span<const EdgeSegment3D> open_walls,
                             i32 selected_placement, i32 selected_poly, i32 selected_vertex,
                             const GizmoState& gizmo, i32 hovered_placement = -1,
                             PickFilter pick_filter = PickFilter::all,
                             const std::array<f64, 3>* selected_pos_override = nullptr);

    void flush(GLuint target_fbo, i32 vp_w, i32 vp_h);

    std::size_t line_vertex_count() const noexcept { return line_verts_.size(); }
    std::size_t tri_vertex_count() const noexcept { return tri_verts_.size(); }

  private:
    bool clip_and_project_line(const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                               OverlayVertex& out_a, OverlayVertex& out_b,
                               const std::array<f32, 4>& rgba) const noexcept;
    std::array<f64, 3> to_cam(const std::array<f64, 3>& w) const noexcept;
    OverlayVertex to_ndc(const std::array<f64, 3>& c,
                         const std::array<f32, 4>& rgba) const noexcept;

    const rd::ui::GlApi* gl_ = nullptr;
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    std::size_t vbo_capacity_ = 0;
    enhanced::CameraBasis basis_{};
    std::vector<OverlayVertex> tri_verts_;
    std::vector<OverlayVertex> line_verts_;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_EDITOR_OVERLAY_RENDERER_HPP
