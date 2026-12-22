#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// Rank sorts the caller's scratch totals in descending order.
int rd_results_rank(int driver, int racers, int32_t *totals);
void rd_results_promote(int stage, int32_t *tier, uint32_t *limit, uint32_t *bonus);
void rd_results_step(int *position, int *width, int mode, int finished, int ghost_cs, double seconds);
// The layer is 320x480, with the large prompt stored at pitch 640.
// Bit zero in row_mask selects first place. Position counts down in Pursue.
void rd_results_blit(const uint8_t *layer, uint8_t *screen, const uint8_t *shades,
                     int width, int height, int page, int mode, unsigned row_mask,
                     int position, int reveal_width);
#ifdef __cplusplus
}
#endif
