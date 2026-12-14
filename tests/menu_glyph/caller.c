#include "menu.h"
#include <string.h>

static uint8_t tiles[0x9400], pixels[96 * 64];
static MenuBackgroundNode node = {8, 40, 0, 3, 1, NULL};

int main(void)
{
    int i, x, y;
    for (i = 0; i < 256; ++i)
        g_menuCharRemapTable[i] = (uint8_t)(i + 37);
    for (i = 0; i < 16 * 19; ++i)
        tiles[i] = i % 7 ? (uint8_t)(i + 11) : 0;
    memset(pixels, 0xa5, sizeof(pixels));
    g_menuBackgroundBuffer = tiles;
    g_menuDrawSurface = pixels;
    g_menuDrawPitch = 96;
    Menu_DrawBackgroundNode(&node);
    for (y = 0; y < 19; ++y) {
        for (x = 0; x < 16; ++x) {
            uint8_t color = tiles[(18 - y) * 16 + x];
            if (pixels[(y + 3) * 96 + 5 + x] != (color ? (uint8_t)(color + 37) : 0xa5))
                ExitProcess(41);
        }
    }
    return 0;
}
