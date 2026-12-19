/* Exercise Gfx_BuildClippedIntegerTriangleEdge directly through the production link. */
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

typedef struct GfxTriangleViewportState {
    int32_t clip_top_fixed;
    int32_t clip_bottom_integer;
    int32_t clip_top_integer;
    int32_t clip_right_fixed;
    int32_t clip_left_fixed;
    int32_t clip_bottom_fixed;
} GfxTriangleViewportState;

extern volatile GfxTriangleViewportState g_triangleViewportState;

extern void Gfx_BuildClippedIntegerTriangleEdge(
    volatile GfxTriangleEdgePacket *edge,
    volatile GfxTriangleEdgeBufferHeader *output);

int main(void)
{
    GfxTriangleEdgePacket edge;
    uint8_t buffer[8 + 12 * 16];
    GfxTriangleEdgeBufferHeader *hdr = (GfxTriangleEdgeBufferHeader *)buffer;
    GfxTriangleSpanEdgeRecord *rows = (GfxTriangleSpanEdgeRecord *)(buffer + 8);

    g_triangleViewportState.clip_top_integer = 2;
    g_triangleViewportState.clip_top_fixed = 2 << 8;
    g_triangleViewportState.clip_bottom_integer = 6;
    g_triangleViewportState.clip_bottom_fixed = 6 << 8;

    /* Rejected above top */
    memset(buffer, 0x5a, sizeof(buffer));
    edge.x0 = 0; edge.y0 = 0; edge.x1 = 0; edge.y1 = 2 << 8;
    edge.texture_u0 = 0; edge.texture_v0 = 0; edge.texture_u1 = 0; edge.texture_v1 = 0;
    Gfx_BuildClippedIntegerTriangleEdge(&edge, hdr);
    if (hdr->start_y != 2 || hdr->count != 0)
        return 87;

    /* Rejected below bottom */
    memset(buffer, 0x5a, sizeof(buffer));
    edge.x0 = 0; edge.y0 = 6 << 8; edge.x1 = 0; edge.y1 = 8 << 8;
    Gfx_BuildClippedIntegerTriangleEdge(&edge, hdr);
    if (hdr->start_y != 6 || hdr->count != 0)
        return 87;

    /* Clipped on both top and bottom: y goes 0 -> 8, clipped to 2 -> 6 */
    memset(buffer, 0x5a, sizeof(buffer));
    edge.x0 = 0; edge.y0 = 0;
    edge.x1 = 80 << 8; edge.y1 = 8 << 8;
    edge.texture_u0 = 0; edge.texture_v0 = 0;
    edge.texture_u1 = 80 << 8; edge.texture_v1 = 160 << 8;
    Gfx_BuildClippedIntegerTriangleEdge(&edge, hdr);
    if (edge.y0 != (2 << 8) || edge.y1 != (6 << 8))
        return 86;
    if (hdr->start_y != 2 || hdr->count != 4)
        return 87;
    if (rows[0].x != 30 || rows[0].texture_u != 30 || rows[0].texture_v != 60)
        return 87;
    if (rows[3].x != 60 || rows[3].texture_u != 60 || rows[3].texture_v != 120)
        return 87;

    return 0;
}
