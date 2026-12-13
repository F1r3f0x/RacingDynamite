#ifndef IGNITION_MENU_SETTINGS_TEXT_H
#define IGNITION_MENU_SETTINGS_TEXT_H

#include <stddef.h>

typedef struct MenuSoundText {
    char bank_directory[24];
    char continue_prompt[28];
    char missing_card[48];
} MenuSoundText;
typedef char MenuSoundTextLayout[(sizeof(MenuSoundText) == 100 &&
    offsetof(MenuSoundText, continue_prompt) == 24 &&
    offsetof(MenuSoundText, missing_card) == 52) ? 1 : -1];

typedef struct MenuSettingsText {
    char filename[12];
    char palette[24];
    MenuSoundText sound;
} MenuSettingsText;
typedef char MenuSettingsTextLayout[(offsetof(MenuSettingsText, palette) == 12 &&
    offsetof(MenuSettingsText, sound) == 36 && sizeof(MenuSettingsText) == 136) ? 1 : -1];

extern MenuSettingsText g_menuSettingsText;
#define g_menuSettingsFilename (g_menuSettingsText.filename)

#endif
