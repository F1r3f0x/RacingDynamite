#ifndef IGNITION_STARTUP_TEXT_H
#define IGNITION_STARTUP_TEXT_H

#include <stddef.h>

typedef struct SystemFontText {
    char fontHandleError[36];
    char smallFont[16];
    char miniFont[16];
    char blueGreyFont[28];
    char redGreyFont[28];
    char blueLightFont[28];
    char blueDarkFont[28];
    char redLightFont[28];
    char redDarkFont[28];
    char paletteError[32];
    char paletteFile[8];
    char secondPictureError[36];
    char secondPictureFile[16];
    char pictureError[36];
    char pictureFile[16];
} SystemFontText;

typedef struct GameStartupText {
    char banner[36];
    char graphicsError[28];
    SystemFontText fonts;
} GameStartupText;

extern GameStartupText g_gameStartupText;
#define g_systemFontText (g_gameStartupText.fonts)

typedef char StartupText_BannerOffset[(offsetof(GameStartupText, banner) == 0) ? 1 : -1];
typedef char StartupText_ErrorOffset[(offsetof(GameStartupText, graphicsError) == 36) ? 1 : -1];
typedef char StartupText_FontsOffset[(offsetof(GameStartupText, fonts) == 64) ? 1 : -1];
typedef char StartupText_Size[(sizeof(GameStartupText) == 444) ? 1 : -1];

#endif
