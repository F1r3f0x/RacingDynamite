#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t active;
    char text[100];
    int32_t duration_ticks, y_offset, elapsed_ticks, target_player;
} RdRaceNoticeSlot;
typedef struct { int32_t left, right, bottom; } RdNoticeView;
typedef struct { int32_t visible, x, y; } RdRaceTextPosition;
int32_t rd_notice_add(RdRaceNoticeSlot slots[5], const char *text, size_t length,
                      int32_t duration, int32_t interval, int32_t target);
void rd_notice_tick(RdRaceNoticeSlot slots[5]);
void rd_notice_draw(const RdRaceNoticeSlot slots[5], const RdNoticeView players[2],
                    int32_t width, int32_t layout, RdRaceTextPosition output[5]);
int32_t rd_warning_timer(double road_angle, double heading, int32_t timer, double delta);
#ifdef __cplusplus
}
#endif
