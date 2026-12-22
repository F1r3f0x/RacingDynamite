#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RdSoundRequest {
    int32_t bank_index, group_index, sample_index, loop_remaining;
    int32_t volume, frequency, priority_bias, retention_mode;
} RdSoundRequest;

typedef int32_t (*RdSubmitSound)(void*, const RdSoundRequest*);
int32_t rd_init_request(RdSoundRequest *req);
int32_t rd_master_volume(int32_t *master, int32_t volume, int32_t disabled);
int32_t rd_voice_slot(int32_t handle, int32_t initialized, int32_t disabled, const int16_t *generations);
int32_t rd_voice_start(const RdSoundRequest *req, int32_t rate, uint32_t slot, int16_t *generation,
                       RdSoundRequest *voice);

#ifdef __cplusplus
}
#endif
