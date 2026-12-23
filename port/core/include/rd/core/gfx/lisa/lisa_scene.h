#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
uint16_t rd_mesh_radius(const uint8_t *vertex, int32_t remaining, int replacing);
typedef struct {
    const uint8_t *base;
    int32_t sample_span;
} RdTouchRegion;
typedef int32_t (*RdSceneRandom)(uint32_t *);
void rd_scene_finish(const RdTouchRegion *regions, int32_t region_count, uint32_t *checksum,
                     uint32_t *seed, RdSceneRandom draw, int32_t *counter);
void rd_flatten_buckets(uint32_t buckets[6000], const uint32_t *links, uint32_t *output);
int Lisa_PrintVersion(void);
#ifdef __cplusplus
}
#endif
