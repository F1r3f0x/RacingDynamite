#ifndef RD_ENHANCED_DEBUG_OVERLAY_HPP
#define RD_ENHANCED_DEBUG_OVERLAY_HPP

#include <rd/core/types.hpp>
#include <rd/enhanced/perf_stats.hpp>

#include <array>
#include <string>

namespace rd::enhanced {

struct DebugNearPlacement {
    i32 plc_index = -1;
    u32 lisa_handle = 0;
    i32 model_type = 0;
    i32 dist = 0;
};

struct DebugViewTelemetry {
    // Car state
    f64 car_x = 0.0;
    f64 car_y = 0.0;
    f64 car_z = 0.0;
    f64 ground_y = 0.0;
    f64 car_yaw_deg = 0.0;
    f64 car_pitch_deg = 0.0;
    f64 car_roll_deg = 0.0;
    f64 car_speed = 0.0;
    i32 gear = 0;
    i32 lap = 0;
    i32 road_section = 0;
    i32 wheel_section = 0;
    i32 tracking_gate = 0;
    i32 chassis_material = 0;
    bool airborne = false;
    bool offroad = false;
    bool wrecked = false;
    bool rear_view = false;
    bool drift = false;

    // Ground surface hit
    bool has_ground_hit = false;
    u32 ground_obj = 0;
    i32 ground_section = 0;
    i32 ground_kind = 0;
    i32 ground_material = 0;

    // Effective camera state (cam_rot_* in LISA tenths of a degree: 3600 = 360 deg)
    f64 cam_x = 0.0;
    f64 cam_y = 0.0;
    f64 cam_z = 0.0;
    f64 cam_rot_x = 0.0;
    f64 cam_rot_y = 0.0;
    f64 cam_rot_z = 0.0;
    f64 cam_zoom = 1.0;
    f64 target_x = 0.0;
    f64 target_y = 0.0;
    f64 target_z = 0.0;
    i32 cam_region = 0;
    i32 lisa_vis_region = 0;
    i32 fov_preset = 0;
    bool orbit_view = false;
    bool wave_view = false;
    bool debug_camera = false;
    bool cinematic = false;

    // Closest linked track placements to car
    std::array<DebugNearPlacement, 3> near_placements{};
    int near_placement_count = 0;
};

struct DebugOverlayData {
    // Scene & mode
    bool in_race = false;
    bool classic_graphics = false;
    bool paused = false;
    bool split_screen = false;
    bool interp_enabled = true;
    bool free_cam_active = false;
    f64 free_cam_speed = 0.0;
    i32 track_index = -1;
    std::string track_name;
    i32 menu_page = 0;
    i32 menu_selection = 0;

    // Display
    i32 win_w = 0;
    i32 win_h = 0;
    i32 render_w = 0;
    i32 render_h = 0;
    i32 classic_w = 0;
    i32 classic_h = 0;
    std::string aspect_label;

    // Time & ticks
    u64 app_ticks = 0;
    u32 race_ticks = 0;
    u32 physics_steps = 0;
    f64 race_seconds = 0.0;
    f64 race_elapsed = 0.0;
    f64 countdown = -1.0;
    f64 interp_alpha = 1.0;
    u32 ai_random = 0;

    // Per-viewport car/camera telemetry
    std::array<DebugViewTelemetry, 2> views{};
    int view_count = 0;

    // Renderer & geometry diagnostics
    bool has_race_stats = false;
    u32 spatial_slots = 0;
    u32 linked_spatial = 0;
    i32 lisa_visible_objects = 0;
    i32 lisa_candidates = 0;
    i32 lisa_draw_commands = 0;
    RaceRenderStats race{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_DEBUG_OVERLAY_HPP
