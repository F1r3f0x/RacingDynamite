#include <rd/mod_tools/editor_camera.hpp>

#include <rd/enhanced/lisa_projection.hpp>

#include <algorithm>
#include <cmath>

namespace rd::mod_tools {
namespace {

f64 wrap_deg_360(f64 deg) noexcept {
    f64 r = std::fmod(deg, 360.0);
    if (r < 0.0) r += 360.0;
    return r;
}

f64 wrap_deg_signed(f64 deg) noexcept {
    f64 r = std::fmod(deg, 360.0);
    if (r > 180.0) r -= 360.0;
    if (r < -180.0) r += 360.0;
    return r;
}

} // namespace

void EditorCamera::sync_from_camera(const gfx::LisaCamera& cam) noexcept {
    position = cam.position;
    pitch_deg = std::clamp(wrap_deg_signed(cam.rotation[0] * 0.1), -89.0, 89.0);
    yaw_deg = wrap_deg_360(cam.rotation[1] * 0.1);
    const auto basis =
        enhanced::build_camera_basis(to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
    const auto& vm = basis.view_mat;
    pivot = {
        position[0] + vm[6] * orbit_distance,
        position[1] + vm[7] * orbit_distance,
        position[2] + vm[8] * orbit_distance,
    };
}

void EditorCamera::set_mode(EditorCameraMode next) noexcept {
    if (mode == next) return;
    if (next == EditorCameraMode::orbit) {
        const auto basis =
            enhanced::build_camera_basis(to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
        const auto& vm = basis.view_mat;
        pivot = {
            position[0] + vm[6] * orbit_distance,
            position[1] + vm[7] * orbit_distance,
            position[2] + vm[8] * orbit_distance,
        };
    } else if (next == EditorCameraMode::top_down) {
        pivot = position;
        top_down_height = std::max(1500.0, top_down_height);
        pitch_deg = 89.0;
    } else if (mode == EditorCameraMode::top_down) {
        position = to_lisa_camera().position;
        pitch_deg = 30.0;
    }
    mode = next;
}

void EditorCamera::focus_on(f64 wx, f64 wy, f64 wz, f64 dist) noexcept {
    pivot = {wx, wy, wz};
    orbit_distance = std::clamp(dist, 200.0, 25000.0);
    if (mode == EditorCameraMode::top_down) {
        top_down_height = std::clamp(dist * 2.5, 1000.0, 40000.0);
        position = {wx, wy + top_down_height, wz};
    } else {
        pitch_deg = 28.0;
        const auto basis = enhanced::build_camera_basis(
            {{0.0, 0.0, 0.0}, {pitch_deg * 10.0, yaw_deg * 10.0, 0.0}, 1.0}, 800, 600, 550.0, 550.0,
            10.0);
        const auto& vm = basis.view_mat;
        position = {
            pivot[0] - vm[6] * orbit_distance,
            pivot[1] - vm[7] * orbit_distance,
            pivot[2] - vm[8] * orbit_distance,
        };
    }
}

void EditorCamera::apply_free_fly(f64 forward, f64 right, f64 up, f64 look_dx, f64 look_dy,
                                  f64 dt_s, bool boost, bool slow) noexcept {
    yaw_deg = wrap_deg_360(yaw_deg - look_dx * mouse_sensitivity);
    if (mode == EditorCameraMode::top_down) {
        const f64 dt = std::clamp(dt_s, 0.0, 0.25);
        const f64 mult = boost ? 3.0 : (slow ? 0.25 : 1.0);
        const f64 dist = move_speed * mult * dt * std::max(1.0, top_down_height / 3000.0);
        const f64 yr = -yaw_deg * (3.14159265358979323846 / 180.0);
        const f64 fx = std::sin(yr);
        const f64 fz = std::cos(yr);
        const f64 rx = std::cos(yr);
        const f64 rz = -std::sin(yr);
        pivot[0] += (fx * forward + rx * right) * dist;
        pivot[2] += (fz * forward + rz * right) * dist;
        top_down_height = std::clamp(top_down_height + up * dist, 400.0, 50000.0);
        position = {pivot[0], pivot[1] + top_down_height, pivot[2]};
        return;
    }

    pitch_deg = std::clamp(pitch_deg + look_dy * mouse_sensitivity, -89.0, 89.0);
    const f64 dt = std::clamp(dt_s, 0.0, 0.25);
    if (dt <= 0.0) return;

    const auto basis =
        enhanced::build_camera_basis(to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
    const auto& vm = basis.view_mat;
    // Row 2 = forward (+zc), Row 0 = right (+xc), world +Y = up
    f64 mx = vm[6] * forward + vm[0] * right;
    f64 my = vm[7] * forward + vm[1] * right + up;
    f64 mz = vm[8] * forward + vm[2] * right;
    const f64 len = std::sqrt(mx * mx + my * my + mz * mz);
    if (len <= 1e-9) return;
    if (len > 1.0) {
        mx /= len;
        my /= len;
        mz /= len;
    }
    const f64 mult = boost ? 3.0 : (slow ? 0.25 : 1.0);
    const f64 dist = move_speed * mult * dt;
    position[0] += mx * dist;
    position[1] += my * dist;
    position[2] += mz * dist;
    if (mode == EditorCameraMode::orbit) {
        pivot[0] += mx * dist;
        pivot[1] += my * dist;
        pivot[2] += mz * dist;
    }
}

void EditorCamera::apply_orbit_drag(f64 dx, f64 dy) noexcept {
    yaw_deg = wrap_deg_360(yaw_deg - dx * mouse_sensitivity * 1.4);
    pitch_deg = std::clamp(pitch_deg + dy * mouse_sensitivity * 1.4, -85.0, 89.0);
    if (mode == EditorCameraMode::orbit) {
        const auto basis = enhanced::build_camera_basis(
            {{0.0, 0.0, 0.0}, {pitch_deg * 10.0, yaw_deg * 10.0, 0.0}, 1.0}, 800, 600, 550.0, 550.0,
            10.0);
        const auto& vm = basis.view_mat;
        position = {
            pivot[0] - vm[6] * orbit_distance,
            pivot[1] - vm[7] * orbit_distance,
            pivot[2] - vm[8] * orbit_distance,
        };
    }
}

void EditorCamera::apply_pan(f64 dx, f64 dy) noexcept {
    const auto basis =
        enhanced::build_camera_basis(to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
    const auto& vm = basis.view_mat;
    const f64 scale =
        (mode == EditorCameraMode::top_down ? top_down_height : orbit_distance) * 0.0018;
    // Row 0 = screen right, Row 1 = screen down
    const f64 ox = (-vm[0] * dx - vm[3] * dy) * scale;
    const f64 oy = (-vm[1] * dx - vm[4] * dy) * scale;
    const f64 oz = (-vm[2] * dx - vm[5] * dy) * scale;
    position[0] += ox;
    position[1] += oy;
    position[2] += oz;
    pivot[0] += ox;
    pivot[1] += oy;
    pivot[2] += oz;
}

void EditorCamera::apply_zoom(f64 wheel_y) noexcept {
    const f64 factor = std::pow(0.85, wheel_y);
    if (mode == EditorCameraMode::orbit) {
        orbit_distance = std::clamp(orbit_distance * factor, 150.0, 40000.0);
        apply_orbit_drag(0.0, 0.0);
    } else if (mode == EditorCameraMode::top_down) {
        top_down_height = std::clamp(top_down_height * factor, 400.0, 50000.0);
        position = {pivot[0], pivot[1] + top_down_height, pivot[2]};
    } else {
        adjust_speed(wheel_y);
    }
}

void EditorCamera::adjust_speed(f64 wheel_y) noexcept {
    move_speed = std::clamp(move_speed * std::pow(1.25, wheel_y), 150.0, 25000.0);
}

gfx::LisaCamera EditorCamera::to_lisa_camera() const noexcept {
    gfx::LisaCamera cam{};
    if (mode == EditorCameraMode::orbit) {
        const auto basis = enhanced::build_camera_basis(
            {{0.0, 0.0, 0.0}, {pitch_deg * 10.0, yaw_deg * 10.0, 0.0}, 1.0}, 800, 600, 550.0, 550.0,
            10.0);
        const auto& vm = basis.view_mat;
        cam.position = {
            pivot[0] - vm[6] * orbit_distance,
            pivot[1] - vm[7] * orbit_distance,
            pivot[2] - vm[8] * orbit_distance,
        };
        cam.rotation = {pitch_deg * 10.0, yaw_deg * 10.0, 0.0};
    } else if (mode == EditorCameraMode::top_down) {
        cam.position = {pivot[0], pivot[1] + top_down_height, pivot[2]};
        cam.rotation = {890.0, yaw_deg * 10.0, 0.0};
    } else {
        cam.position = position;
        cam.rotation = {pitch_deg * 10.0, yaw_deg * 10.0, 0.0};
    }
    cam.zoom = 1.0;
    return cam;
}

} // namespace rd::mod_tools
