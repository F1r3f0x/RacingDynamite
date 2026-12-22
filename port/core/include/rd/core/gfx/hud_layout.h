#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// The right and bottom bounds in the Windows player records are exclusive.
typedef struct {
    int32_t left, top, right, bottom;
} RdPlayerView;

typedef struct {
    int32_t width, height, scale_x, scale_y, depth_bias;
} RdRaceDisplay;
RdRaceDisplay rd_race_display(int mode);
int rd_player_views(RdPlayerView views[2], int width, int height, int size, int split);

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
