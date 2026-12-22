#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    uint32_t x, y, u, v;
} RdQuadCorner;
void rd_quad_triangles(int32_t x, int32_t y, int32_t ox, int32_t oy, const int32_t uv[4],
                       int32_t ux, int32_t uy, int32_t vx, int32_t vy, RdQuadCorner corners[6]);
void rd_raster_point(uint8_t *frame, const uint8_t *page, const int32_t *rows,
                     int32_t left, int32_t top, int32_t right, int32_t bottom,
                     int32_t x, int32_t y, uint32_t color, uint32_t shade, int lookup);
#ifdef __cplusplus
}
#endif
