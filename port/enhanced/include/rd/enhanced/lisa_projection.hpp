#ifndef RD_ENHANCED_LISA_PROJECTION_HPP
#define RD_ENHANCED_LISA_PROJECTION_HPP

#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/enhanced_config.hpp>

#include <array>
#include <span>

namespace rd::enhanced {

struct RectI {
    i32 x = 0;
    i32 y = 0;
    i32 w = 0;
    i32 h = 0;
};

struct EnhancedViewportLayout {
    i32 render_w = 0;
    i32 render_h = 0;
    RectI canvas{};
    i32 view_count = 1;
    std::array<RectI, 2> views{};
    i32 divider_x = 0;
    i32 divider_w = 0;
    f64 scale_x = 550.0;
    f64 scale_y = 550.0;
    f64 depth_bias = 25.0;
    bool uses_fbo = false;
};

struct CameraBasis {
    std::array<f64, 3> cam_pos{};
    std::array<f64, 9> view_mat{}; // row-major 3x3: rows vx, vy, vz
    f64 scale_x = 550.0;
    f64 scale_y = 550.0;
    f64 depth_bias = 25.0;
    f64 min_depth = 100.0;
    f64 vp_w = 800.0;
    f64 vp_h = 600.0;
    bool mirrored = false;
};

struct ProjectedVertex {
    f64 xc = 0.0;
    f64 yc = 0.0;
    f64 zc = 0.0;
    f64 w = 0.0;
    f64 depth_lisa = 0.0;
    f64 screen_x = 0.0;
    f64 screen_y = 0.0;
};

struct ClipPos {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 w = 1.0f;
};

inline constexpr f64 kLisaNearW = 4.0;
inline constexpr f64 kLisaFarW = 200000.0;

EnhancedViewportLayout compute_viewport_layout(i32 fb_w, i32 fb_h, const EnhancedConfig& cfg,
                                               bool split_screen) noexcept;

CameraBasis build_camera_basis(const gfx::LisaCamera& cam, i32 vp_w, i32 vp_h, f64 scale_x,
                               f64 scale_y, f64 depth_bias) noexcept;

std::array<f64, 9> build_object_matrix(const CameraBasis& basis, const std::array<u16, 3>& param,
                                       std::span<const f32> sine_table) noexcept;

std::array<f64, 9> build_object_matrix_f64(const CameraBasis& basis,
                                           const std::array<f64, 3>& angles_tenths,
                                           bool has_rotation) noexcept;

bool is_object_in_frustum(const CameraBasis& basis, const std::array<i32, 3>& obj_pos,
                          f64 radius) noexcept;

bool is_object_in_frustum_f64(const CameraBasis& basis, const std::array<f64, 3>& obj_pos,
                              f64 radius) noexcept;

ProjectedVertex project_vertex(const CameraBasis& basis, f64 xc, f64 yc, f64 zc) noexcept;

ClipPos to_clip_space(const CameraBasis& basis, const ProjectedVertex& v) noexcept;

f64 triangle_winding_3d(const ProjectedVertex& a, const ProjectedVertex& b,
                        const ProjectedVertex& c) noexcept;

bool is_front_facing(const CameraBasis& basis, const ProjectedVertex& a, const ProjectedVertex& b,
                     const ProjectedVertex& c) noexcept;

i32 compute_hud_scale(i32 vp_h, HudScale setting) noexcept;

} // namespace rd::enhanced

#endif // RD_ENHANCED_LISA_PROJECTION_HPP
