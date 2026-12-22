#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// Mesh positions and list entries are byte offsets from the start of MSH.
// Zero terminates each list. Every polygon follows at least a mesh header.
typedef struct {
    uint32_t first, count;
} RdPolygonRun;
int32_t rd_group_count(const uint8_t *mesh, uint32_t size, uint32_t first, int32_t total);
void rd_group_cells(const uint8_t *mesh, RdPolygonRun marker, uint32_t *coords, uint32_t *layers);
int rd_group_duplicate(const uint32_t *coords, const uint32_t *layers, int32_t i);
uint32_t rd_group_matches(const uint8_t *mesh, RdPolygonRun run, const uint32_t xy[2],
                          int32_t layer, uint32_t *out);
void rd_group_update(uint8_t *mesh, uint32_t size, int32_t count, const uint32_t *coords,
                     const uint32_t *layers, const uint32_t *items, uint32_t *previous, uint32_t *current);
#ifdef __cplusplus
}
#endif
