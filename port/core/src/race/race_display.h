#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t resolution, size, shadow, last, saw;
    int32_t capture, resolution_changes, viewport_changes, selections, rebuilds;
} RdDisplayKeys;

void rd_display_keys(RdDisplayKeys *state, const uint8_t held[256], double finish);

#ifdef __cplusplus
}
#endif
