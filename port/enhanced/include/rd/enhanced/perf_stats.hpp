#ifndef RD_ENHANCED_PERF_STATS_HPP
#define RD_ENHANCED_PERF_STATS_HPP

#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <string>

namespace rd::enhanced {

struct RaceRenderStats {
    i32 render_w = 0;
    i32 render_h = 0;
    i32 view_count = 0;
    i32 hud_scale = 1;
    i32 seam_radius = 0;
    f64 scale_x = 0.0;
    f64 scale_y = 0.0;
    f64 depth_bias = 0.0;
    u32 total_objects = 0;
    u32 candidate_objects = 0;
    u32 frustum_culled_objects = 0;
    u32 opaque_tris = 0;
    u32 blend_tris = 0;
    u32 culled_depth_tris = 0;
    u32 culled_near_tris = 0;
    u32 culled_backface_tris = 0;
    bool stitch_enabled = false;
    u32 stitch_tris_cached = 0;
    u32 stitch_tris_drawn = 0;
    u32 draw_calls = 0;
    u32 blend_batches = 0;
    u32 texture_barriers = 0;
    u32 snapshot_blits = 0;
    f64 snapshot_mpix = 0.0;
    u32 sheet_uploads = 0;
    u32 lut_uploads = 0;
    u32 overlay_uploads = 0;
    f64 sync_ms = 0.0;
    f64 cull_xform_ms = 0.0;
    f64 scene_draw_ms = 0.0;
    f64 seam_ms = 0.0;
    f64 hud_overlay_ms = 0.0;
    f64 resolve_ms = 0.0;
    f64 total_ms = 0.0;
};

struct PerfOverlayData {
    static constexpr std::size_t kHistorySize = 120;

    // Smoothed and rolling frame stats
    f64 fps = 0.0;
    f64 fps_1pct_low = 0.0;
    f64 frame_ms = 0.0;
    f64 frame_min_ms = 0.0;
    f64 frame_max_ms = 0.0;

    // Main-loop stage timings (ms)
    f64 sim_ms = 0.0;
    f64 audio_ms = 0.0;
    f64 render_ms = 0.0;
    f64 ui_ms = 0.0;
    f64 swap_ms = 0.0;
    f64 pace_ms = 0.0;

    // Simulation cadence & interpolation
    f64 sim_hz = 0.0;
    f64 interp_alpha = 1.0;
    i32 sim_steps_last = 0;

    // Frame-time sparkline ring buffer (newest at (history_head + kHistorySize - 1) % kHistorySize)
    std::array<f32, kHistorySize> frame_history_ms{};
    std::size_t history_count = 0;
    std::size_t history_head = 0;
    f32 target_frame_ms = 16.67f;

    // Running environment & active configuration
    std::string build_info;
    std::string gl_renderer;
    std::string gl_version;
    std::string video_driver;
    std::string display_info;
    std::string settings_info;
    std::string scene_info;

    // Detailed race renderer breakdown (valid when Enhanced GL race is active)
    bool has_race_stats = false;
    RaceRenderStats race{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_PERF_STATS_HPP
