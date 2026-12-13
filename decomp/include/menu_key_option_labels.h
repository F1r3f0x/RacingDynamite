#ifndef IGNITION_MENU_KEY_OPTION_LABELS_H
#define IGNITION_MENU_KEY_OPTION_LABELS_H

#include <stddef.h>

typedef struct MenuKeyOptionLabels {
    char ten[4];
    unsigned char digits[40];
    char settings[308];
} MenuKeyOptionLabels;
extern MenuKeyOptionLabels g_menuKeyOptionLabels;
#define g_menuKeyDigitText (g_menuKeyOptionLabels.digits)

typedef char MenuKeyOptionLayout[(sizeof(MenuKeyOptionLabels) == 352 &&
    offsetof(MenuKeyOptionLabels, digits) == 4 &&
    offsetof(MenuKeyOptionLabels, settings) == 44) ? 1 : -1];

#endif
