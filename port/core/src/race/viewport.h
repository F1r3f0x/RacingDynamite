#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The right and bottom bounds in the Windows player records are exclusive.
typedef struct {
    int32_t left, top, right, bottom;
} RdPlayerView;

int32_t rd_viewport_arrow(double countdown);
int32_t rd_viewport_background(uint8_t *pixels, int32_t width, int32_t height,
                               const RdPlayerView views[2], int32_t split, int32_t orbit,
                               int32_t track, int32_t section, int32_t projection);
void rd_viewport_divider(uint8_t *pixels, int32_t width, int32_t height);

#ifdef __cplusplus
}
#endif
