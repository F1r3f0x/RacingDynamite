#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t pos_x, pos_y, pos_z;
    int32_t rot_x, rot_y, rot_z;
} RdPosKeyframe;

void rd_pos_prepare(RdPosKeyframe *frames, int32_t count);
void rd_pos_step(const RdPosKeyframe *frames, int32_t count, int32_t *cursor,
                 int32_t position[3], int32_t parameter[3], void *context,
                 int (*move)(void *), void (*log_error)(const char *));

#ifdef __cplusplus
}
#endif
