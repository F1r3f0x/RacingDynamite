#include "race.h"
#include "surface.h"
#include "platform.h"
#include "resources.h"
#include "geputget.h"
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
    for (y = 0; y < 200; ++y) {
        for (x = 0; x < 320; ++x) {
            int index = y * 320 + x;
            uint8_t value = y < 27 && x >= 104 && x < 295 ? background[index + 0x34e] : 0x53;
            if (y >= 4 && y < 29) {
                int row = (x < 119 ? 50 : 100) + y - 4;
                value = (uint8_t)(3 * source[row * 320 + x] + value);
            }
            if (pixels[index] != value)
                ExitProcess(41);
        }
    }
    ++presented;
    return 1;
}

int main(void)
{
    int i;
    for (i = 0; i < sizeof(source); ++i)
        source[i] = (uint8_t)(i * 13 + 5);
    for (i = 0; i < sizeof(background); ++i)
        background[i] = (uint8_t)(i * 23);
    for (i = 0; i < sizeof(shades); ++i)
        shades[i] = (uint8_t)((i >> 8) * 3 + i);

    memset(g_gameSurfaceBuffer563DB0, 0x53, 320 * 200);
    g_pGameSurfaceBuffer563D40 = source;
    g_variable525E94 = background;
    g_pShadeTable5DFE64 = shades;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_raceViewportMode4949C4 = 1;
    g_surfaceCopyPixels = capture;
    g_SystemFonts[1] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].field_08 = 1; /* Measured width two, splitting the bar at x = 119. */
    Race_DrawLoadingProgress(50);
    if (presented != 1)
        ExitProcess(42);
    return 0;
}
