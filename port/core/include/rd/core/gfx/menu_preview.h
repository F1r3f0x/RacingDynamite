#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int32_t model, rotation;
    double distance;
    int32_t x, y;
} RdPreviewCar;

double rd_menu_delta(int32_t now, double *clock);
double rd_preview_delta(int32_t now, double *clock);
int rd_set_view_distance(int32_t *delay, int dist);
void rd_menu_transition(int32_t *delay, double timers[2], int callback, uint8_t event);
int rd_preview_step(int32_t *remaining);
int rd_preview_cars(RdPreviewCar out[4], const int32_t *map, int32_t available, int32_t selected,
                    int32_t timer, int32_t direction, double delta);
#ifdef __cplusplus
}
#endif
