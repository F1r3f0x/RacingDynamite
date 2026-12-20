#include "race_results_ui.h"
#include "race_results_helpers.h"
#include "race_state_reset.h"
#include "race_ghost_motion.h"
#include "race_player_hud.h"
#include "menu.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_variable553070, g_variable553280;

static uint8_t s_players[2 * 0x4c];
static uint8_t s_racers[2 * 0x484c];
static uint8_t s_surface[0x25800];
static uint8_t s_display[320 * 200];
static uint8_t s_shade[256];
static uint8_t s_lut[256];
static uint8_t s_tab[256];
static uint32_t s_cmds[8];
static int32_t s_clip_calls;
static int32_t (*volatile s_keep_results)(void) = Race_UpdateResultsUi;

static int fail(int code) { (void)code; return 86; }

static int test_clip(int l, int t, int r, int b)
{
    (void)l; (void)t; (void)r; (void)b;
    ++s_clip_calls;
    return 1;
}

int main(void)
{
    int32_t rc;
    if (!s_keep_results) return fail(1);

    memset(s_players, 0, sizeof(s_players));
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_surface, 0xaa, sizeof(s_surface));
    memset(s_display, 0, sizeof(s_display));
    memset(s_shade, 0, sizeof(s_shade));
    memset(s_lut, 0, sizeof(s_lut));
    memset(s_tab, 0, sizeof(s_tab));
    memset(s_cmds, 0, sizeof(s_cmds));

    /* Active human racer triggers immediate 0 return after clearing ScreenSizeSetting. */
    *(int32_t *)(s_racers + 0x528) = 0;
    *(int32_t *)(s_players + 0x04) = 0;

    g_pGamePlayers = s_players;
    g_pGameRacerStates = s_racers;
    g_pGameSurfaceBuffer563D40 = s_surface;
    g_pShadeTable5DFE64 = s_shade;
    g_pGameColorLookup = s_lut;
    g_pActiveTAB = s_tab;
    g_lisaDrawCommands = s_cmds;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_gameResolutionMode = 0;
    g_NumRacers = 1;
    g_ScreenSizeSetting = 0;
    g_PlayerCarChoice = 1;
    g_raceNetworkState[0] = 2;
    g_variable553280 = 0;
    g_variable553070 = 0;
    g_resetWord54F978 = 0;
    g_spriteSetClip = test_clip;

    s_clip_calls = 0;
    rc = Race_UpdateResultsUi();
    if (rc != 0 || s_clip_calls != 0) return fail(2);

    /* Finished racer restores all 8 raster context fields and returns height - 1. */
    *(int32_t *)(s_racers + 0x528) = 1;
    g_resetPlayerWords553010[0] = 1;
    g_menuRasterContext.command_list = 0;
    g_menuRasterContext.framebuffer = 0;
    g_menuRasterContext.secondary_buffer = 0;
    g_menuRasterContext.lookup = 0;
    g_menuRasterContext.left = -1;
    g_menuRasterContext.top = -1;
    g_menuRasterContext.right = -1;
    g_menuRasterContext.bottom = -1;

    s_clip_calls = 0;
    rc = Race_UpdateResultsUi();
    if (rc != 199) return fail(3);
    if (s_clip_calls != 1) return fail(4);
    if (g_menuRasterContext.command_list != (int32_t)(uint32_t)s_cmds) return fail(5);
    if (g_menuRasterContext.framebuffer != g_gameSurfaceBuffer563DB0) return fail(6);
    if (g_menuRasterContext.secondary_buffer != g_gameSurfaceBuffer563DB0) return fail(7);
    if (g_menuRasterContext.lookup != s_tab) return fail(8);
    if (g_menuRasterContext.left != 0 || g_menuRasterContext.top != 0) return fail(9);
    if (g_menuRasterContext.right != 319 || g_menuRasterContext.bottom != 199) return fail(10);
    return 0;
}
