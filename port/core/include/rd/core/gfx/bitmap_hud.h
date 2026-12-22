#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t *pixels;
    size_t capacity;
    int pitch;
    const uint8_t *font;
    size_t font_size;
} RdBitmapHud;

typedef struct {
    int enabled;
    double x, y, z, angle_x, angle_y;
} RdDebugCoords;

typedef struct {
    int show_fps, fps, recording, confirm, flags;
    int road, squashed, type1, type2;
    double old_ground_y, ground_y, speed;
} RdTelemetry;

int rd_bitmap_text(const RdBitmapHud *hud, int x, int y, const char *text, size_t size, uint8_t color);
void rd_debug_coords(const RdBitmapHud *hud, const RdDebugCoords *state);
void rd_telemetry(const RdBitmapHud *hud, const RdTelemetry *state);

#ifdef __cplusplus
}
#endif
