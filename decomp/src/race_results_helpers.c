/* Complete Windows results prompt and speedometer children; filename unknown. */
#include "race_results_helpers.h"
#include "race.h"
#include "menu.h"
#include "renderer.h"
#include "random.h"
#include "crt_float_to_integer.h"
#include <stdio.h>
extern volatile int32_t g_variable553280;
extern volatile int32_t g_variable5285C8;
extern volatile int32_t g_racePaused;
#pragma data_seg(".RTEXT$F")
char g_resultsTitle[6][30]={
    "TRACK RESULTS",
    "STRECKENERGEBNISSE",
    "RISULTATI",
    "RESULTADO",
    "BANRESULTAT",
    "RESULTATS DU CIRCUIT"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$I")
char g_resultsPlayAgain[6][45]={
    "PLAY TRACK AGAIN? (Y/N)",
    "NOCHMAL FAHREN? (J/N)",
    "VUOI RIGIOCARE SULLA STESSA PISTA? (S/N)",
    "iCOMPETIR OTRA VEZ? (S/N)",
    "SPELA BANAN IGEN? (J/N)",
    "RECOMMENCER LE CIRCUIT? (O/N)"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$J")
char g_resultsWaitingHost[6][30]={
    "WAITING FOR HOST",
    "WARTE AUF HOST",
    "IN ATTESA DI UN HOST",
    "ESPERANDO AL ANFITRION",
    "VbNTAR Pa SERVER",
    "ECHEC DE CONNEXION"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$K")
char g_resultsContinue[6][50]={
    "PRESS RETURN TO CONTINUE",
    "ENTER DRhCKEN",
    "PREMI INVIO PER CONTINUARE",
    "PULSA INTRO PARA CONTINUAR",
    "TRYCK RETURN FcR ATT FORTSbTTA",
    "APPUYEZ SUR ENTREE POUR CONTINUER"
};
#pragma data_seg()
const double g_speedJitterChance=0.5;
const double g_speedJitterPlus=0.04;
const double g_speedJitterMinus=-0.04;
const double g_speedTargetScale=2.7;
const double g_speedSmoothing=0.25;
const double g_speedMaximumAngle=270.0;
const double g_speedFirstAngle=180.0;
const double g_speedRadians=0.017453292519943334;
const double g_speedSecondAngle=90.0;
const double g_speedDisplayScale=3.6;
char g_speedDisplayFormat[]="%.3d";

/* @original Race_DrawResultsPrompt (IGN_WIN.EXE @ 0x0043C3C0, original source unknown)
 * Pure C port of results screen prompt selection, font flag toggling,
 * result row dispatch, and surface/shade restoration.
 * See windows_race_results_helpers.md. */
void Race_DrawResultsPrompt(void)
{
    int32_t ranks[8];
    int32_t pos[2];
    int32_t lang, i, j, row_y, y_pos;
    int32_t *font_flag;

    for (i = 0; i < g_variable553280; ++i) {
        for (j = 0; j < g_NumRacers; ++j) {
            if (*(int32_t *)((uint8_t *)g_pGameRacerStates + (uint32_t)j * 18508u + 0x3a0) - i == 1) {
                if (i < 8)
                    ranks[i] = j;
                break;
            }
        }
    }
    (void)ranks;

    lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
    (void)Font_GetTextWidth(g_resultsTitle[lang], g_SystemFonts[1]);
    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
    g_spriteRenderLookup = g_pGameColorLookup;

    if (g_raceNetworkState[0] == 4) {
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsWaitingHost[lang], g_SystemFonts[6], 0xa0, 0x19c);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x280, 0x280, 0xf0, 8);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsWaitingHost[lang], g_SystemFonts[7], 0x140, 0xd3);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
    } else if (g_gameMode527F6C != 0) {
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsPlayAgain[lang], g_SystemFonts[6], 0xa0, 0x19c);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x280, 0x280, 0xf0, 8);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsPlayAgain[lang], g_SystemFonts[7], 0x140, 0xd3);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
        g_variable5285C8 = 1;
    } else {
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        (void)Font_GetTextWidth(g_resultsContinue[lang], g_SystemFonts[6]);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsContinue[lang], g_SystemFonts[6], 0xa0, 0x19c);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[6] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x280, 0x280, 0xf0, 8);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 1;
        lang = *(int32_t *)((uint8_t *)&g_gameSavedSettings + 0x593);
        Font_DrawText(g_resultsContinue[lang], g_SystemFonts[7], 0x140, 0xd3);
        font_flag = (int32_t *)((uint8_t *)g_fonts + (uint32_t)g_SystemFonts[7] * 1600u + 4);
        *font_flag = 0;
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
    }

    row_y = 0x28;
    y_pos = 0x3000;
    for (i = 0; i < g_NumRacers; ++i) {
        if (g_gameMode527F6C == 3) {
            pos[0] = 0x7000;
            pos[1] = y_pos;
            Gfx_DrawDispatch(g_raceHudResultHandles[i], pos, 0);
            Menu_AddBackgroundNode(0x8b, 0, 0x28, row_y, 0);
            Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
            Menu_ClearBackgroundNodes();
        } else {
            pos[0] = 0x3400;
            pos[1] = y_pos;
            Gfx_DrawDispatch(g_raceHudResultHandles[i], pos, 0);
            Menu_AddBackgroundNode(0x4f, 0, 0x28, row_y, 0);
            Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
            Menu_ClearBackgroundNodes();
            Menu_AddBackgroundNode(0x92, 0, 0x5f, row_y, 0);
            Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
            Menu_ClearBackgroundNodes();
            if (g_raceOrderingModeFlag553068 == 1) {
                pos[0] = 0x3400;
                pos[1] = y_pos + 0x3c00;
                Gfx_DrawDispatch(g_raceHudResultHandles[i + 1], pos, 0);
                Menu_AddBackgroundNode(0x4f, 0, 0x28, row_y + 0x3c, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();
                Menu_AddBackgroundNode(0x92, 0, 0x5f, row_y + 0x3c, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();
            }
        }
        row_y += 0x3c;
        y_pos += 0x3c00;
    }

    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_gameWidth553000, g_gameHeight563C10, 8);
    g_spriteRenderLookup = g_pShadeTable5DFE64;
}

