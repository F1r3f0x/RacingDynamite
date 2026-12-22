#pragma once
#include <rd/core/gfx/resource_c.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t width, height;
    uint32_t option;
    int32_t clip_left, clip_top, clip_right, clip_bottom, stride, format;
    uint8_t *pixels;
} RdSpriteState;
typedef struct {
    int32_t clip_top_fixed, clip_bottom_integer, clip_top_integer, clip_right_integer;
    int32_t clip_left_integer, clip_bottom_fixed, row_stride, clip_left_fixed, clip_right_fixed;
    int32_t height;
    uint8_t *framebuffer;
    RdSpriteState sprite;
    int32_t left_fixed, top_fixed, right_fixed, bottom_fixed;
} RdSpriteTarget;
int rd_configure(RdSpriteTarget *target, uint8_t *pixels, int stride, int width, int height, unsigned option);
int rd_set_clip(RdSpriteTarget *target, int left, int top, int right, int bottom);
int rd_get_state(const RdSpriteTarget *target, RdSpriteState *state);
int rd_set_state(RdSpriteTarget *target, const RdSpriteState *state);
int rd_close_dispatch(void);
int rd_option_dispatch(unsigned option);
int rd_reserved_dispatch(unsigned option);
int rd_reserved_forward(unsigned option);

typedef struct { int32_t x, y; } RdSpritePoint;
typedef struct { float scale, angle_radians; } RdSpriteTransform;
typedef struct {
    int32_t x0, y0, x1, y1, x2, y2;
    uint32_t texture_u0, texture_v0, texture_u1, texture_v1, texture_u2, texture_v2;
    const uint8_t *texture, *lookup;
} RdSpriteTriangle;
typedef struct {
    const RdSpriteStore *store;
    const RdSpriteTarget *target;
    const uint8_t *lookup;
    void (*triangle)(void *, const RdSpriteTriangle *);
    void *context;
    int standalone;
} RdSpriteDraw;
int rd_draw_dispatch(RdSpriteDraw *draw, const RdSpriteHandle *handle,
                     const RdSpritePoint *position, const RdSpriteTransform *transform);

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

typedef struct { const RdTriangle *triangles; size_t count; } RdDrawBatch;
typedef struct { uint32_t header; const RdDrawBatch *batches; size_t count; } RdDrawGroup;
typedef void (*RdRasterCallback)(void *context, const uint32_t *packet, const uint8_t *page);
int rd_draw_list(const RdDrawGroup *list, size_t count, RdRasterCallback raster, void *context);

void rd_queue_reset(RdDrawQueue *queue);
int rd_queue_face(RdDrawQueue *queue, const RdScreenPoint points[3], const float uv[6],
                  const RdTexture *texture);
// Output must have room for count triangles and be distinct from the packet buffer.
void rd_queue_flush(const RdDrawQueue *queue, RdTriangle *output);
#ifdef __cplusplus
}
#endif
