#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t current_road_node_index, completed_laps, quarter_node_progress_gate;
    int32_t current_standing_rank, finish_order_group;
    double race_time_snapshot;
    int32_t has_quit_or_finished, race_progress_adjustment;
} RdStanding;
void rd_standings(RdStanding *racers, int32_t count, int32_t nodes, int32_t mode,
                  double elapsed, const int32_t *fallback, int ghost, int16_t progress,
                  int32_t *result, uint32_t *reset);

typedef struct {
    int32_t laps, done, rank, place, blocked;
    char name[17];
    double rear_x, y, rear_z, x, z;
} RdEliminationCar;
typedef struct {
    int32_t remaining, event, quitting, angle, debounce;
    double timer;
    uint32_t shake[8];
} RdElimination;
struct SceneryParticle;
typedef struct {
    void *context;
    void (*publish)(void *, const struct SceneryParticle *);
    void (*sound)(void *, int32_t bank, int32_t group, int32_t sample, int32_t loops,
                  int32_t volume, int32_t frequency, int32_t priority, float x, float z);
    void (*notify)(void *, const char *, int32_t duration, int32_t interval, int32_t target);
} RdEliminationEffects;
int rd_eliminate(RdElimination *state, RdEliminationCar *cars, int count, int split,
                 int network, int language, const RdEliminationEffects *effects);
#ifdef __cplusplus
}
#endif
