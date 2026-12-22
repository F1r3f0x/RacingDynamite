#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t width, height, flare_width, flare_height;
} RdRaceProjection;
RdRaceProjection rd_race_projection(int width, int height);

typedef struct {
    int32_t pitch, sign_pitch;
    const int32_t *rectangles, *coordinates, *text;
} RdHudLayout;
extern const RdHudLayout rd_hud_layouts[3];
int rd_select_hud_layout(int mode, int size, int split);

typedef struct {
    int laps, rank, finished, place;
    double total, current, splits[3];
} RdHudTimes;
typedef struct {
    int handle, x, y;
    char label[48];
} RdHudReadout;
// Two time labels, four clocks, a rank label and a rank.
int rd_hud_readouts(RdHudReadout out[8], const RdHudTimes *times, int layout,
                    int left, int top, int bottom, int mode, int racers, int ordering,
                    int remaining, double countdown);
#ifdef __cplusplus
}
#endif
