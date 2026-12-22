#pragma once
#include <rd/core/audio/request.h>
#ifdef __cplusplus
extern "C" {
#endif
enum RdMenuService {
    RD_MENU_MIX, RD_MENU_PALETTE, RD_MENU_CLEAR, RD_MENU_PRESENT, RD_MENU_REBUILD,
    RD_MENU_COPY, RD_MENU_AUDIO_INIT, RD_MENU_BANK, RD_MENU_VOLUME
};
typedef struct RdMenuIO {
    void* context;
    int32_t (*call)(void*, enum RdMenuService, int32_t, int32_t);
    int32_t mode, skip, width, height, depth, buffers, center;
    double zoom;
    int32_t initialized, enabled, preview_audio, volume;
    struct { int32_t latency_ticks, channels; int16_t max_voices; } sound;
} RdMenuIO;

int32_t rd_menu_update_audio(RdMenuIO*);
int32_t rd_menu_poll_audio(RdMenuIO*);
void rd_menu_init_audio(RdMenuIO*);
void rd_menu_volume(RdMenuIO*, int32_t level);
void rd_menu_init_display(RdMenuIO*);
void rd_menu_flip(RdMenuIO*);

typedef RdSoundRequest RdMenuRequest;
int32_t rd_menu_play_sound(int32_t enabled, int32_t group, int32_t slot,
                           int32_t volume, int32_t frequency, RdSubmitSound submit, void* context);
#ifdef __cplusplus
}
#endif
