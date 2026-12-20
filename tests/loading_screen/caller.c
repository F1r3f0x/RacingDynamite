#include "race.h"
#include "surface.h"
#include "platform.h"
#include "resources.h"
#include "geputget.h"
#include "menu.h"
#include "game_saved_settings.h"

extern int g_CurrentTrackIndex;
extern void Race_DrawLoadingScreen(void);

static uint8_t workspace[480001], picture[64000 + 0x34e], shades[65536];
static uint8_t tiles[37720], palette[776];
static int32_t table[4] = {0, 0, 16, 12};
static int draws, copies, configs, cursor_x;

static int configure(unsigned char *pixels, int stride, int width, int height, unsigned int option)
{
    if (stride != 320 || width != 320 || height != (configs == 1 ? 480 : 200) ||
        pixels != (configs == 1 ? workspace : g_gameSurfaceBuffer563DB0) || option != 8)
        ExitProcess(40);
    ++configs;
    return 0;
}

static int draw(GfxSpriteHandle *handle, Point2D *position, const GfxSpriteTransform *transform)
{
    if (draws < 4) {
        if (position->x != ((draws & 1) ? 304 * 256 : 0) ||
            position->y != ((draws & 2) ? 188 * 256 : 0))
            ExitProcess(41);
    } else {
        cursor_x = position->x;
        if (position->y != 256)
            ExitProcess(42);
    }
    ++draws;
    return 0;
}

static int set_palette(const unsigned char *rgb)
{
    if (rgb != palette + 8)
        ExitProcess(43);
    return 0;
}

static int capture(const unsigned char *src, int stride, int sx, int sy, int width, int height,
                   GfxSurfaceRecord *surface, int dx, int dy)
{
    if (draws != 5 || configs != 3 || src != g_gameSurfaceBuffer563DB0 || src[63999] != 37)
        ExitProcess(44);
    ++copies;
    return 1;
}

int main(void)
{
    g_pGameSurfaceBuffer563D40 = workspace;
    workspace[479999] = workspace[480000] = 99;
    g_variable525E94 = picture;
    picture[63999 + 0x34e] = 23;
    shades[23] = 37;
    g_pShadeTable5DFE64 = shades;
    g_pGameColorLookup = shades;
    g_pTrackCOL = palette;
    g_menuBackgroundBuffer = tiles;
    g_pSysGfxSpriteTable = table;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_raceViewportMode4949C4 = 1;
    g_gameLanguageId = 0;
    g_CurrentTrackIndex = 0;
    g_surfaceSetPalette = set_palette;
    g_surfaceCopyPixels = capture;
    g_spriteConfigure = configure;
    g_spriteDraw = draw;
    g_SystemFonts[1] = g_SystemFonts[3] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].field_08 = 1;
    Race_DrawLoadingScreen();
    if (copies != 2 || workspace[479999] || workspace[480000] != 99)
        return 45;
    return cursor_x == 44 * 256 ? 0 : 47;
}
