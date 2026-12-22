#pragma once
#include <rd/core/audio/request.h>
#ifdef __cplusplus
extern "C" {
#endif
enum RdMusicOp {
    RD_MUSIC_PLAYING, RD_MUSIC_SILENCE, RD_MUSIC_MEDIA, RD_MUSIC_INIT,
    RD_MUSIC_RANDOM, RD_MUSIC_PLAY, RD_MUSIC_ENABLE
};
typedef struct RdMenuMusic {
    int32_t poll, level, mode;
} RdMenuMusic;
typedef int32_t (*RdMusicCall)(void*, enum RdMusicOp, int32_t);
void rd_menu_music(RdMenuMusic* state, int32_t steps, int32_t apply, int32_t language,
                   double intro, int32_t enabled, int32_t mode, RdMusicCall call, void* context);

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
    RdSoundConfig sound;
} RdMenuIO;

int32_t rd_menu_track_limit(int32_t tracks, int32_t selected, int32_t* maximum);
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
