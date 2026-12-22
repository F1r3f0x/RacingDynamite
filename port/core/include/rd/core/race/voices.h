#pragma once
#include <rd/core/audio/request.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double leader_x, leader_z, second_x, second_z, timer;
    int32_t split, merged, finish0, finish1, follow, camera, track;
} RdListeners;

typedef struct {
    int32_t volume, frequency;
} RdVoice;

typedef struct {
    double x, z, rpm, speed;
    int32_t wreck, rolling, submerged, airborne, material;
    const int8_t *curve[4];
    int32_t ghost, ghost_x, ghost_z;
    RdVoice engine[2], road[2], opponent;
} RdCarAudio;

extern const float rd_flyby[108];
void rd_car_audio(const RdListeners *l, RdCarAudio *s);
int32_t rd_spatial_sound(const RdListeners *l, const RdSoundRequest *input, float source_x,
                         float source_z, RdSubmitSound submit, void *context);
int32_t rd_scenery_volume(const RdListeners *l, int32_t source_x, int32_t source_z, uint32_t slot);

#ifdef __cplusplus
}
#endif
