#include "race.h"
#include "menu.h"
#include "platform.h"

static uint8_t pixels[0x25800 + 320 * 480], tiles[0x9358], shades[65536];
static int calls;

static int configure(unsigned char *data, int stride, int width, int height, unsigned int option)
{
    if (stride != 320 || width != 320 || option != 8)
        ExitProcess(44);
    if (!calls) {
        if (data != pixels + 0x25800 || height != 480)
            ExitProcess(45);
    } else {
        if (data != g_gameSurfaceBuffer563DB0 || height != 200)
            ExitProcess(46);
        if (g_menuDrawPitch != 320 || g_menuDrawSurface != pixels + 0x25800)
            ExitProcess(41);
        if (data[(50 + 8) * 320 + 70] != 19 || data[(50 + 65) * 320 + 70] != 19 ||
            data[(50 + 65) * 320 + 102] != 43)
            ExitProcess(42);
    }
    ++calls;
    return 1;
}

int main(void)
{
    int i;
    for (i = 0; i < 65536; ++i)
        shades[i] = (uint8_t)(i >> 8);
    for (i = 0; i < 8; ++i)
        g_SystemFonts[i] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].field_08 = 1;
    g_spriteConfigure = configure;
    g_pGameSurfaceBuffer563D40 = pixels;
    g_pShadeTable5DFE64 = shades;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_gameMode527F6C = 1;
    g_gameLanguageId = 0;
    g_AudioCdTrackMode = 0;
    Menu_ClearBackgroundNodes();
    g_menuBackgroundBuffer = tiles;
    tiles[0x9340] = 19;
    g_menuCharRemapTable[19] = 43;
    Race_DrawPauseMenu();
    if (calls != 2)
        ExitProcess(47);
    return 0;
}
