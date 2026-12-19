/* Exercise Gfx_BuildIntegerTriangleEdge directly through the production link. */
#include <stdint.h>
#include <string.h>
#include "renderer_integer_edges.h"

typedef struct GfxTriangleEdgePacket {
    int32_t x0, y0, x1, y1;
    int32_t texture_u0, texture_v0, texture_u1, texture_v1;
} GfxTriangleEdgePacket;

typedef struct GfxTriangleSpanEdgeRecord {
    int32_t texture_v;
    int32_t texture_u;
    int32_t x;
} GfxTriangleSpanEdgeRecord;

typedef struct GfxTriangleEdgeBufferHeader {
    int32_t start_y;
    int32_t count;
} GfxTriangleEdgeBufferHeader;

extern void Gfx_BuildIntegerTriangleEdge(
    volatile GfxTriangleEdgePacket *edge,
    volatile GfxTriangleEdgeBufferHeader *output);

int main(void)
{
    GfxTriangleEdgePacket edge;
    uint8_t buffer[8 + 12 * 8];
    GfxTriangleEdgeBufferHeader *hdr = (GfxTriangleEdgeBufferHeader *)buffer;
    GfxTriangleSpanEdgeRecord *rows = (GfxTriangleSpanEdgeRecord *)(buffer + 8);

    /* Normal downward edge spanning 3 rows (y: 1.5 -> 4.5, dy = 768) */
    memset(buffer, 0x5a, sizeof(buffer));
    edge.x0 = 10 << 8;
    edge.y0 = (1 << 8) + 128;
    edge.x1 = 16 << 8;
    edge.y1 = (4 << 8) + 128;
    edge.texture_u0 = 2 << 8;
    edge.texture_v0 = 5 << 8;
    edge.texture_u1 = 8 << 8;
    edge.texture_v1 = 14 << 8;

    Gfx_BuildIntegerTriangleEdge(&edge, hdr);
    if (hdr->start_y != 1 || hdr->count != 3)
        return 87;
    if (rows[0].x != 11 || rows[0].texture_u != 3 || rows[0].texture_v != 6)
        return 87;
    if (rows[1].x != 13 || rows[1].texture_u != 5 || rows[1].texture_v != 9)
        return 87;
    if (rows[2].x != 15 || rows[2].texture_u != 7 || rows[2].texture_v != 12)
        return 87;

    /* Small dy <= 8 threshold: slopes must be zeroed. */
    memset(buffer, 0x5a, sizeof(buffer));
    g_triangleIntegerEdge.step_u = 999;
    edge.x0 = 10 << 8;
    edge.y0 = (2 << 8) + 252;
    edge.x1 = 20 << 8;
    edge.y1 = (3 << 8) + 4; /* dy = 8 */
    edge.texture_u0 = 3 << 8;
    edge.texture_v0 = 4 << 8;
    edge.texture_u1 = 15 << 8;
    edge.texture_v1 = 19 << 8;

    Gfx_BuildIntegerTriangleEdge(&edge, hdr);
    if (g_triangleIntegerEdge.step_u != 0 ||
        g_triangleIntegerEdge.step_v != 0 ||
        g_triangleIntegerEdge.step_x != 0)
        return 86;
    if (hdr->start_y != 2 || hdr->count != 1)
        return 87;
    if (rows[0].x != 10 || rows[0].texture_u != 3 || rows[0].texture_v != 4)
        return 87;

    return 0;
}
