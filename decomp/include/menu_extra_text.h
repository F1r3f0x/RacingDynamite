#ifndef IGNITION_MENU_EXTRA_TEXT_H
#define IGNITION_MENU_EXTRA_TEXT_H

/* Writable menu messages and credit names start at .data + 0x6ac. */
enum {
    MenuExtraTextOriginalLowWord = 0xc6ac,
    MenuExtraTextSize = 0x142d,
    MenuExtraTextEmptyOffset = 44 + 0x1404
};
typedef struct MenuExtraTextStorage {
    char driver_tags[11][4];
    char text[MenuExtraTextSize];
    char startup_names[0x152];
} MenuExtraTextStorage;
extern MenuExtraTextStorage g_menuExtraTextStorage;

#endif
