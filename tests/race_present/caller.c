#include "race.h"
#include "surface.h"
#include "platform.h"
#include "resources.h"
#include "geputget.h"

static uint8_t pixels[320 * 125], background[320 * 27 + 0x34e], shades[65536];
static int primary, copies, displays;

static int changed(GfxSurfaceRecord *surface)
{
    if (primary || surface != &g_nativeType1Surfaces[0] || surface->restore_marker != 123 ||
        copies != 2 || displays)
        ExitProcess(42);
    ++displays;
    return -1;
}

static int stale(GfxSurfaceRecord *surface)
{
    ExitProcess(43);
    return 0;
}

static int capture(const unsigned char *src, int stride, int sx, int sy, int width, int height,
                   GfxSurfaceRecord *surface, int dx, int dy)
{
    if (src != g_gameSurfaceBuffer563DB0 || stride != 320 || width != 320 || height != 200 ||
        sx || sy || dx || dy)
        ExitProcess(40);
    if (surface != (primary ? &g_nativePrimarySurface : &g_nativeType1Surfaces[0]))
        ExitProcess(41);
    ++copies;
    surface->restore_marker = 123;
    g_surfacePresent = changed;
    g_raceViewportMode4949C4 = !primary;
    return -1;
}

int main(void)
{
    g_pGameSurfaceBuffer563D40 = pixels;
    g_variable525E94 = background;
    g_pShadeTable5DFE64 = shades;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_surfaceCopyPixels = capture;
    g_SystemFonts[1] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].field_08 = 1;
    for (primary = 1; primary >= 0; --primary) {
        g_raceViewportMode4949C4 = primary;
        g_surfacePresent = stale;
        Race_DrawLoadingProgress(50);
    }
    if (copies != 2 || displays != 1)
        ExitProcess(44);
    return 0;
}
