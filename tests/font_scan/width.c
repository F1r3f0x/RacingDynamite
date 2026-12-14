#include "race.h"
#include "surface.h"
#include "platform.h"
#include "geputget.h"
#include <float.h>
#include <string.h>

static uint8_t source[320 * 125], background[320 * 27 + 0x34e], shades[65536];
static int presented;

static int capture(const unsigned char *pixels, int stride, int sx, int sy, int width, int height,
                   GfxSurfaceRecord *surface, int dx, int dy)
{
    int x, y;
    if (pixels != g_gameSurfaceBuffer563DB0 || stride != 320 || width != 320 || height != 200 ||
        sx || sy || dx || dy || surface != &g_nativePrimarySurface)
        ExitProcess(40);
    for (y = 4; y < 29; ++y)
        for (x = 0; x < 320; ++x)
            if (pixels[y * 320 + x] != (x < 142 ? 1 : 2))
                ExitProcess(41);
    ++presented;
    return 1;
}

int main(void)
{
    int i;
    unsigned int control = _controlfp(0, 0);
    g_fonts[0].in_use = 1;
    g_fonts[0].is_proportional = 1;
    g_fonts[0].height = 20;
    g_fonts[0].extra_spacing = 2;
    _controlfp(_PC_64, _MCW_PC);
    if (Font_GetTextWidth(" ", 0) != 6)
        ExitProcess(43);
    _controlfp(_PC_53, _MCW_PC);
    if (Font_GetTextWidth(" ", 0) != 7)
        ExitProcess(44);
    _controlfp(control, _MCW_PC);

    for (i = 0; i < FONT_GLYPH_COUNT; ++i) {
        g_fonts[0].glyph_present[i] = 1;
        g_fonts[0].widths[i] = 4;
    }
    memset(source + 320 * 50, 1, 320 * 25);
    memset(source + 320 * 100, 2, 320 * 25);
    memset(shades + 256, 1, 256);
    memset(shades + 512, 2, 256);
    g_pGameSurfaceBuffer563D40 = source;
    g_variable525E94 = background;
    g_pShadeTable5DFE64 = shades;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_raceViewportMode4949C4 = 1;
    g_surfaceCopyPixels = capture;
    g_SystemFonts[1] = 0;
    g_gameLanguageId = 0;
    Race_DrawLoadingProgress(50);
    if (presented != 1)
        ExitProcess(42);
    return 0;
}
