#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RdSoundConfig {
    int32_t latency_ticks, channels;
    int16_t max_voices;
} RdSoundConfig;
typedef struct RdSoundState {
    int32_t initialized, disabled, latency, channels;
    int16_t voices, mixer_channels;
    int32_t rate, bits, flags, tick, output;
    int16_t generations[256];
} RdSoundState;
typedef enum RdSoundOp {
    RD_BANKS_INIT, RD_DEVICE_OPEN, RD_BUFFERS_INIT, RD_POOL_INIT,
    RD_DEVICE_CLOSE, RD_BUFFERS_FREE, RD_BANKS_FREE,
    RD_OUTPUT_LOCK, RD_OUTPUT_MIX, RD_OUTPUT_UNLOCK
} RdSoundOp;
typedef int32_t (*RdSoundService)(void*, RdSoundOp);
int32_t rd_sound_init(RdSoundState*, const RdSoundConfig*, int32_t rate, RdSoundService, void*);
int32_t rd_sound_shutdown(RdSoundState*, RdSoundService, void*);
int32_t rd_sound_mix(RdSoundState*, RdSoundService, void*);
uint32_t rd_voice_cursor(uint32_t frequency, uint32_t* pos_int, uint32_t* pos_frac, uint32_t divisor);
uint32_t rd_audio_mul_high(uint32_t a, uint32_t b);
void rd_volume_table(int16_t* table, int32_t step);

typedef struct RdSoundRequest {
    int32_t bank_index, group_index, sample_index, loop_remaining;
    int32_t volume, frequency, priority_bias, retention_mode;
} RdSoundRequest;

typedef int32_t (*RdSubmitSound)(void*, const RdSoundRequest*);
typedef void (*RdDeviceAction)(void*);
int32_t rd_suspend_sound(int32_t *initialized, int32_t disabled, RdDeviceAction suspend, void *context);
int32_t rd_resume_sound(int32_t *initialized, int32_t disabled, RdDeviceAction resume, void *context);
int32_t rd_init_request(RdSoundRequest *req);
int32_t rd_master_volume(int32_t *master, int32_t volume, int32_t disabled);
int32_t rd_voice_slot(int32_t handle, int32_t initialized, int32_t disabled, const int16_t *generations);
int32_t rd_voice_start(const RdSoundRequest *req, int32_t rate, uint32_t slot, int16_t *generation,
                       RdSoundRequest *voice);

typedef struct RdSoundSample {
    uint8_t *data;
    int32_t length;
    int32_t bits_per_sample;
    uint32_t chunk_reciprocal;
    int32_t envelope_shift;
    uint8_t envelope[64];
} RdSoundSample;
uint32_t Audio_ComputeReciprocal32(uint32_t divisor);
int32_t rd_audio_convert_sign(RdSoundSample *sample);
int32_t rd_audio_build_envelope(RdSoundSample *sample);

#ifdef __cplusplus
}
#endif
