#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t last, accumulated;
} RdGameClock;

typedef struct {
    double accumulator, seconds;
    int32_t rate;
    uint32_t sum, count, origin;
} RdRaceClock;

uint32_t rd_game_time(RdGameClock *clock, int active, int available, long long start,
                      long long counter, long long frequency, uint32_t fallback);
double rd_timer_delta(RdRaceClock *clock, uint32_t tick, int32_t paused, int32_t mode);

#ifdef __cplusplus
}
#endif
