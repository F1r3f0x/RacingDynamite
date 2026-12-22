#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t origin_x, origin_z, left_slope, right_slope, span_z;
} RdSpatialSpan;

typedef struct {
    int32_t best, best_kind;
} RdSpatialRank;

int rd_spatial_contains(const RdSpatialSpan *node, int positive, int32_t x, int32_t z);
int32_t rd_spatial_height(int32_t translation, int32_t a, int32_t b, int32_t c);
int rd_spatial_choose(RdSpatialRank *rank, int32_t kind, int32_t height, int32_t y);

#ifdef __cplusplus
}
#endif
