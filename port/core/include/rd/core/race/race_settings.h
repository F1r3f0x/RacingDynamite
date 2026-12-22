#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void rd_save_race_settings(int32_t game, int32_t racers, int32_t network,
                           int32_t *order, uint32_t *seed, float (*draw)(uint32_t *),
                           int32_t screen, int32_t resolution, int32_t *size, int32_t *mode);

#ifdef __cplusplus
}
#endif
