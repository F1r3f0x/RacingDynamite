#pragma once
#include <stdint.h>

// Windows stores the last two doubles at offsets 108 and 116. Keep them
// naturally aligned here because the AI passes their addresses to C.
typedef struct {
    double tuning_params[6], reserved_30, curve_influence, slope_influence;
    int32_t model_setting, reserved_4c[2], last_throttle;
    double segment_lateral_progress;
    int32_t stuck_recovery_ticks;
    int16_t selected_fork_rail, decision_point_mode;
    int32_t prev_section_index;
    double fork_random_roll, smoothed_steering;
} RdSplineStats;
