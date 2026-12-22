#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
enum RdRasterHandler {
    RD_CLEAR, RD_POINT, RD_LINE, RD_TRIANGLE, RD_AFFINE, RD_PERSPECTIVE_TRIANGLE
};
typedef struct {
    void *user;
    const uint32_t *(*next)(void *);
    int (*draw)(void *, enum RdRasterHandler);
} RdRasterQueue;
int32_t rd_race_execute(const RdRasterQueue *context);
void rd_scene_reset(uint32_t packet[10]);
void rd_immediate_point(uint32_t packet[10], int32_t x, int32_t y, uint32_t color);
void rd_immediate_line(uint32_t packet[10], int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color);
void rd_mirror_view(uint8_t *pixels, int32_t width, int32_t left, int32_t top, int32_t right, int32_t bottom);

typedef struct {
    int32_t step_forward, step_backward;
} RdWidthSteps;
typedef struct {
    int32_t width, height, rows[600];
    RdWidthSteps steps[3];
    int32_t perspective_steps[17];
    float perspective_reciprocals[17], perspective_scale;
} RdRasterState;
int32_t rd_raster_tables(RdRasterState *state, uint32_t reciprocals[15002],
                         int32_t width, int32_t height, int32_t mode);
int32_t rd_raster_bridge(RdRasterState *state, uint32_t reciprocals[15002],
                         int32_t width, int32_t height, int32_t mode);

typedef struct {
    int32_t left, top, right, bottom, projection_y;
    uint32_t orientation, active_shade, shade, transparency;
    int32_t perspective;
} RdSceneView;
enum {
    RD_MIP = 1, RD_ADAPTIVE = 2, RD_PERSPECTIVE = 4, RD_EXTENDED = 8
};
typedef struct {
    uint32_t normal, extended;
    int32_t quarter, remainder, primary_count, secondary_count;
} RdHandlers;
RdHandlers rd_select_handlers(int32_t bias, int32_t expansion_mode, int32_t batch, int32_t reset);
typedef struct {
    int32_t bucket, slot, z0, z1, z2, uv[6];
    uint32_t opcode, mip, offset;
} RdOpaque;
// Returns -1 for invalid tile coordinates, zero for culling, one for emission.
int rd_opaque(const RdSceneView *view, uint32_t flags, int16_t material,
              const int32_t vertices[9], const int32_t uv[6], uint32_t offset,
              int expanded, RdOpaque *out);
// Rectangle and extent are packet-relative offsets, texture is sheet-relative.
int rd_emit_scene(const RdSceneView *view, uint32_t header, int16_t material,
                  const int32_t xyz[9], const uint32_t payload[7],
                  uint32_t output[18], int32_t *bucket);
// Input vertices are in polygon order. Return the emitted byte count or
// zero when culled. The caller owns the draw list and texture bindings.
int rd_emit_primitive(uint32_t header, int16_t material, const uint32_t xyz[6],
                      const uint32_t payload[3], uint32_t shade_page,
                      uint32_t packet[10], int32_t *bucket);
typedef struct {
    uint32_t x, y, u, v;
} RdQuadCorner;
void rd_quad_triangles(int32_t x, int32_t y, int32_t ox, int32_t oy, const int32_t uv[4],
                       int32_t ux, int32_t uy, int32_t vx, int32_t vy, RdQuadCorner corners[6]);
typedef struct {
    uint8_t *frame;
    const uint8_t *page;
    const int32_t *rows;
    int32_t width, left, top, right, bottom;
} RdRasterTarget;
void rd_raster_triangle(const RdRasterTarget *target, const uint32_t reciprocals[15002],
                        uint32_t opcode, const int32_t xy[6], const uint32_t shades[3],
                        uint32_t color, uint32_t shading);
void rd_raster_clear(const RdRasterTarget *target, uint32_t color, uint32_t shading);
void rd_raster_line(const RdRasterTarget *target, uint32_t opcode,
                    int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                    uint32_t color, uint32_t shading, const uint32_t attributes[2]);
void rd_raster_point(uint8_t *frame, const uint8_t *page, const int32_t *rows,
                     int32_t left, int32_t top, int32_t right, int32_t bottom,
                     int32_t x, int32_t y, uint32_t color, uint32_t shade, int lookup);
#ifdef __cplusplus
}
#endif
