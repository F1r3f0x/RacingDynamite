#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdMenuRequest {
    int32_t bank_index, group_index, sample_index, loop_remaining;
    int32_t volume, frequency, priority_bias, retention_mode;
} RdMenuRequest;
typedef int32_t (*RdSubmitSound)(void*, const RdMenuRequest*);
int32_t rd_menu_play_sound(int32_t enabled, int32_t group, int32_t slot,
                           int32_t volume, int32_t frequency, RdSubmitSound submit, void* context);
#ifdef __cplusplus
}
#endif
