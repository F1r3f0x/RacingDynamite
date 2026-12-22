#pragma once
#include <stdint.h>
#include <rd/core/race/spline_stats.h>
#ifdef __cplusplus
extern "C" {
#endif

// One 12-byte xyz per vertex, one 44-byte polygon per triangle.
void rd_track_centroid(const void *vertices, int32_t vertex_count, const void *triangles,
                       int32_t triangle_count, const int32_t world[3], int32_t center[2]);
void rd_spline_directions(const int32_t start[3], const int32_t end[3],
                          const int32_t next_start[3], const int32_t next_end[3],
                          float heading[8], int32_t inset[4]);
typedef struct {
    int32_t player[2]; // model, controller kind
    int32_t adjustment;
    char name[16];
} RdOpponent;
int rd_setup_opponents(RdOpponent *rows, int count, int style, double passing[11]);
void rd_spline_stats(int model, int tier, const double *passing, RdSplineStats *out);
uint32_t rd_spline_seed(double position_x);

extern const int16_t g_aiLookaheadOffsets[6];
void rd_ai_choose_fork(int track, int section, double bias, double *roll_out,
                       int16_t *rail, int16_t *mode, uint32_t *seed, int32_t (*draw)(uint32_t *));
double rd_ai_steering(double aim, double yaw, double motion, double curvature,
                      int model, int tier, double *heading);
double rd_ai_pass(double steering, double curvature, double angle, double range_factor,
                  double nearest_dist, double progress);
int rd_ai_speed_limit(int track, int section, double speed, double metric, int *braking);

// A lookup reads the live row. Missing rails return zero, markers one, roads two.
typedef int (*RdSplineRead)(const void *, int, int);
int rd_find_spline(const void *rows, RdSplineRead read, int32_t count, int32_t track,
                   int16_t section, int16_t rail, int16_t step, int16_t result[2]);

#ifdef __cplusplus
}
#endif
