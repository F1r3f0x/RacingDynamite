#ifndef IGNITION_MENU_AUDIO_CHOICE_LABELS_H
#define IGNITION_MENU_AUDIO_CHOICE_LABELS_H
#include <stddef.h>
typedef struct MenuAudioChoiceLabels {
    char eleven[4];
    char default_pool[8];
    char random[8];
    char cd_track[12];
} MenuAudioChoiceLabels;
extern MenuAudioChoiceLabels g_menuAudioChoiceLabels;
typedef char MenuAudioChoiceLayout[(sizeof(MenuAudioChoiceLabels)==32 &&
    offsetof(MenuAudioChoiceLabels, default_pool)==4 &&
    offsetof(MenuAudioChoiceLabels, random)==12 &&
    offsetof(MenuAudioChoiceLabels, cd_track)==20) ? 1 : -1];
#define g_memDefaultPoolName (g_menuAudioChoiceLabels.default_pool)
#endif
