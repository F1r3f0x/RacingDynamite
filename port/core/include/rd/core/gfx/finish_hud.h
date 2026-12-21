#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdFinishTransform { float scale, angle_radians; } RdFinishTransform;
typedef struct RdFinishHud {
    uint32_t age[2], timers[20], sounded[2];
    int frames[2], x[20], y[20];
    RdFinishTransform transform;
} RdFinishHud;

typedef struct RdFinishDraw {
    int place, x, y, sound;
    float scale;
} RdFinishDraw;

void rd_finish_reset(RdFinishHud *state);
void rd_finish_tick(RdFinishHud *state);
void rd_finish_advance(RdFinishHud *state, double timer, double delta, int first, int second);
RdFinishDraw rd_finish_draw(RdFinishHud *state, int player, int mode, int racers,
                            int place, int done, double timer, int left, int right,
                            int top, int bottom, uint32_t *seed);
#ifdef __cplusplus
}
#endif
