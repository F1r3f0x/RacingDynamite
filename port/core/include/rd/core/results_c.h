#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
void rd_results_step(int *position, int *width, int mode, int finished, int ghost_cs, double seconds);
// The layer is 320x480, with the large prompt stored at pitch 640.
// Bit zero in row_mask selects first place. Position counts down in Pursue.
void rd_results_blit(const uint8_t *layer, uint8_t *screen, const uint8_t *shades,
                     int width, int height, int page, int mode, unsigned row_mask,
                     int position, int reveal_width);
#ifdef __cplusplus
}
#endif
