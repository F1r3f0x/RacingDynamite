#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t model, section, rank, done, place;
    double animation;
} RdProgressCar;
typedef struct {
    uint32_t cars[12], flashes[10], short_bar, tall_bar, leader;
} RdProgressSprites;
typedef struct {
    uint32_t sprite;
    int32_t x, y;
} RdProgressDraw;

typedef uint32_t (*RdLoadProgressSprite)(void *, int wide, int offset, int pitch, int w, int h);
void rd_progress_assets(RdProgressSprites *sprites, RdLoadProgressSprite load, void *ctx);
int rd_progress_draw(const RdProgressSprites *sprites, const RdProgressCar *cars, int count,
                     int player, int left, int top, int mode, int sections, double elapsed,
                     RdProgressDraw draws[18]);
double rd_progress_step(double frame);
#ifdef __cplusplus
}
#endif