/* @original Race_DrawSpeedometer (IGN_WIN.EXE @ 0x00440840, original source unknown)
 * Pure C port of speedometer dial jitter, smoothed needle triangle dispatch,
 * foreground sprite draw, and %.3d speed readout.
 * See windows_race_results_helpers.md. */
void Race_DrawSpeedometer(int32_t player_index)
{
    uint8_t *cfg = (uint8_t *)g_pVehicleConfigs + (uint32_t)player_index * 200u;
    uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)player_index * 76u;
    uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)player_index * 18508u;
    uint8_t *cam = (uint8_t *)g_pVehicleCameraStates + (uint32_t)player_index * 464u;
    int32_t *hud = (int32_t *)g_raceHudCoordinateTable;
    int32_t *speedo = (int32_t *)g_SpeedoPosition;
    int32_t *cmd, *pkt, *ctx;
    int32_t px, py, base_x, base_y, cx, cy;
    int32_t x0, y0, x1, y1, x2, y2, spd;
    int32_t pos[2];
    double jitter_cfg, drift, angle, r1, r2, a1, a2, a3;
    char text[16];

    jitter_cfg = *(double *)(cfg + 0x38);
    if (jitter_cfg != 0.0 && g_racePaused != 1) {
        if (Random_GetUnitFloat() < g_speedJitterChance) {
            px = (int32_t)((double)*(int32_t *)(player + 0x34) + *(double *)(cfg + 0x38) * g_speedJitterMinus);
            py = (int32_t)((double)*(int32_t *)(player + 0x38) + *(double *)(cfg + 0x38) * g_speedJitterMinus);
        } else {
            px = (int32_t)((double)*(int32_t *)(player + 0x34) + *(double *)(cfg + 0x38) * g_speedJitterPlus);
            py = (int32_t)((double)*(int32_t *)(player + 0x38) + *(double *)(cfg + 0x38) * g_speedJitterPlus);
        }
    } else {
        px = *(int32_t *)(player + 0x34);
        py = *(int32_t *)(player + 0x38);
    }

    pos[0] = (hud[5] + px) << 8;
    pos[1] = (hud[6] + py) << 8;
    Gfx_DrawDispatch(g_raceHudAssetHandles[3], pos, 0);

    angle = *(double *)(racer + 0x290);
    angle += (*(double *)(racer + 0x288) * g_speedTargetScale - angle) * g_speedSmoothing;
    if (angle > g_speedMaximumAngle)
        angle = 270.0;
    *(double *)(racer + 0x290) = angle;

    cx = hud[9] + px;
    cy = hud[10] + py;
    r1 = (double)hud[11];
    a1 = (angle + g_speedFirstAngle) * g_speedRadians;
    x0 = (int32_t)(cos(a1) * r1 + (double)cx);
    y0 = (int32_t)(sin(a1) * r1 + (double)cy);

    r2 = (double)hud[12];
    a2 = (angle + g_speedSecondAngle) * g_speedRadians;
    x1 = (int32_t)(cos(a2) * r2 + (double)cx);
    y1 = (int32_t)(sin(a2) * r2 + (double)cy);

    a3 = angle * g_speedRadians;
    x2 = (int32_t)(cos(a3) * r1 + (double)cx);
    y2 = (int32_t)(sin(a3) * r1 + (double)cy);

    ctx = (int32_t *)&g_menuRasterContext;
    cmd = (int32_t *)g_lisaDrawCommands;
    pkt = (int32_t *)g_lisaRasterPacketStorage;
    ctx[0] = (int32_t)cmd;
    ctx[3] = (int32_t)g_pShadeTable5DFE64;
    ctx[1] = (int32_t)g_gameSurfaceBuffer563DB0;
    ctx[2] = (int32_t)g_gameSurfaceBuffer563DB0;
    ctx[4] = *(int32_t *)(player + 0x2c);
    ctx[5] = *(int32_t *)(player + 0x30);
    ctx[6] = *(int32_t *)(player + 0x34) - 1;
    ctx[7] = *(int32_t *)(player + 0x38) - 1;
    cmd[0] = (int32_t)pkt;
    cmd[1] = 0;
    pkt[0] = 0xf;
    pkt[1] = x0 << 8;
    pkt[2] = y0 << 8;
    pkt[3] = 0;
    pkt[4] = x1 << 8;
    pkt[5] = y1 << 8;
    pkt[6] = 0;
    pkt[7] = x2 << 8;
    pkt[8] = y2 << 8;
    pkt[9] = 0;
    pkt[10] = 0xc4;
    pkt[11] = 0;
    Race_ExecuteRasterCommands((const volatile MenuRasterContext *)ctx);

    pos[0] = (hud[7] + px) << 8;
    pos[1] = (hud[8] + py) << 8;
    Gfx_DrawDispatch(g_raceHudAssetHandles[4], pos, 0);

    spd = (int32_t)(*(double *)(cam + 0x98) * g_speedDisplayScale);
    if (spd < 0)
        spd = (int32_t)(0u - (uint32_t)spd);
    sprintf(text, g_speedDisplayFormat, spd);

    base_x = *(int32_t *)(player + 0x34) + speedo[6];
    base_y = *(int32_t *)(player + 0x38) + speedo[7];
    Font_DrawText(text, g_raceHudAssetHandles[26 + g_ActiveFontColor], base_x, base_y);
}
