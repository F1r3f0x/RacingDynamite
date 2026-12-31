#ifndef RD_MOD_TOOLS_EDITOR_CAMERA_HPP
#define RD_MOD_TOOLS_EDITOR_CAMERA_HPP

#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <rd/core/types.hpp>

#include <array>

namespace rd::mod_tools {

enum class EditorCameraMode : u8 {
    free_fly = 0,
    orbit = 1,
    top_down = 2,
};

struct EditorCamera {
    EditorCameraMode mode = EditorCameraMode::free_fly;
    std::array<f64, 3> position{25600.0, 600.0, 25600.0};
    std::array<f64, 3> pivot{25600.0, 0.0, 25600.0};
    f64 yaw_deg = 0.0;
    f64 pitch_deg = 20.0; // Positive tilts downward in build_camera_basis()
    f64 orbit_distance = 1600.0;
    f64 top_down_height = 6000.0;
    f64 move_speed = 2400.0;
    f64 mouse_sensitivity = 0.18;

    void sync_from_camera(const gfx::LisaCamera& cam) noexcept;
    void set_mode(EditorCameraMode next) noexcept;
    void focus_on(f64 wx, f64 wy, f64 wz, f64 dist = 1200.0) noexcept;
    void apply_free_fly(f64 forward, f64 right, f64 up, f64 look_dx, f64 look_dy, f64 dt_s,
                        bool boost, bool slow) noexcept;
    void apply_orbit_drag(f64 dx, f64 dy) noexcept;
    void apply_pan(f64 dx, f64 dy) noexcept;
    void apply_zoom(f64 wheel_y) noexcept;
    void adjust_speed(f64 wheel_y) noexcept;
    gfx::LisaCamera to_lisa_camera() const noexcept;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_EDITOR_CAMERA_HPP
