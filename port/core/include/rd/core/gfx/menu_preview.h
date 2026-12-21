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

int rd_preview_cars(RdPreviewCar out[4], const int32_t *map, int32_t available, int32_t selected,
                    int32_t timer, int32_t direction, double delta);
#ifdef __cplusplus
}
#endif
