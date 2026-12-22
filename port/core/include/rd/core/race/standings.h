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
} RdEliminationCar;
typedef struct {
    int32_t remaining, event, quitting, angle, debounce;
    double timer;
    uint32_t shake[8];
    char message[100];
} RdElimination;
int rd_eliminate(RdElimination *state, RdEliminationCar *cars, int count, int split,
                 int network, int language);
#ifdef __cplusplus
}
#endif
