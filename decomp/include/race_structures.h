#ifndef IGNITION_RACE_STRUCTURES_H
#define IGNITION_RACE_STRUCTURES_H

#include <stdint.h>
#include <stddef.h>

/* Packed runtime layouts documented in docs/ghidra/structs.md (sections 1.3-1.5). */
#pragma pack(push, 1)
typedef struct ChaseCameraConfig {
    double cam_height;                  /* +0x00 */
    double camera_yaw;                  /* +0x08 */
    uint8_t reserved_10[0x18];          /* +0x10 */
    double camera_pitch;                /* +0x28 */
    double chase_cam_dist_factor;       /* +0x30 */
    int32_t cam_param1;                 /* +0x38 */
    int32_t cam_param2;                 /* +0x3C */
    uint8_t reserved_40[0x08];          /* +0x40 */
    double pitch_offset;                /* +0x48 */
    int32_t chase_target_height;        /* +0x50 */
    int32_t chase_camera_distance;      /* +0x54 */
    int32_t viewport_h;                 /* +0x58 */
    int32_t viewport_w;                 /* +0x5C */
    int32_t reserved_60;                /* +0x60 */
    int32_t camera_fov_preset;          /* +0x64 */
    double yaw_lag_angle;               /* +0x68 */
    double pitch_lag_angle;             /* +0x70 */
    double target_pos[3];               /* +0x78 */
    double cam_pos[3];                  /* +0x90 */
    double vehicle_yaw;                 /* +0xA8 */
    double vehicle_pitch;               /* +0xB0 */
    double camera_yaw_desired;          /* +0xB8 */
    double elevation_smooth_offset;     /* +0xC0 */
} ChaseCameraConfig;

typedef struct RacerAiStats {
    double tuning_params[6];            /* +0x00 */
    uint8_t reserved_30[8];             /* +0x30 */
    double curve_influence;             /* +0x38 */
    double slope_influence;             /* +0x40 */
    int32_t sight_lookahead;            /* +0x48 */
    uint8_t reserved_4c[8];             /* +0x4C */
    int32_t last_throttle;              /* +0x54 */
    double segment_lateral_progress;    /* +0x58 */
    int32_t stuck_recovery_ticks;       /* +0x60 */
    int16_t selected_fork_rail;         /* +0x64 */
    int16_t decision_point_mode;        /* +0x66 */
    int32_t prev_section_index;         /* +0x68 */
    double fork_random_roll;            /* +0x6C */
    double smoothed_steering;           /* +0x74 */
} RacerAiStats;

typedef struct GamePlayerDescriptor {
    int32_t car_model_id;               /* +0x00 */
    int32_t controller_kind;            /* +0x04 */
    int32_t input_device;               /* +0x08 */
    int32_t gearbox_or_status;          /* +0x0C */
    int32_t icon_or_state[2];           /* +0x10 */
    int32_t auto_accelerate;            /* +0x18 */
    uint8_t key_bindings[8];            /* +0x1C */
    uint8_t reserved_24[8];             /* +0x24 */
    int32_t viewport_bounds[4];         /* +0x2C */
    char driver_name[16];               /* +0x3C */
} GamePlayerDescriptor;
#pragma pack(pop)

typedef char ChaseCameraConfigSize[(sizeof(ChaseCameraConfig) == 0xC8) ? 1 : -1];
typedef char ChaseCameraConfigTargetOffset[(offsetof(ChaseCameraConfig, target_pos) == 0x78) ? 1 : -1];
typedef char ChaseCameraConfigCamPosOffset[(offsetof(ChaseCameraConfig, cam_pos) == 0x90) ? 1 : -1];
typedef char ChaseCameraConfigYawOffset[(offsetof(ChaseCameraConfig, camera_yaw_desired) == 0xB8) ? 1 : -1];
typedef char RacerAiStatsSize[(sizeof(RacerAiStats) == 0x7C) ? 1 : -1];
typedef char RacerAiStatsCurveOffset[(offsetof(RacerAiStats, curve_influence) == 0x38) ? 1 : -1];
typedef char RacerAiStatsSightOffset[(offsetof(RacerAiStats, sight_lookahead) == 0x48) ? 1 : -1];
typedef char RacerAiStatsLateralOffset[(offsetof(RacerAiStats, segment_lateral_progress) == 0x58) ? 1 : -1];
typedef char RacerAiStatsForkOffset[(offsetof(RacerAiStats, selected_fork_rail) == 0x64) ? 1 : -1];
typedef char RacerAiStatsRollOffset[(offsetof(RacerAiStats, fork_random_roll) == 0x6C) ? 1 : -1];
typedef char RacerAiStatsSteerOffset[(offsetof(RacerAiStats, smoothed_steering) == 0x74) ? 1 : -1];
typedef char GamePlayerDescriptorSize[(sizeof(GamePlayerDescriptor) == 0x4C) ? 1 : -1];
typedef char GamePlayerDescriptorGearboxOffset[(offsetof(GamePlayerDescriptor, gearbox_or_status) == 0x0C) ? 1 : -1];
typedef char GamePlayerDescriptorAutoAccOffset[(offsetof(GamePlayerDescriptor, auto_accelerate) == 0x18) ? 1 : -1];
typedef char GamePlayerDescriptorKeysOffset[(offsetof(GamePlayerDescriptor, key_bindings) == 0x1C) ? 1 : -1];
typedef char GamePlayerDescriptorViewportOffset[(offsetof(GamePlayerDescriptor, viewport_bounds) == 0x2C) ? 1 : -1];
typedef char GamePlayerDescriptorNameOffset[(offsetof(GamePlayerDescriptor, driver_name) == 0x3C) ? 1 : -1];

#endif /* IGNITION_RACE_STRUCTURES_H */
