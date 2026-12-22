#pragma once
#include <rd/core/gfx/resource_c.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct { int32_t x, y, z; } RdScreenPoint;
typedef struct {
    uint32_t width, height, u, v;
    const uint8_t *page;
} RdTexture;
typedef struct {
    RdScreenPoint point[3];
    const uint8_t *page;
    uint32_t uv[6];
} RdTriangle;
typedef struct {
    uint32_t heads[1024];
    uint32_t count, capacity;
    uint32_t *next;
    RdTriangle *packets;
} RdDrawQueue;

void rd_queue_reset(RdDrawQueue *queue);
int rd_queue_face(RdDrawQueue *queue, const RdScreenPoint points[3], const float uv[6],
                  const RdTexture *texture);
// Output must have room for count triangles and be distinct from the packet buffer.
void rd_queue_flush(const RdDrawQueue *queue, RdTriangle *output);
#ifdef __cplusplus
}
#endif
