#include "menu.h"

extern struct MenuBackgroundStorage g_menuBackgroundStorage;
static uint8_t tiles[0x9358], pixels[160 * 96];
static MenuBackgroundNode lower = {32, 80, 2, 0, 0, NULL};
static MenuBackgroundNode middle = {32, 80, 1, 0, 0, &lower};
static MenuBackgroundNode upper = {32, 80, 0, 0, 0, &middle};

int main(void)
{
    g_menuBackgroundBuffer = tiles;
    tiles[0x390 + 18 * 16] = 93;
    tiles[0x9340] = 27;
    g_menuBackgroundStorage.head = &upper;
    Menu_DrawBackground(pixels, 160);
    if (pixels[38 * 160 + 93] != 93 || pixels[27 * 160 + 45] != 27)
        ExitProcess(42);

    memset(pixels, 0, sizeof(pixels));
    upper.next = NULL;
    middle.next = &upper;
    lower.next = &middle;
    g_menuBackgroundStorage.head = &lower;
    Menu_DrawBackground(pixels, 160);
    if (pixels[38 * 160 + 93] != 0 || pixels[57 * 160 + 93] != 93)
        ExitProcess(43);
    return 0;
}
