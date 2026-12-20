/* Native caller for Race_DrawResultsPrompt (results screen prompt & row dispatch). */
#include <stdint.h>
#include <string.h>
#include "race_results_helpers.h"
#include "race.h"
#include "menu.h"
#include "renderer.h"

extern volatile int32_t g_variable553280;
extern volatile int32_t g_variable5285C8;

static int dummy_cfg(unsigned char *pixels, int stride, int width, int height, unsigned int option) {
    (void)pixels; (void)stride; (void)width; (void)height; (void)option;
    return 0;
}

static uint8_t s_racers[18508 * 2];
static uint8_t s_surface[640 * 480];
static uint8_t s_lookup[256];
static uint8_t s_shade[256];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset((void *)g_fonts, 0, sizeof(g_fonts));
    ((int32_t *)g_fonts)[2] = 1; /* font->field_08 = 1: skip glyph lookup */
    g_pGameRacerStates = s_racers;
    g_spriteConfigure = (GfxSpriteConfigureProc)dummy_cfg;
    g_pGameSurfaceBuffer563D40 = s_surface;
    g_pGameColorLookup = s_lookup;
    g_pShadeTable5DFE64 = s_shade;
    g_NumRacers = 0;
    g_variable553280 = 0;
    g_variable5285C8 = 0;
    g_raceNetworkState[0] = 0;
    g_gameMode527F6C = 1; /* play again branch sets g_variable5285C8 = 1 */
    g_SystemFonts[1] = 0;
    g_SystemFonts[6] = 0;
    g_SystemFonts[7] = 0;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;

    Race_DrawResultsPrompt();
    if (g_variable5285C8 != 1)
        return 86;
    if (g_spriteRenderLookup != s_shade)
        return 87;

    return 0;
}
