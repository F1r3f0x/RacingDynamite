#ifndef RD_ENHANCED_FREE_CAMERA_HPP
#define RD_ENHANCED_FREE_CAMERA_HPP

#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/lisa_projection.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rd::enhanced {

struct FreeCameraController {
    bool active = false;
    std::array<f64, 3> position{0.0, 200.0, 0.0};
    f64 yaw_deg = 0.0;
    f64 pitch_deg = 0.0;
    f64 move_speed = 1800.0;
    f64 mouse_sensitivity = 0.15;

    static f64 wrap_deg_360(f64 deg) noexcept {
        f64 r = std::fmod(deg, 360.0);
        if (r < 0.0) r += 360.0;
        return r;
    }

    static f64 wrap_deg_signed(f64 deg) noexcept {
        f64 r = std::fmod(deg, 360.0);
        if (r > 180.0) r -= 360.0;
        if (r < -180.0) r += 360.0;
        return r;
    }

    void sync_from_camera(const gfx::LisaCamera& cam) noexcept {
        position = cam.position;
        pitch_deg = std::clamp(wrap_deg_signed(cam.rotation[0] * 0.1), -89.0, 89.0);
        yaw_deg = wrap_deg_360(cam.rotation[1] * 0.1);
    }

    gfx::LisaCamera to_lisa_camera() const noexcept {
        gfx::LisaCamera cam{};
        cam.position = position;
        cam.rotation = {pitch_deg * 10.0, yaw_deg * 10.0, 0.0};
        cam.zoom = 1.0;
        return cam;
    }

    void apply_mouse_look(f64 rel_x, f64 rel_y) noexcept {
        // In build_camera_basis(), decreasing yaw turns forward toward screen-right (-cos(yaw), 0, sin(yaw))
        // and increasing pitch tilts the view downward.
        yaw_deg = wrap_deg_360(yaw_deg - rel_x * mouse_sensitivity);
        pitch_deg = std::clamp(pitch_deg + rel_y * mouse_sensitivity, -89.0, 89.0);
    }

    void adjust_speed(f64 wheel_y) noexcept {
        move_speed = std::clamp(move_speed * std::pow(1.25, wheel_y), 100.0, 20000.0);
    }

    void step_movement(f64 forward, f64 right, f64 up, f64 dt_s, bool boost, bool slow) noexcept {
        const f64 dt = std::clamp(dt_s, 0.0, 0.25);
        if (dt <= 0.0) return;

        const CameraBasis basis =
            build_camera_basis(to_lisa_camera(), 800, 600, 550.0, 550.0, 10.0);
        const auto& vm = basis.view_mat;
        // Row 2 = camera forward (+zc), Row 0 = camera right (+xc), world +Y = up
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
    }
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_FREE_CAMERA_HPP
