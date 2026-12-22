#pragma once
#include <rd/core/audio/request.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef RdSoundRequest RdMenuRequest;
int32_t rd_menu_play_sound(int32_t enabled, int32_t group, int32_t slot,
                           int32_t volume, int32_t frequency, RdSubmitSound submit, void* context);
#ifdef __cplusplus
}
#endif
