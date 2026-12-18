#include "race.h"
#include "menu.h"
#include "platform.h"
#include "renderer.h"
#include <string.h>

static uint8_t pixels[0x25800 + 320*480], tiles[0x9358], lookup[65536], shade[65536];
static GfxSpriteHandle glyph;
static int setups, draws, bad;

static int configure(unsigned char *p, int stride, int w, int h, unsigned option)
{
    if (p != (setups ? g_gameSurfaceBuffer563DB0 : pixels + 0x25800) ||
        stride != 320 || w != 320 || h != (setups ? 200 : 480) || option != 8)
        bad = 1;
    ++setups;
    return -1;
}

static int draw(GfxSpriteHandle *sprite, Point2D *pos, const GfxSpriteTransform *transform)
{
    if (sprite != &glyph || !pos || g_fonts[1].alignment != 1 || g_spriteRenderLookup != lookup)
        bad = 1;
    ++draws;
    return 1;
}

int main(void)
{
    int i, prompt;
    Menu_ClearBackgroundNodes();
    g_fonts[1].in_use = g_fonts[1].is_proportional = 1;
    g_fonts[1].height = 8;
    for (i = 0; i < FONT_GLYPH_COUNT; ++i) {
        g_fonts[1].glyph_present[i] = 1;
        g_fonts[1].glyph_handles[i] = &glyph;
        g_fonts[1].widths[i] = 5;
    }
    for (i = 0; i < 256; ++i) g_menuCharRemapTable[i] = (uint8_t)i;
    memset(tiles, 7, sizeof(tiles));
    memset(shade, 9, sizeof(shade));
    g_spriteConfigure = configure;
    g_spriteDraw = draw;
    g_pGameSurfaceBuffer563D40 = pixels;
    g_pGameColorLookup = lookup;
    g_pShadeTable5DFE64 = shade;
    g_menuBackgroundBuffer = tiles;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_gameLanguageId = 0;
    g_SystemFonts[1] = 1;
    for (prompt = 1; prompt <= 2; ++prompt) {
        g_ConfirmationPromptType = prompt;
        setups = draws = 0;
        memset(pixels, 0x55, sizeof(pixels));
        Race_DrawConfirmDialog();
        if (bad || setups != 2) return 83;
        if (!draws || g_fonts[1].alignment || g_spriteRenderLookup != shade) return 84;
        if (pixels[0x25800+31999] || pixels[0x25800+32000] != 0x55) return 85;
    }
    return 0;
}
