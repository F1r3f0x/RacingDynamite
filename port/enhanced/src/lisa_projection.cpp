#include <rd/enhanced/lisa_projection.hpp>

#include <algorithm>
#include <cmath>

namespace rd::enhanced {
namespace {

constexpr f64 kAngleScale = -0.0017453292519943333; // -pi / 1800

i32 normalize_angle_tenths(i16 a) noexcept {
    i32 v = static_cast<i32>(a);
    if (v < 0) {
        v += ((3599 - v) / 3600) * 3600;
    } else if (v > 3600) {
        v -= ((v - 1) / 3600) * 3600;
    }
    return v;
}

} // namespace

EnhancedViewportLayout compute_viewport_layout(i32 fb_w, i32 fb_h, const EnhancedConfig& cfg,
                                               bool split_screen) noexcept {
    EnhancedViewportLayout layout{};
    const i32 safe_fb_w = std::max(1, fb_w);
    const i32 safe_fb_h = std::max(1, fb_h);

    if (cfg.resolution_mode == ResolutionMode::custom) {
        layout.render_w = std::clamp<i32>(static_cast<i32>(cfg.custom_width), 320, 7680);
        layout.render_h = std::clamp<i32>(static_cast<i32>(cfg.custom_height), 200, 4320);
    } else {
        layout.render_w = safe_fb_w;
        layout.render_h = safe_fb_h;
    }
    layout.uses_fbo = (layout.render_w != safe_fb_w || layout.render_h != safe_fb_h);

    if (cfg.aspect_mode == AspectMode::aspect_4_3) {
        i32 cw = layout.render_w;
        i32 ch = layout.render_h;
        if (static_cast<i64>(cw) * 3 > static_cast<i64>(ch) * 4) {
            cw = static_cast<i32>((static_cast<i64>(ch) * 4) / 3);
        } else if (static_cast<i64>(cw) * 3 < static_cast<i64>(ch) * 4) {
            ch = static_cast<i32>((static_cast<i64>(cw) * 3) / 4);
        }
        cw = std::max(1, cw);
        ch = std::max(1, ch);
        layout.canvas = {(layout.render_w - cw) / 2, (layout.render_h - ch) / 2, cw, ch};
    } else {
        layout.canvas = {0, 0, layout.render_w, layout.render_h};
    }

    if (split_screen) {
        layout.view_count = 2;
        layout.divider_w = std::max<i32>(2, static_cast<i32>(std::lround(layout.canvas.h / 300.0)));
        if (layout.divider_w >= layout.canvas.w) layout.divider_w = 0;
        const i32 half_w = std::max(1, (layout.canvas.w - layout.divider_w) / 2);
        layout.divider_x = layout.canvas.x + half_w;
        // Player 1 (view 0) occupies the RIGHT half; Player 2 (view 1) occupies the LEFT half.
        layout.views[0] = {layout.divider_x + layout.divider_w, layout.canvas.y,
                           std::max(1, layout.canvas.w - half_w - layout.divider_w),
                           layout.canvas.h};
        layout.views[1] = {layout.canvas.x, layout.canvas.y, half_w, layout.canvas.h};
    } else {
        layout.view_count = 1;
        layout.divider_x = 0;
        layout.divider_w = 0;
        layout.views[0] = layout.canvas;
        layout.views[1] = {};
    }

    // Classic 800x600 square-pixel focal length: preserves exact vertical FOV while Hor+ expands X.
    layout.scale_y = static_cast<f64>(layout.canvas.h) * (550.0 / 600.0);
    layout.scale_x = layout.scale_y;
    layout.depth_bias = 10.0;
    return layout;
}

CameraBasis build_camera_basis(const gfx::LisaCamera& cam, i32 vp_w, i32 vp_h, f64 scale_x,
                               f64 scale_y, f64 depth_bias) noexcept {
    CameraBasis basis{};
    basis.cam_pos = cam.position;
    basis.scale_x = scale_x;
    basis.scale_y = scale_y;
    basis.depth_bias = depth_bias;
    basis.min_depth = depth_bias * 4.0;
    basis.vp_w = static_cast<f64>(std::max(1, vp_w));
    basis.vp_h = static_cast<f64>(std::max(1, vp_h));
    basis.mirrored = (cam.zoom <= 0.0);

    const f64 ax = cam.rotation[0] * kAngleScale;
    const f64 ay = cam.rotation[1] * kAngleScale;
    const f64 az = cam.rotation[2] * kAngleScale;
    const f64 cx = std::cos(ax), sx = std::sin(ax);
    const f64 cy = std::cos(ay), sy = std::sin(ay);
    const f64 cz = std::cos(az), sz = std::sin(az);
    const f64 zoom = cam.zoom;

    // Exact double-precision match to Lisa_TransformVerticesCore with scale factored out.
    basis.view_mat = {
        -(cz * cy - sx * sy * sz) * zoom,
        (cx * sz) * zoom,
        -(cz * sy + sx * cy * sz) * zoom,

        -(cy * sz + sx * sy * cz),
        -(cx * cz),
        -(sz * sy - sx * cy * cz),

        -(sy * cx),
        sx,
        cy * cx,
    };
    return basis;
}

std::array<f64, 9> build_object_matrix(const CameraBasis& basis, const std::array<u16, 3>& param,
                                       std::span<const f32> sine_table) noexcept {
    const auto& cm = basis.view_mat;
    if (param[0] == 0 && param[1] == 0 && param[2] == 0) {
        // LISA negates local Y for unrotated objects.
        return {
            cm[0], -cm[1], cm[2],
            cm[3], -cm[4], cm[5],
            cm[6], -cm[7], cm[8],
        };
    }

    const i32 yaw = normalize_angle_tenths(static_cast<i16>(param[0]));
    const i32 roll = normalize_angle_tenths(static_cast<i16>(param[1]));
    const i32 pitch = normalize_angle_tenths(static_cast<i16>(param[2]));

    f64 cy, cr, cp, sy, sr, sp;
    if (sine_table.size() == 8100) {
        const f32* sin_tbl = sine_table.data();
        const f32* cos_tbl = sin_tbl + 900;
        cy = cos_tbl[5400 - yaw];
        cr = cos_tbl[5400 - roll];
        cp = cos_tbl[1800 + pitch];
        sy = sin_tbl[5400 - yaw];
        sr = sin_tbl[5400 - roll];
        sp = sin_tbl[1800 + pitch];
    } else {
        constexpr f64 kTenthsToRad = 0.1 * 0.017453292519943334;
        const f64 ay = static_cast<f64>(3600 - yaw) * kTenthsToRad;
        const f64 ar = static_cast<f64>(3600 - roll) * kTenthsToRad;
        const f64 ap = static_cast<f64>(pitch) * kTenthsToRad;
        cy = std::cos(ay);
        sy = std::sin(ay);
        cr = std::cos(ar);
        sr = std::sin(ar);
        cp = std::cos(ap);
        sp = std::sin(ap);
    }

    const f64 t0 = sy * sr;
    const f64 r00 = cr * cp + sp * t0;
    const f64 r01 = t0 * cp - sp * cr;
    const f64 r02 = cy * sr;
    const f64 r10 = -(sp * cy);
    const f64 r11 = -(cy * cp);
    const f64 r12 = sy;
    const f64 t1 = sy * cr;
    const f64 r20 = t1 * sp - sr * cp;
    const f64 r21 = sr * sp + t1 * cp;
    const f64 r22 = cy * cr;

    return {
        r00 * cm[0] + r10 * cm[1] + r20 * cm[2],
        r01 * cm[0] + r11 * cm[1] + r21 * cm[2],
        r02 * cm[0] + r12 * cm[1] + r22 * cm[2],

        r00 * cm[3] + r10 * cm[4] + r20 * cm[5],
        r01 * cm[3] + r11 * cm[4] + r21 * cm[5],
        r02 * cm[3] + r12 * cm[4] + r22 * cm[5],

        r00 * cm[6] + r10 * cm[7] + r20 * cm[8],
        r01 * cm[6] + r11 * cm[7] + r21 * cm[8],
        r02 * cm[6] + r12 * cm[7] + r22 * cm[8],
    };
}

std::array<f64, 9> build_object_matrix_f64(const CameraBasis& basis,
                                           const std::array<f64, 3>& angles_tenths,
                                           bool has_rotation) noexcept {
    const auto& cm = basis.view_mat;
    if (!has_rotation) {
        return {
            cm[0], -cm[1], cm[2],
            cm[3], -cm[4], cm[5],
            cm[6], -cm[7], cm[8],
        };
    }

    constexpr f64 kTenthsToRad = 0.1 * 0.017453292519943334;
    const f64 ay = (3600.0 - angles_tenths[0]) * kTenthsToRad;
    const f64 ar = (3600.0 - angles_tenths[1]) * kTenthsToRad;
    const f64 ap = angles_tenths[2] * kTenthsToRad;
    const f64 cy = std::cos(ay), sy = std::sin(ay);
    const f64 cr = std::cos(ar), sr = std::sin(ar);
    const f64 cp = std::cos(ap), sp = std::sin(ap);

    const f64 t0 = sy * sr;
    const f64 r00 = cr * cp + sp * t0;
    const f64 r01 = t0 * cp - sp * cr;
    const f64 r02 = cy * sr;
    const f64 r10 = -(sp * cy);
    const f64 r11 = -(cy * cp);
    const f64 r12 = sy;
    const f64 t1 = sy * cr;
    const f64 r20 = t1 * sp - sr * cp;
    const f64 r21 = sr * sp + t1 * cp;
    const f64 r22 = cy * cr;

    return {
        r00 * cm[0] + r10 * cm[1] + r20 * cm[2],
        r01 * cm[0] + r11 * cm[1] + r21 * cm[2],
        r02 * cm[0] + r12 * cm[1] + r22 * cm[2],

        r00 * cm[3] + r10 * cm[4] + r20 * cm[5],
        r01 * cm[3] + r11 * cm[4] + r21 * cm[5],
        r02 * cm[3] + r12 * cm[4] + r22 * cm[5],

        r00 * cm[6] + r10 * cm[7] + r20 * cm[8],
        r01 * cm[6] + r11 * cm[7] + r21 * cm[8],
        r02 * cm[6] + r12 * cm[7] + r22 * cm[8],
    };
}

bool is_object_in_frustum_f64(const CameraBasis& basis, const std::array<f64, 3>& obj_pos,
                              f64 radius) noexcept {
    const f64 rx = obj_pos[0] - basis.cam_pos[0];
    const f64 ry = obj_pos[1] - basis.cam_pos[1];
    const f64 rz = obj_pos[2] - basis.cam_pos[2];
    const auto& vm = basis.view_mat;
    const f64 xc = vm[0] * rx + vm[1] * ry + vm[2] * rz;
    const f64 yc = vm[3] * rx + vm[4] * ry + vm[5] * rz;
    const f64 zc = vm[6] * rx + vm[7] * ry + vm[8] * rz;
    const f64 w = basis.depth_bias + zc;

    if (w + radius <= 1.0) return false;
    if (zc - radius > 150000.0) return false;

    const f64 half_tan_x = (basis.vp_w * 0.5) / basis.scale_x;
    const f64 half_tan_y = (basis.vp_h * 0.5) / basis.scale_y;
    const f64 pad_x = radius * std::hypot(1.0, half_tan_x);
    const f64 pad_y = radius * std::hypot(1.0, half_tan_y);
    const f64 w_pos = std::max(0.0, w);

    if (std::abs(xc) > half_tan_x * w_pos + pad_x) return false;
    if (std::abs(yc) > half_tan_y * w_pos + pad_y) return false;
    return true;
}

bool is_object_in_frustum(const CameraBasis& basis, const std::array<i32, 3>& obj_pos,
                          f64 radius) noexcept {
    return is_object_in_frustum_f64(
        basis,
        {static_cast<f64>(obj_pos[0]), static_cast<f64>(obj_pos[1]), static_cast<f64>(obj_pos[2])},
        radius);
}

ProjectedVertex project_vertex(const CameraBasis& basis, f64 xc, f64 yc, f64 zc) noexcept {
    const f64 w = basis.depth_bias + zc;
    const f64 w_safe = std::max(1.0, w);
    const f64 depth_lisa = std::max(basis.min_depth, basis.min_depth + 4.0 * zc);
    return {
        xc,
        yc,
        zc,
        w,
        depth_lisa,
        basis.vp_w * 0.5 + (basis.scale_x * xc) / w_safe,
        basis.vp_h * 0.5 + (basis.scale_y * yc) / w_safe,
    };
}

ClipPos to_clip_space(const CameraBasis& basis, const ProjectedVertex& v) noexcept {
    const f64 clip_x = (2.0 * basis.scale_x / basis.vp_w) * v.xc;
    const f64 clip_y = -(2.0 * basis.scale_y / basis.vp_h) * v.yc;
    const f64 clip_z = ((kLisaFarW + kLisaNearW) * v.w - 2.0 * kLisaFarW * kLisaNearW) /
                       (kLisaFarW - kLisaNearW);
    return {
        static_cast<f32>(clip_x),
        static_cast<f32>(clip_y),
        static_cast<f32>(clip_z),
        static_cast<f32>(v.w),
    };
}

f64 triangle_winding_3d(const ProjectedVertex& a, const ProjectedVertex& b,
                        const ProjectedVertex& c) noexcept {
    // -det([a.xc, a.yc, a.w; b.xc, b.yc, b.w; c.xc, c.yc, c.w])
    const f64 det = a.xc * (b.yc * c.w - b.w * c.yc) -
                    a.yc * (b.xc * c.w - b.w * c.xc) +
                    a.w * (b.xc * c.yc - b.yc * c.xc);
    return -det;
}

bool is_front_facing(const CameraBasis& basis, const ProjectedVertex& a, const ProjectedVertex& b,
                     const ProjectedVertex& c) noexcept {
    const f64 w = triangle_winding_3d(a, b, c);
    return basis.mirrored ? (w < 0.0) : (w > 0.0);
}

i32 compute_hud_scale(i32 vp_h, HudScale setting) noexcept {
    switch (setting) {
    case HudScale::x1: return 1;
    case HudScale::x2: return 2;
    case HudScale::x3: return 3;
    case HudScale::x4: return 4;
    case HudScale::auto_scale:
        return std::clamp<i32>(static_cast<i32>(std::lround(static_cast<f64>(vp_h) / 600.0)), 1, 4);
    }
    return 1;
}

} // namespace rd::enhanced
