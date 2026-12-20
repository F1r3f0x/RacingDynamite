/* Complete Windows results UI; original source filename unknown. */
#include "race_results_ui.h"
#include "race_results_helpers.h"
#include "race_state_reset.h"
#include "race_ghost_motion.h"
#include "race_player_hud.h"
#include "menu.h"
#include "platform.h"
#include "random.h"
#include "crt_float_to_integer.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
extern volatile int32_t g_variable553070, g_variable553280, g_raceTrackStyle563CE8;
extern int32_t g_CurrentTrackIndex;
extern volatile int32_t g_raceTrialLimitFlag563C60, g_raceResultsSelection563D68, g_variable5285C8;
extern char g_logStringFormat[];
#include "race_ghost_scores.h"
extern char g_hudPositionFormat[3];
extern char g_resultsTitle[6][30], g_resultsWaitingHost[6][30];
extern char g_resultsPlayAgain[6][45], g_resultsContinue[6][50];
extern volatile int32_t g_resultsRankedPlayers[];
extern volatile int32_t g_resultsTotalPoints[];
extern volatile uint32_t g_resultsState601664;
const double g_resultsCentiseconds=0.01;
const double g_resultsRejectWaveScale=0.6;
const double g_resultsRejectWaveOrigin=51.0;
const double g_resultsFixedScale=256.0;
const double g_resultsAwardScale=102.4;
const double g_resultsPanelScale=0.04;
const double g_resultsTextScale=0.4;
const double g_resultsTextTop=45.0;
const double g_resultsTextSecond=22.0;
const double g_resultsTextThird=5.0;
const double g_resultsTextFourth=15.0;
const double g_resultsTextFifth=35.0;
const double g_resultsGoldFirst=65.0;
const double g_resultsGoldSecond=80.0;
const double g_resultsNextLeagueLine=75.0;
const double g_resultsParticleRange=90.0;
const double g_resultsParticleFrames=12.0;
#pragma data_seg(".RTEXT$G")
char g_resultsTrackScore[6][30]={"TRACK SCORE", "STRECKENERGEBNIS", "PUNTEGGIO", "PUNTUACION", "BANPObNG", "SCORE DU CIRCUIT"};
#pragma data_seg()
#pragma data_seg(".RTEXT$H")
char g_resultsTotalScore[6][30]={"TOTAL SCORE", "PUNKTE GESAMT", "PUNTEGGIO TOTALE", "PUNTUACIeN TOTAL", "TOTAL PObNG", "SCORE TOTAL"};
#pragma data_seg()
#pragma data_seg(".RTEXT$N")
char g_resultsCompleted[6][100]={"YOU HAVE COMPLETED THIS DIFFICULTY LEVEL! PRESS RETURN", "SEHR GUT! SIE HABEN DIESEN SCHWIERIGKEITSGRAD GEMEISTERT!", "BRAVO! HAI COMPLETATO QUESTO DIFFICILE LIVELLO!", "jBIEN HECHO HAS COMPLETADO ESTE DIFICIL NIVEL! PULSA INTRO", "DU HAR KLARAT DENNA NIVa! TRYCK RETURN", "VOUS AVEZ TERMINE CE NIVEAU DE DIFFICULTE! APPUYEZ SUR ENTREE"};
#pragma data_seg()
#pragma data_seg(".RTEXT$O")
char g_resultsAdvance[6][100]={"WELL DONE! PRESS RETURN TO ADVANCE TO NEXT TRACK", "MIT ENTER GEHT\264S ZUR NbCHSTEN STRECKE", "PREMI INVIO PER ACCEDERE ALLA PISTA SUCCESSIVA", "PULSA INTRO PARA AVANZAR A LA SIGUIENTE PISTA", "BRA GJORT! TRYCK RETURN FcR ATT KOMMA TILL NbSTA BANA", "APPUYEZ SUR ENTREE POUR AVANCER JUSQU'AU CIRCUIT SUIVANT"};
#pragma data_seg()
#pragma data_seg(".RTEXT$P")
char g_resultsRejected[6][2][50]={{"SORRY, YOU MUST REACH THIRD", "PLACE OR BETTER TO PROCEED."}, {"SIE MhSSEN MINDESTENS DEN DRITTEN", "PLATZ ERREICHEN UM WEITERZUKOMMEN."}, {"CI DISPIACE, DEVI ARRIVARE ALMENO", "TERZO PER POTER CONTINUARE."}, {"LO SIENTO, DEBES OBTENER LA TERCERA", "PLAZA O UNA MEJOR PARA CONTINUAR"}, {"TYVbRR, DU MaSTE Na TREDJE PLATS", "ELLER BbTTRE FcR ATT Fa FORTSbTTA"}, {"DESOLE, VOUS DEVEZ ARRIVER AU", "MOINS TROISIEME POUR CONTINUER"}};
#pragma data_seg()
#pragma data_seg(".RTEXT$Q")
char g_resultsLeagues[6][4][30]={{"NOVICE", "AMATEUR", "PRO", "MIRROR MODE"}, {"ANFbNGER", "FORTGESCHRITTENER", "PROFI", "SPIEGELMODUS"}, {"PRINCIPIANTI", "DILETTANTI", "PRO", "SPECCHIO"}, {"NOVATO", "AMATEUR", "PRO", "MODO ESPEJO"}, {"NYBcRJAR", "AMATcR", "PRO", "SPEGEL"}, {"DEBUTANT", "AMATEUR", "PRO", "MODE MIRROIR"}};
#pragma data_seg()
#pragma data_seg(".RTEXT$R")
char g_resultsPointsFormat[6][15]={"%d PTS", "%d PUNKT.", "%d PTS", "%d PTS", "%d PObNG", "%d POINTS"};
#pragma data_seg()
#pragma data_seg(".RTEXT$S")
char g_resultsCongratulations[6][7][35]={{"CONGRATULATIONS!", "YOU HAVE COMPLETED THE", "%s CHAMPIONSHIP", "AT FIRST PLACE WITH", "AT SECOND PLACE WITH", "AT THIRD PLACE WITH", "A SCORE OF %d PTS."}, {"SUPER!", "SIE HABEN DIE", "%s MEISTERSCHAFT", "AUF DEM ERSTEN PLATZ", "AUF DEM ZWEITEN PLATZ", "AUF DEM DRITTEN PLATZ", "MIT %d PUNKTEN GESCHAFFT!"}, {"CONGRATULAZIONI!", "HAI COMPLETATO IL", "CAMPIONATO %s", "PRIMO CLASSIFICATO CON", "SECONDO CLASSIFICATO CON", "TERZO CLASSIFICATO CON", "UN PUNTEGGIO DI %d PUNTI"}, {"jFELICIDADES!", "HAS COMPLETADO EL", "CAMPEONATO %s", "EN PRIMERA POSICION CON", "EN SEGUNDA POSICION CON", "EN TERCERA POSICION CON", "UNA PUNTUACION DE %d PTS."}, {"GRATTIS!", "DU HAR KLARAT", "%s-NIVaN", "Pa FcRSTA PLATS", "Pa ANDRA PLATS", "Pa TREDJE PLATS", "MED %d PObNG."}, {"FELICITATIONS !", "VOUS AVEZ TERMINE LE", "CHAMPIONNAT %s", "A LA PREMIERE PLACE AVEC", "A LA SECONDE PLACE AVEC", "A LA TROISIEME PLACE AVEC", "UN SCORE DE %d POINTS."}};
#pragma data_seg()
#pragma data_seg(".RTEXT$T")
char g_resultsNextLeague[6][40]={"NOW TRY THE %s LEAGUE!", "VERSUCHEN SIE JETZT DIE %s STUFE!", "ORA PROVA IL CAMPIONATO %s!", "AHORA PRUEBA LA LIGA %s!", "NU KAN DU PROVA %s-NIVaN!", "ESSAYEZ LE CHAMPIONNAT %s!"};
#pragma data_seg()
#pragma data_seg(".RTEXT$U")
char g_resultsGoldRequired[6][2][35]={{"YOU MUST ACHIEVE THE", "GOLD STATUE TO ADVANCE."}, {"SIE MhSSEN DEN GOLD-POKAL GEWINNEN", "UM ZUR NbCHSTEN STUFE ZU GELANGEN."}, {"PER POTER AVANZARE DEVI", "OTTENERE LA STATUA D'ORO."}, {"DEBES OBTENER LA ESTATUA", "DE ORO PARA AVANZAR."}, {"DU MaSTE Fa GULDSTATYETTEN", "FcR ATT FORTSbTTA."}, {"VOUS DEVEZ ATTEINDRE LA", "STATUE D'OR POUR AVANCER."}};
#pragma data_seg()

#define RESULTS_RACER_STRIDE  0x484c
#define RESULTS_PLAYER_STRIDE 0x4c
#define RESULTS_TRACK_STRIDE  120
#define RESULTS_SURFACE_BYTES 0x25800

#define RESULTS_FONT_ALIGN(id) \
    (*(int32_t *)((uint8_t *)g_fonts + (uint32_t)(id) * 1600u + 4))

#define RESULTS_IS_NAN_BITS(u0, u1) \
    ((((u1) & 0x7ff00000u) == 0x7ff00000u) && (((u1) & 0x000fffffu) != 0 || (u0) != 0))

static int results_lt_or_unord(double a, double b)
{
    volatile union {
        double d;
        uint32_t u[2];
    } ca, cb;
    ca.d = a;
    cb.d = b;
    if (RESULTS_IS_NAN_BITS(ca.u[0], ca.u[1]) || RESULTS_IS_NAN_BITS(cb.u[0], cb.u[1]))
        return 1;
    return a < b;
}

static int results_le_or_unord(double a, double b)
{
    volatile union {
        double d;
        uint32_t u[2];
    } ca, cb;
    ca.d = a;
    cb.d = b;
    if (RESULTS_IS_NAN_BITS(ca.u[0], ca.u[1]) || RESULTS_IS_NAN_BITS(cb.u[0], cb.u[1]))
        return 1;
    return a <= b;
}

static void results_clear_surface(void)
{
    int32_t i;
    for (i = 0; i < RESULTS_SURFACE_BYTES; ++i)
        g_pGameSurfaceBuffer563D40[i] = 0;
}

static void results_restore_display(void)
{
    int32_t w = g_gameWidth553000;
    int32_t h = g_gameHeight563C10;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, w, w, h, 8);
    g_spriteRenderLookup = g_pShadeTable5DFE64;
}

static void results_draw_prompt_banner(const char *text, int32_t measure_font)
{
    int32_t f6, f7;
    if (measure_font >= 0)
        (void)Font_GetTextWidth(text, measure_font);
    f6 = g_SystemFonts[6];
    RESULTS_FONT_ALIGN(f6) = 1;
    Font_DrawText(text, f6, 0xa0, 0x19c);
    f6 = g_SystemFonts[6];
    RESULTS_FONT_ALIGN(f6) = 0;
    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x280, 0x280, 0xf0, 8);
    f7 = g_SystemFonts[7];
    RESULTS_FONT_ALIGN(f7) = 1;
    Font_DrawText(text, f7, 0x140, 0xd3);
    f7 = g_SystemFonts[7];
    RESULTS_FONT_ALIGN(f7) = 0;
    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
}

static void results_draw_points_rows(Point2D *pos)
{
    int32_t i;
    int32_t row_y = 0x28;
    int32_t y_pos = 0x3000;
    for (i = 0; i < g_NumRacers; ++i) {
        pos->x = 0x5600;
        pos->y = y_pos;
        Gfx_DrawDispatch(g_raceHudResultHandles[i], pos, 0);
        Menu_AddBackgroundNode(0x73, 0, 0x28, row_y, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();
        Menu_AddBackgroundNode(0xb7, 0, 0x16, row_y, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();
        row_y += 0x3c;
        y_pos += 0x3c00;
    }
    results_restore_display();
}

static void results_capture_rank_order(volatile int32_t *ranked_players)
{
    int32_t i, j;
    for (i = 0; i < g_variable553280; ++i) {
        for (j = 0; j < g_NumRacers; ++j) {
            int32_t place = *(int32_t *)((uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE + 0x3a0);
            if (place - i == 1) {
                ranked_players[i] = j;
                break;
            }
        }
    }
}

/* @original Race_UpdateResultsUi (IGN_WIN.EXE @ 0x00438A60, original source unknown)
 * Pure C port preserving live state reads, original record layout/unaligned
 * split-word swaps, overlapping rank/score frame views, x87 unordered branches,
 * ghost-row handling, and raster context restoration. */
int32_t Race_UpdateResultsUi(void)
{
    RaceResultsUiFrame frame;
    uint8_t *settings = (uint8_t *)&g_gameSavedSettings;
    int32_t i, j, k, pass;
    int32_t row_step, row_y;

    if (g_ScreenSizeSetting != 0) {
        g_ScreenSizeSetting = 0;
        Race_ConfigureScreenResolution();
    }

    for (i = 0; i < g_NumRacers; ++i) {
        uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)i * RESULTS_RACER_STRIDE;
        uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)i * RESULTS_PLAYER_STRIDE;
        if (*(int32_t *)(racer + 0x528) == 0 && *(int32_t *)(player + 0x4) == 0)
            return 0;
    }

    for (i = 0; i < 8; ++i)
        frame.ranked_players[i] = 100;

    Gfx_SetClipDispatch(0, 0, g_gameWidth553000, g_gameHeight563C10);

    /* Page 0 -> 1: track results header, prompt, and row backgrounds. */
    if (g_PlayerCarChoice == 0) {
        int32_t lang, title_w, y_pos;
        g_PlayerCarChoice = 1;
        results_capture_rank_order(frame.ranked_players);

        lang = *(int32_t *)(settings + 0x593);
        title_w = Font_GetTextWidth(g_resultsTitle[lang], g_SystemFonts[1]);
        results_clear_surface();
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
        g_spriteRenderLookup = g_pGameColorLookup;
        Menu_AddBackgroundNode(0x93 - title_w / 2, 0, title_w, 1, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        lang = *(int32_t *)(settings + 0x593);
        Font_DrawText(g_resultsTitle[lang], g_SystemFonts[1], 0xa0, 0xd);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        if (g_raceNetworkState[0] == 4) {
            lang = *(int32_t *)(settings + 0x593);
            results_draw_prompt_banner(g_resultsWaitingHost[lang], -1);
        } else if (g_gameMode527F6C != 0) {
            lang = *(int32_t *)(settings + 0x593);
            results_draw_prompt_banner(g_resultsPlayAgain[lang], -1);
            g_variable5285C8 = 1;
        } else {
            lang = *(int32_t *)(settings + 0x593);
            results_draw_prompt_banner(g_resultsContinue[lang], g_SystemFonts[6]);
        }

        row_y = 0x28;
        y_pos = 0x3000;
        for (i = 0; i < g_NumRacers; ++i) {
            if (g_gameMode527F6C == 3) {
                frame.position.x = 0x7000;
                frame.position.y = y_pos;
                Gfx_DrawDispatch(g_raceHudResultHandles[i], &frame.position, 0);
                Menu_AddBackgroundNode(0x8b, 0, 0x28, row_y, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();
            } else {
                frame.position.x = 0x3400;
                frame.position.y = y_pos;
                Gfx_DrawDispatch(g_raceHudResultHandles[i], &frame.position, 0);
                Menu_AddBackgroundNode(0x4f, 0, 0x28, row_y, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();
                Menu_AddBackgroundNode(0x92, 0, 0x5f, row_y, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();
                if (g_raceOrderingModeFlag553068 == 1) {
                    frame.position.x = 0x3400;
                    frame.position.y = y_pos + 0x3c00;
                    Gfx_DrawDispatch(g_raceHudResultHandles[i + 1], &frame.position, 0);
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
        results_restore_display();
    }

    /* Page 2 -> 3: track-score header and rows. */
    if (g_PlayerCarChoice == 2) {
        int32_t lang, title_w;
        g_PlayerCarChoice = 3;
        results_capture_rank_order(frame.ranked_players);

        lang = *(int32_t *)(settings + 0x593);
        title_w = Font_GetTextWidth(g_resultsTrackScore[lang], g_SystemFonts[1]);
        results_clear_surface();
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
        g_spriteRenderLookup = g_pGameColorLookup;
        Menu_AddBackgroundNode(0x93 - title_w / 2, 0, title_w, 1, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        lang = *(int32_t *)(settings + 0x593);
        Font_DrawText(g_resultsTrackScore[lang], g_SystemFonts[1], 0xa0, 0xd);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        lang = *(int32_t *)(settings + 0x593);
        results_draw_prompt_banner(g_resultsContinue[lang], g_SystemFonts[6]);
        results_draw_points_rows(&frame.position);
    }

    /* Page 4 -> 5: total-score header, qualification, and rows. */
    if (g_PlayerCarChoice == 4) {
        int32_t lang, title_w, qualifies = 0;
        g_PlayerCarChoice = 5;
        results_capture_rank_order(frame.ranked_players);

        lang = *(int32_t *)(settings + 0x593);
        title_w = Font_GetTextWidth(g_resultsTotalScore[lang], g_SystemFonts[1]);
        results_clear_surface();
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
        g_spriteRenderLookup = g_pGameColorLookup;
        Menu_AddBackgroundNode(0x93 - title_w / 2, 0, title_w, 1, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        lang = *(int32_t *)(settings + 0x593);
        Font_DrawText(g_resultsTotalScore[lang], g_SystemFonts[1], 0xa0, 0xd);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *r0 = (uint8_t *)g_pGameRacerStates;
            if (*(int32_t *)(r0 + 0x3a0) < 4 ||
                (*(int32_t *)(r0 + RESULTS_RACER_STRIDE + 0x3a0) < 4 && g_IsSplitScreen == 1)) {
                qualifies = 1;
            }
        }

        if (qualifies == 1) {
            int32_t style = *(int32_t *)(settings + 0xf3);
            int32_t diff = *(int32_t *)(settings + 0xc);
            int32_t completed = 0;
            if (style == 4 && diff == 0)
                completed = 1;
            else if (style == 5 && diff == 1)
                completed = 1;
            else if (style == 6 && (diff == 2 || diff == 3))
                completed = 1;

            if (completed) {
                lang = *(int32_t *)(settings + 0x593);
                results_draw_prompt_banner(g_resultsCompleted[lang], -1);
                g_raceResultsSelection563D68 = 0;
            } else {
                lang = *(int32_t *)(settings + 0x593);
                results_draw_prompt_banner(g_resultsAdvance[lang], -1);
                g_raceResultsSelection563D68 = 1;
                g_resetTrack619310 = (uint32_t)(g_CurrentTrackIndex + 1);
            }
        } else {
            lang = *(int32_t *)(settings + 0x593);
            sprintf(frame.text, g_resultsContinue[lang]);
            results_draw_prompt_banner(frame.text, g_SystemFonts[6]);
            g_raceResultsSelection563D68 = 0;
            g_variable5285C8 = 0;
        }
        results_draw_points_rows(&frame.position);
    }

    /* Page 6 -> 7: championship finalization, timer resets, ranking sort, and unlock. */
    if (g_PlayerCarChoice == 6) {
        int32_t qualifies = 0;
        results_clear_surface();
        g_raceResultsSelection563D68 = 1;
        g_PlayerCarChoice = 7;

        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *r0 = (uint8_t *)g_pGameRacerStates;
            if (*(int32_t *)(r0 + 0x3a0) < 4 ||
                (*(int32_t *)(r0 + RESULTS_RACER_STRIDE + 0x3a0) < 4 && g_IsSplitScreen == 1)) {
                qualifies = 1;
            }
        }

        if (qualifies == 1) {
            uint8_t *r0 = (uint8_t *)g_pGameRacerStates;
            *(int32_t *)(r0 + 0x5d4) = 0;
            *(int32_t *)(r0 + RESULTS_RACER_STRIDE + 0x5d4) = 0;
            g_raceResultsSelection563D68 = 0;
            g_resultsState601664 = 0;
            g_leaderVehicle4949A4 = 0;
            *(int32_t *)(r0 + 0x604) = 1;
            if (g_IsSplitScreen == 1)
                *(int32_t *)(r0 + RESULTS_RACER_STRIDE + 0x604) = 1;

            for (i = 0; i < 6; ++i) {
                g_resetHudTimers6192A0[i] = 100u;
                g_resetHudTimers6192A0[i + 10] = 100u;
            }

            for (i = 0; i < g_NumRacers; ++i) {
                uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)i * RESULTS_RACER_STRIDE;
                int32_t place = *(int32_t *)(racer + 0x3a0);
                uint32_t saved = g_resetSavedPositions563D00[i];
                uint32_t pts = (uint32_t)g_ghostSavePointWords[place];
                g_resultsRankedPlayers[i] = i;
                g_resultsTotalPoints[i] = (int32_t)(pts + saved);
            }

            for (pass = g_NumRacers; pass >= 0; --pass) {
                for (j = 0; j < g_NumRacers - 1; ++j) {
                    int32_t a = g_resultsTotalPoints[j];
                    int32_t b = g_resultsTotalPoints[j + 1];
                    if (a < b) {
                        int32_t ra = g_resultsRankedPlayers[j];
                        int32_t rb = g_resultsRankedPlayers[j + 1];
                        g_resultsTotalPoints[j + 1] = a;
                        g_resultsTotalPoints[j] = b;
                        g_resultsRankedPlayers[j + 1] = ra;
                        g_resultsRankedPlayers[j] = rb;
                    }
                }
            }

            if (g_resultsRankedPlayers[0] == 0 && g_IsSplitScreen == 0) {
                if (*(int32_t *)(settings + 0xf3) == 6 && *(int32_t *)(settings + 0xc) == 3)
                    *(int32_t *)(settings + 0x58b) = 1;
                if (*(int32_t *)(settings + 0xf3) == 6 && *(int32_t *)(settings + 0xc) <= 2) {
                    if (*(int32_t *)(settings + 0x587) < 3)
                        *(int32_t *)(settings + 0x587) = 3;
                    *(int32_t *)(settings + 0xc) = 3;
                }
                if (*(int32_t *)(settings + 0xf3) == 5 && *(int32_t *)(settings + 0xc) <= 1) {
                    if (*(int32_t *)(settings + 0x587) < 2)
                        *(int32_t *)(settings + 0x587) = 2;
                    *(int32_t *)(settings + 0xc) = 2;
                }
                if (*(int32_t *)(settings + 0xf3) == 4 && *(int32_t *)(settings + 0xc) == 0) {
                    if (*(int32_t *)(settings + 0x587) < 1)
                        *(int32_t *)(settings + 0x587) = 1;
                    *(int32_t *)(settings + 0xc) = 1;
                }
            }
        }
    }

    /* Refresh standings rows when cached finish count lags. */
    if (g_PlayerCarChoice > 0 && g_variable553280 > g_variable553070) {
        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)i * RESULTS_RACER_STRIDE;
            int32_t place = *(int32_t *)(racer + 0x3a0);
            uint32_t saved = g_resetSavedPositions563D00[i];
            uint32_t pts = (uint32_t)g_ghostSavePointWords[place];
            frame.score_work[i + 1] = (int32_t)(pts + saved);
            frame.ranked_players[i] = i;
        }

        if (g_variable553280 > g_variable553070 && g_PlayerCarChoice == 5) {
            for (pass = g_NumRacers; pass >= 0; --pass) {
                for (j = 0; j < g_NumRacers - 1; ++j) {
                    int32_t a = frame.score_work[j + 1];
                    int32_t b = frame.score_work[j + 2];
                    if (a < b) {
                        int32_t ra = frame.ranked_players[j];
                        int32_t rb = frame.ranked_players[j + 1];
                        frame.score_work[j + 2] = a;
                        frame.score_work[j + 1] = b;
                        frame.ranked_players[j + 1] = ra;
                        frame.ranked_players[j] = rb;
                    }
                }
            }
        }

        for (i = 0; i < g_NumRacers; ++i) {
            if (g_gameMode527F6C == 3) {
                for (j = 0; j < g_NumRacers; ++j) {
                    int32_t place = *(int32_t *)((uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE + 0x3a0);
                    if (place + i == 6)
                        break;
                }
                if (j < g_NumRacers) {
                    uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)j * RESULTS_PLAYER_STRIDE;
                    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
                    g_spriteRenderLookup = g_pGameColorLookup;
                    frame.position.x = (i & 1) ? 0x3b00 : 0xd300;
                    frame.position.y = 0x15100 - i * 0x3c00;
                    Gfx_DrawDispatch(g_raceHudSystemGridHandles[*(int32_t *)player], &frame.position, 0);
                    sprintf(frame.text, g_logStringFormat, (char *)(player + 0x3c));
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0xad, 0x160 - i * 0x3c);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    results_restore_display();
                }
                continue;
            }

            for (j = 0; j < g_NumRacers; ++j) {
                int32_t place = *(int32_t *)((uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE + 0x3a0);
                if (place - i == 1)
                    break;
            }
            if (j >= g_NumRacers && g_raceOrderingModeFlag553068 != 1)
                continue;

            Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
            g_spriteRenderLookup = g_pGameColorLookup;

            if (g_PlayerCarChoice == 1) {
                if (g_raceOrderingModeFlag553068 == 0) {
                    uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)j * RESULTS_PLAYER_STRIDE;
                    uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE;
                    int32_t text_y = i * 0x3c + 0x34;
                    char *time_str;
                    frame.position.x = (i & 1) ? 0x10d00 : 0x100;
                    frame.position.y = i * 0x3c00 + 0x2500;
                    Gfx_DrawDispatch(g_raceHudSystemGridHandles[*(int32_t *)player], &frame.position, 0);
                    sprintf(frame.text, g_logStringFormat, (char *)(player + 0x3c));
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0x71, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    time_str = Race_FormatLapTime(*(double *)(racer + 0x3a4));
                    sprintf(frame.text, g_logStringFormat, time_str);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0xce, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    results_restore_display();
                } else {
                    uint8_t *player = (uint8_t *)g_pGamePlayers;
                    uint8_t *racer = (uint8_t *)g_pGameRacerStates;
                    int32_t slot = results_le_or_unord((double)g_ghostBestTime525E44 * g_resultsCentiseconds,
                                                       *(double *)(racer + 0x3a4)) ? 1 : 0;
                    int32_t text_y;
                    char *time_str;

                    frame.position.x = (slot & 1) ? 0x10d00 : 0x100;
                    frame.position.y = slot * 0x3c00 + 0x2500;
                    Gfx_DrawDispatch(g_raceHudSystemGridHandles[*(int32_t *)player], &frame.position, 0);
                    sprintf(frame.text, g_logStringFormat, (char *)(player + 0x3c));
                    text_y = slot * 0x3c + 0x34;
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0x71, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    time_str = Race_FormatLapTime(*(double *)(racer + 0x3a4));
                    sprintf(frame.text, g_logStringFormat, time_str);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0xce, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

                    slot ^= 1;
                    frame.position.x = (slot & 1) ? 0x10d00 : 0x100;
                    frame.position.y = slot * 0x3c00 + 0x2500;
                    Gfx_DrawDispatch(g_raceHudSystemGridHandles[11], &frame.position, 0);
                    sprintf(frame.text, g_logStringFormat, g_ghostDisplayName601680);
                    text_y = slot * 0x3c + 0x34;
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0x71, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    time_str = Race_FormatLapTime((double)g_ghostBestTime525E44 * g_resultsCentiseconds);
                    sprintf(frame.text, g_logStringFormat, time_str);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                    Font_DrawText(frame.text, g_SystemFonts[1], 0xce, text_y);
                    RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                    results_restore_display();
                    i = slot;
                }
            } else if (g_PlayerCarChoice == 3) {
                uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)j * RESULTS_PLAYER_STRIDE;
                uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE;
                int32_t text_y = i * 0x3c + 0x34;
                int32_t place = *(int32_t *)(racer + 0x3a0);
                frame.position.x = (i & 1) ? 0xeb00 : 0x2200;
                frame.position.y = i * 0x3c00 + 0x2500;
                Gfx_DrawDispatch(g_raceHudSystemGridHandles[*(int32_t *)player], &frame.position, 0);
                sprintf(frame.text, g_logStringFormat, (char *)(player + 0x3c));
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                Font_DrawText(frame.text, g_SystemFonts[1], 0x93, text_y);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                sprintf(frame.text, g_hudPositionFormat, g_ghostSavePointWords[place]);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                Font_DrawText(frame.text, g_SystemFonts[1], 0xcf, text_y);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                results_restore_display();
            } else if (g_PlayerCarChoice == 5) {
                int32_t racer_idx = frame.ranked_players[i];
                uint8_t *player = (uint8_t *)g_pGamePlayers + (uint32_t)racer_idx * RESULTS_PLAYER_STRIDE;
                int32_t text_y = i * 0x3c + 0x34;
                frame.position.x = (i & 1) ? 0xeb00 : 0x2200;
                frame.position.y = i * 0x3c00 + 0x2500;
                Gfx_DrawDispatch(g_raceHudSystemGridHandles[*(int32_t *)player], &frame.position, 0);
                sprintf(frame.text, g_logStringFormat, (char *)(player + 0x3c));
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                Font_DrawText(frame.text, g_SystemFonts[1], 0x93, text_y);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                sprintf(frame.text, g_hudPositionFormat, frame.score_work[i + 1]);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
                Font_DrawText(frame.text, g_SystemFonts[1], 0xcf, text_y);
                RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;
                results_restore_display();
            }
        }
        g_variable553070 = g_variable553280;
    }

    /* Record publication in packed game saved settings (unaligned split-word swaps). */
    for (i = 0; i < g_NumRacers; ++i) {
        uint8_t *racer = (uint8_t *)g_pGameRacerStates + (uint32_t)i * RESULTS_RACER_STRIDE;
        char *player_name = (char *)(settings + 0x6c + i * 15);
        if (*(int32_t *)(racer + 0x528) != 1 || g_resetPlayerWords553010[i] != 0 ||
            *(int32_t *)((uint8_t *)g_pGamePlayers + 4) != 0)
            continue;
        if (i != 0 && !(i == 1 && g_IsSplitScreen == 1))
            continue;

        g_resetPlayerWords553010[i] = 1;

        /* Best race time record table (+0x1bf names, +0x1d3 times). */
        if (results_lt_or_unord(*(double *)(racer + 0x3a4),
                              *(double *)(settings + g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + 0x1f3))) {
            int32_t tbase = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE;
            *(uint32_t *)(settings + tbase + 0x1f7) = *(uint32_t *)(racer + 0x3a8);
            *(uint32_t *)(settings + tbase + 0x1f3) = *(uint32_t *)(racer + 0x3a4);
            sprintf((char *)(settings + tbase + 0x1cf), g_logStringFormat, player_name);
            for (k = 4; k > 0; --k) {
                int32_t off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                if (results_lt_or_unord(*(double *)(settings + off + 0x1d3),
                                      *(double *)(settings + off + 0x1cb))) {
                    uint32_t lo = *(uint32_t *)(settings + off + 0x1cb);
                    uint32_t hi = *(uint32_t *)(settings + off + 0x1cf);
                    int32_t noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf(frame.swap_name, g_logStringFormat, (char *)(settings + noff + 0x1bb));
                    *(uint32_t *)(settings + off + 0x1cf) = *(uint32_t *)(settings + off + 0x1d7);
                    *(uint32_t *)(settings + off + 0x1cb) = *(uint32_t *)(settings + off + 0x1d3);
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1bb), g_logStringFormat, (char *)(settings + noff + 0x1bf));
                    off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                    *(uint32_t *)(settings + off + 0x1d7) = hi;
                    *(uint32_t *)(settings + off + 0x1d3) = lo;
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1bf), g_logStringFormat, frame.swap_name);
                }
            }
        }

        /* Best lap record table (+0x1fb names, +0x20f times) for laps 1, 2, 3. */
        if (results_lt_or_unord(*(double *)(racer + 0x3bc),
                              *(double *)(settings + g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + 0x22f))) {
            int32_t tbase = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE;
            *(uint32_t *)(settings + tbase + 0x233) = *(uint32_t *)(racer + 0x3c0);
            *(uint32_t *)(settings + tbase + 0x22f) = *(uint32_t *)(racer + 0x3bc);
            sprintf((char *)(settings + tbase + 0x20b), g_logStringFormat, player_name);
            for (k = 4; k > 0; --k) {
                int32_t off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                if (results_lt_or_unord(*(double *)(settings + off + 0x20f),
                                      *(double *)(settings + off + 0x207))) {
                    uint32_t lo = *(uint32_t *)(settings + off + 0x207);
                    uint32_t hi = *(uint32_t *)(settings + off + 0x20b);
                    int32_t noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf(frame.swap_name, g_logStringFormat, (char *)(settings + noff + 0x1f7));
                    *(uint32_t *)(settings + off + 0x20b) = *(uint32_t *)(settings + off + 0x213);
                    *(uint32_t *)(settings + off + 0x207) = *(uint32_t *)(settings + off + 0x20f);
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1f7), g_logStringFormat, (char *)(settings + noff + 0x1fb));
                    off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                    *(uint32_t *)(settings + off + 0x213) = hi;
                    *(uint32_t *)(settings + off + 0x20f) = lo;
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1fb), g_logStringFormat, frame.swap_name);
                }
            }
        }

        if (results_lt_or_unord(*(double *)(racer + 0x3c4),
                              *(double *)(settings + g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + 0x22f))) {
            int32_t tbase = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE;
            *(uint32_t *)(settings + tbase + 0x233) = *(uint32_t *)(racer + 0x3c8);
            *(uint32_t *)(settings + tbase + 0x22f) = *(uint32_t *)(racer + 0x3c4);
            sprintf((char *)(settings + tbase + 0x20b), g_logStringFormat, player_name);
            for (k = 4; k > 0; --k) {
                int32_t off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                if (results_lt_or_unord(*(double *)(settings + off + 0x20f),
                                      *(double *)(settings + off + 0x207))) {
                    uint32_t lo = *(uint32_t *)(settings + off + 0x207);
                    uint32_t hi = *(uint32_t *)(settings + off + 0x20b);
                    int32_t noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf(frame.swap_name, g_logStringFormat, (char *)(settings + noff + 0x1f7));
                    *(uint32_t *)(settings + off + 0x20b) = *(uint32_t *)(settings + off + 0x213);
                    *(uint32_t *)(settings + off + 0x207) = *(uint32_t *)(settings + off + 0x20f);
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1f7), g_logStringFormat, (char *)(settings + noff + 0x1fb));
                    off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                    *(uint32_t *)(settings + off + 0x213) = hi;
                    *(uint32_t *)(settings + off + 0x20f) = lo;
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1fb), g_logStringFormat, frame.swap_name);
                }
            }
        }

        if (results_lt_or_unord(*(double *)(racer + 0x3cc),
                              *(double *)(settings + g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + 0x22f))) {
            int32_t tbase = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE;
            *(uint32_t *)(settings + tbase + 0x233) = *(uint32_t *)(racer + 0x3d0);
            *(uint32_t *)(settings + tbase + 0x22f) = *(uint32_t *)(racer + 0x3cc);
            sprintf((char *)(settings + tbase + 0x20b), g_logStringFormat, player_name);
            for (k = 4; k > 0; --k) {
                int32_t off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                if (results_lt_or_unord(*(double *)(settings + off + 0x20f),
                                      *(double *)(settings + off + 0x207))) {
                    uint32_t lo = *(uint32_t *)(settings + off + 0x207);
                    uint32_t hi = *(uint32_t *)(settings + off + 0x20b);
                    int32_t noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf(frame.swap_name, g_logStringFormat, (char *)(settings + noff + 0x1f7));
                    *(uint32_t *)(settings + off + 0x20b) = *(uint32_t *)(settings + off + 0x213);
                    *(uint32_t *)(settings + off + 0x207) = *(uint32_t *)(settings + off + 0x20f);
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1f7), g_logStringFormat, (char *)(settings + noff + 0x1fb));
                    off = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 8;
                    *(uint32_t *)(settings + off + 0x213) = hi;
                    *(uint32_t *)(settings + off + 0x20f) = lo;
                    noff = g_CurrentTrackIndex * RESULTS_TRACK_STRIDE + k * 4;
                    sprintf((char *)(settings + noff + 0x1fb), g_logStringFormat, frame.swap_name);
                }
            }
        }
    }

    if (g_gameResolutionMode == 0) {
        row_step = 0x19;
        row_y = 0x2d;
    } else {
        row_step = 0x28;
        row_y = 0x50;
    }

    /* Pages 1..5: top and bottom banner shade blits. */
    if (g_PlayerCarChoice > 0 && g_PlayerCarChoice < 6 && g_resetWord54F978 == 1) {
        Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, 8, 0x140, 0x25,
                       g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0xa0, 0,
                       g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
        if (g_gameResolutionMode == 0) {
            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, 0x19c, 0x140, 0x1a4,
                           g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0xa0, g_gameHeight563C10 - 8,
                           g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
        } else {
            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, 0xd3, 0x280, 0xe3,
                           g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0x140, g_gameHeight563C10 - 0x10,
                           g_pShadeTable5DFE64, 0x280, g_gameWidth553000);
        }
    }

    /* Pages 6/7: award or rejection screen. */
    if (g_PlayerCarChoice > 5 && g_PlayerCarChoice < 8) {
        uint8_t *r0 = (uint8_t *)g_pGameRacerStates;
        int32_t won = (*(int32_t *)(r0 + 0x3a0) < 4) ? 1 : 0;

        if (!won) {
            if (g_ChampionshipCredits > 0 || g_raceTrialLimitFlag563C60 != 0 || g_TimeTrialActive != 0) {
                int32_t y, x, lang, retry_w, c;
                for (y = 0x2580; y < 0xaf00; y += 0x140) {
                    for (x = 0; x < 0x140; ++x)
                        g_pGameSurfaceBuffer563D40[y + x] = 0;
                }
                Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, g_gameHeight563C10, 8);
                g_spriteRenderLookup = g_pGameColorLookup;
                RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 1;
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsRejected[lang][0]);
                Font_DrawText(frame.text, g_SystemFonts[7], 0xa0, 0x28);
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsRejected[lang][1]);
                Font_DrawText(frame.text, g_SystemFonts[7], 0xa0, 0x37);
                RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 0;

                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.retry, g_pauseMenuStrings[lang][4]);
                Menu_AddBackgroundNode(0x32, 0, Font_GetTextWidth(frame.retry, g_SystemFonts[1]), 0x50, 0);
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.quit, g_pauseMenuStrings[lang][2]);
                Menu_AddBackgroundNode(0x32, 1, Font_GetTextWidth(frame.quit, g_SystemFonts[1]), 0x50, 0);
                Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
                Menu_ClearBackgroundNodes();

                Font_DrawText(frame.retry, (g_resetWord54F988 == 0) ? g_SystemFonts[1] : g_SystemFonts[0], 0x40, 0x5c);
                Font_DrawText(frame.quit, (g_resetWord54F988 == 1) ? g_SystemFonts[1] : g_SystemFonts[0], 0x40, 0x6f);
                retry_w = Font_GetTextWidth(frame.retry, g_SystemFonts[1]);
                for (c = 0; c < g_ChampionshipCredits; ++c) {
                    frame.position.x = (retry_w + 0x5a + c * 0x19) << 8;
                    frame.position.y = 0x5800;
                    Gfx_DrawDispatch(g_pCreditIconSprite, &frame.position, 0);
                }
                results_restore_display();
                Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, 0x1e, 0x13f, 0x8c,
                               g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0xa0, g_gameHeight563C10 / 2 - 0x46,
                               g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
            } else {
                double phase = *(const volatile double *)(const volatile void *)g_resetHudPhase552F68;
                frame.position.x = (g_gameWidth553000 / 2 - 0x4c) << 8;
                frame.position.y = (int32_t)((sin(phase) * (double)g_gameHeight563C10 * g_resultsRejectWaveScale
                                              - g_resultsRejectWaveOrigin) * g_resultsFixedScale);
                Gfx_DrawDispatch(g_raceHudPanelHandle, &frame.position, 0);
            }
        } else if (won == 1) {
            int32_t lang, trophy_slot = -1;
            int32_t anim_timer;
            double p0_score;
            frame.position.x = (g_gameWidth553000 / 2 - 0x6c) << 8;
            frame.position.y = (int32_t)((double)g_gameHeight563C10 * g_resultsAwardScale);
            g_hudFinishTransform.angle_radians = 0.0f;
            anim_timer = *(int32_t *)(r0 + 0x5d4);
            g_hudFinishTransform.scale = (float)((double)anim_timer * g_resultsPanelScale);
            if (g_resetWord563CE0 == 0) {
                Audio_PlayCDTrack(8);
                g_resetWord563CE0 = 1;
            }

            if (g_resultsRankedPlayers[0] == 0 ||
                (g_resultsRankedPlayers[0] == 1 && g_IsSplitScreen == 1)) {
                trophy_slot = 0;
            } else if (g_resultsRankedPlayers[1] == 0 ||
                       (g_resultsRankedPlayers[1] == 1 && g_IsSplitScreen == 1)) {
                trophy_slot = 1;
            } else if (g_resultsRankedPlayers[2] == 0 ||
                       (g_resultsRankedPlayers[2] == 1 && g_IsSplitScreen == 1)) {
                trophy_slot = 2;
            }

            if (trophy_slot >= 0) {
                const GfxSpriteTransform *xf = (*(int32_t *)(r0 + 0x5d4) < 0x19)
                    ? (const GfxSpriteTransform *)&g_hudFinishTransform : 0;
                Gfx_DrawDispatch(g_raceHudAlternateHandles[g_raceTrackStyle563CE8][trophy_slot],
                                 &frame.position, xf);
            }

            lang = *(int32_t *)(settings + 0x593);
            sprintf(frame.text, g_resultsCongratulations[lang][0]);
            Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2 - 0x44,
                          (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale - g_resultsTextTop));

            lang = *(int32_t *)(settings + 0x593);
            sprintf(frame.text, g_resultsCongratulations[lang][1]);
            Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2 - 0x44,
                          (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale - g_resultsTextSecond));

            lang = *(int32_t *)(settings + 0x593);
            sprintf(frame.text, g_resultsCongratulations[lang][2],
                    g_resultsLeagues[lang][g_raceTrackStyle563CE8]);
            Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2 - 0x44,
                          (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale - g_resultsTextThird));

            if (g_resultsRankedPlayers[0] == 0) {
                int32_t pts = g_ghostSavePointWords[*(int32_t *)(r0 + 0x3a0)] + (int32_t)g_resetSavedPositions563D00[0];
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsCongratulations[lang][3], pts);
            } else if (g_resultsRankedPlayers[1] == 0) {
                int32_t pts = g_ghostSavePointWords[*(int32_t *)(r0 + 0x3a0)] + (int32_t)g_resetSavedPositions563D00[0];
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsCongratulations[lang][4], pts);
            } else if (g_resultsRankedPlayers[2] == 0) {
                int32_t pts = g_ghostSavePointWords[*(int32_t *)(r0 + 0x3a0)] + (int32_t)g_resetSavedPositions563D00[0];
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsCongratulations[lang][5], pts);
            }
            Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2 - 0x44,
                          (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale + g_resultsTextFourth));

            p0_score = 0.0;
            (void)p0_score;
            {
                int32_t pts = g_ghostSavePointWords[*(int32_t *)(r0 + 0x3a0)] + (int32_t)g_resetSavedPositions563D00[0];
                lang = *(int32_t *)(settings + 0x593);
                sprintf(frame.text, g_resultsCongratulations[lang][6], pts);
            }
            Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2 - 0x44,
                          (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale + g_resultsTextFifth));

            if (g_IsSplitScreen == 0) {
                if (g_resultsRankedPlayers[0] == 0) {
                    if (g_raceTrackStyle563CE8 < 3) {
                        lang = *(int32_t *)(settings + 0x593);
                        sprintf(frame.text, g_resultsNextLeague[lang],
                                g_resultsLeagues[lang][g_raceTrackStyle563CE8 + 1]);
                        RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 1;
                        Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2,
                                      (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale + g_resultsNextLeagueLine));
                        RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 0;
                    }
                } else {
                    RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 1;
                    lang = *(int32_t *)(settings + 0x593);
                    sprintf(frame.text, g_resultsGoldRequired[lang][0]);
                    Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2,
                                  (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale + g_resultsGoldFirst));
                    lang = *(int32_t *)(settings + 0x593);
                    sprintf(frame.text, g_resultsGoldRequired[lang][1]);
                    Font_DrawText(frame.text, g_SystemFonts[7], g_gameWidth553000 / 2,
                                  (int32_t)((double)g_gameHeight563C10 * g_resultsTextScale + g_resultsGoldSecond));
                    RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 0;
                }
            }

            if (g_gameResolutionMode == 0) {
                RESULTS_FONT_ALIGN(g_SystemFonts[6]) = 1;
                lang = *(int32_t *)(settings + 0x593);
                Font_DrawText(g_resultsContinue[lang], g_SystemFonts[6],
                              g_gameWidth553000 / 2, g_gameHeight563C10 - 0xa);
                RESULTS_FONT_ALIGN(g_SystemFonts[6]) = 0;
            } else {
                RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 1;
                lang = *(int32_t *)(settings + 0x593);
                Font_DrawText(g_resultsContinue[lang], g_SystemFonts[7],
                              g_gameWidth553000 / 2, g_gameHeight563C10 - 0x14);
                RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 0;
            }

            for (i = 0; i < 6; ++i) {
                if (g_resetHudTimers6192A0[i] > 12 && *(int32_t *)(r0 + 0x5d4) < 20) {
                    uint8_t *p0;
                    int32_t px, py;
                    double rx, ry;
                    rx = (double)Random_GetUnitFloat() * g_resultsParticleRange - g_resultsTextTop;
                    p0 = (uint8_t *)g_pGamePlayers;
                    px = (*(int32_t *)(p0 + 0x34) - *(int32_t *)(p0 + 0x2c)) / 2 + *(int32_t *)(p0 + 0x2c);
                    g_hudFinishX[i] = (int32_t)(rx * (double)g_hudFinishTransform.scale + (double)px);
                    ry = (double)Random_GetUnitFloat() * g_resultsParticleRange - g_resultsTextTop;
                    p0 = (uint8_t *)g_pGamePlayers;
                    py = (*(int32_t *)(p0 + 0x38) - *(int32_t *)(p0 + 0x30)) / 2;
                    g_hudFinishY[i] = (int32_t)(ry * (double)g_hudFinishTransform.scale + (double)py);
                    if (g_resetHudTimers6192A0[i] >= 100u)
                        g_resetHudTimers6192A0[i] = (uint32_t)(int32_t)((double)Random_GetUnitFloat() * g_resultsParticleFrames);
                    else
                        g_resetHudTimers6192A0[i] = 0;
                }
                if (g_resetHudTimers6192A0[i] < 13u) {
                    g_hudFinishTransform.angle_radians = 0.0f;
                    g_hudFinishTransform.scale = 0.5f;
                    frame.position.x = g_hudFinishX[i] << 8;
                    frame.position.y = g_hudFinishY[i] << 8;
                }
            }
        }
    }

    /* Page 8: two-player championship totals screen. */
    if (g_PlayerCarChoice == 8) {
        int32_t lang, title_w, top_player, bot_player, top_rank, bot_rank;
        int32_t p1_total, p2_total, half_h, eighth_h, y_mid, text_w;
        uint8_t *r0, *player_ptr, *racer_ptr;

        results_clear_surface();
        Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 0x140, 0x140, 0x1e0, 8);
        g_spriteRenderLookup = g_pGameColorLookup;
        lang = *(int32_t *)(settings + 0x593);
        title_w = Font_GetTextWidth(g_resultsTotalScore[lang], g_SystemFonts[1]);
        Menu_AddBackgroundNode(0x93 - title_w / 2, 0, title_w, 1, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        lang = *(int32_t *)(settings + 0x593);
        Font_DrawText(g_resultsTotalScore[lang], g_SystemFonts[1], 0xa0, 0xd);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        for (i = 0; i < g_NumRacers; ++i) {
            racer_ptr = (uint8_t *)g_pGameRacerStates + (uint32_t)i * RESULTS_RACER_STRIDE;
            g_resultsRankedPlayers[i] = i;
            g_resultsTotalPoints[i] = (int32_t)((uint32_t)g_ghostSavePointWords[*(int32_t *)(racer_ptr + 0x3a0)] +
                                                g_resetSavedPositions563D00[i]);
        }

        for (pass = g_NumRacers; pass >= 0; --pass) {
            for (j = 0; j < g_NumRacers - 1; ++j) {
                int32_t a = g_resultsTotalPoints[j];
                int32_t b = g_resultsTotalPoints[j + 1];
                if (a < b) {
                    int32_t ra = g_resultsRankedPlayers[j];
                    int32_t rb = g_resultsRankedPlayers[j + 1];
                    g_resultsTotalPoints[j + 1] = a;
                    g_resultsTotalPoints[j] = b;
                    g_resultsRankedPlayers[j + 1] = ra;
                    g_resultsRankedPlayers[j] = rb;
                }
            }
        }

        half_h = g_gameHeight563C10 / 2;
        eighth_h = g_gameHeight563C10 / 8;
        r0 = (uint8_t *)g_pGameRacerStates;
        p2_total = (int32_t)((uint32_t)g_ghostSavePointWords[*(int32_t *)(r0 + RESULTS_RACER_STRIDE + 0x3a0)] +
                             g_resetSavedPositions563D00[1]);
        p1_total = (int32_t)((uint32_t)g_ghostSavePointWords[*(int32_t *)(r0 + 0x3a0)] +
                             g_resetSavedPositions563D00[0]);
        if (p2_total > p1_total) {
            top_player = 1;
            bot_player = 0;
        } else {
            top_player = 0;
            bot_player = 1;
        }

        top_rank = 0;
        for (i = 0; i < 6; ++i) {
            if (g_resultsRankedPlayers[i] == top_player) {
                top_rank = i;
                break;
            }
        }

        y_mid = half_h - eighth_h;
        frame.position.x = 0x2800;
        frame.position.y = (y_mid - 0xd) << 8;
        g_hudFinishTransform.scale = (g_gameResolutionMode == 0) ? 0.5f : 1.0f;
        g_hudFinishTransform.angle_radians = 0.0f;
        if (top_rank < 3) {
            Gfx_DrawDispatch(g_raceHudAlternateHandles[g_raceTrackStyle563CE8][top_rank],
                             &frame.position, (const GfxSpriteTransform *)&g_hudFinishTransform);
        }

        frame.position.x = 0x4600;
        frame.position.y = (y_mid - 0xf) << 8;
        Gfx_DrawDispatch(g_raceHudResultHandles[top_rank], &frame.position, 0);
        Menu_AddBackgroundNode(0x64, 0, 0x2d, y_mid - 0x17, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        player_ptr = (uint8_t *)g_pGamePlayers + (uint32_t)top_player * RESULTS_PLAYER_STRIDE;
        sprintf(frame.text, g_logStringFormat, (char *)(player_ptr + 0x3c));
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        Font_DrawText(frame.text, g_SystemFonts[1], 0x87, y_mid - 0xb);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        racer_ptr = (uint8_t *)g_pGameRacerStates + (uint32_t)top_player * RESULTS_RACER_STRIDE;
        lang = *(int32_t *)(settings + 0x593);
        sprintf(frame.text, g_resultsPointsFormat[lang],
                (int32_t)((uint32_t)g_ghostSavePointWords[*(int32_t *)(racer_ptr + 0x3a0)] +
                          g_resetSavedPositions563D00[top_player]));
        text_w = Font_GetTextWidth(frame.text, g_SystemFonts[1]);
        Menu_AddBackgroundNode(0xaf, 0, text_w, y_mid - 0x17, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        Font_DrawText(frame.text, g_SystemFonts[1], text_w / 2 + 0xbc, y_mid - 0xb);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        bot_rank = top_rank;
        for (i = 0; i < 6; ++i) {
            if (g_resultsRankedPlayers[i] == bot_player) {
                bot_rank = i;
                break;
            }
        }

        frame.position.x = 0x2800;
        frame.position.y = (half_h + eighth_h + 0x19) << 8;
        g_hudFinishTransform.scale = (g_gameResolutionMode == 0) ? 0.5f : 1.0f;
        g_hudFinishTransform.angle_radians = 0.0f;
        if (bot_rank < 3) {
            Gfx_DrawDispatch(g_raceHudAlternateHandles[g_raceTrackStyle563CE8][bot_rank],
                             &frame.position, (const GfxSpriteTransform *)&g_hudFinishTransform);
        }

        frame.position.x = 0x4600;
        frame.position.y = (half_h + eighth_h + 0xf) << 8;
        Gfx_DrawDispatch(g_raceHudResultHandles[bot_rank], &frame.position, 0);
        y_mid = half_h + eighth_h + 7;
        Menu_AddBackgroundNode(0x64, 0, 0x2d, y_mid, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();

        player_ptr = (uint8_t *)g_pGamePlayers + (uint32_t)bot_player * RESULTS_PLAYER_STRIDE;
        sprintf(frame.text, g_logStringFormat, (char *)(player_ptr + 0x3c));
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        Font_DrawText(frame.text, g_SystemFonts[1], 0x87, half_h + eighth_h + 0x13);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        racer_ptr = (uint8_t *)g_pGameRacerStates + (uint32_t)bot_player * RESULTS_RACER_STRIDE;
        lang = *(int32_t *)(settings + 0x593);
        sprintf(frame.text, g_resultsPointsFormat[lang],
                (int32_t)((uint32_t)g_ghostSavePointWords[*(int32_t *)(racer_ptr + 0x3a0)] +
                          g_resetSavedPositions563D00[bot_player]));
        text_w = Font_GetTextWidth(frame.text, g_SystemFonts[1]);
        Menu_AddBackgroundNode(0xaf, 0, text_w, y_mid, 0);
        Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 0x140);
        Menu_ClearBackgroundNodes();
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 1;
        Font_DrawText(frame.text, g_SystemFonts[1], text_w / 2 + 0xbc, half_h + eighth_h + 0x13);
        RESULTS_FONT_ALIGN(g_SystemFonts[1]) = 0;

        results_restore_display();
        Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, 0, 0x140, g_gameHeight563C10,
                       g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0xa0, 0,
                       g_pShadeTable5DFE64, 0x140, g_gameWidth553000);

        if (g_gameResolutionMode == 0) {
            RESULTS_FONT_ALIGN(g_SystemFonts[6]) = 1;
            lang = *(int32_t *)(settings + 0x593);
            Font_DrawText(g_resultsContinue[lang], g_SystemFonts[6], 0xa0, g_gameHeight563C10 - 0xa);
            RESULTS_FONT_ALIGN(g_SystemFonts[6]) = 0;
        } else {
            RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 1;
            lang = *(int32_t *)(settings + 0x593);
            Font_DrawText(g_resultsContinue[lang], g_SystemFonts[7],
                          g_gameWidth553000 / 2, g_gameHeight563C10 - 0x10);
            RESULTS_FONT_ALIGN(g_SystemFonts[7]) = 0;
        }
    }

    /* Row shade-blit transitions, including optional ghost row. */
    {
        int32_t rows = g_NumRacers;
        int32_t y2 = 0x57;
        int32_t sy = row_y - 0x1a;

        if (g_raceOrderingModeFlag553068 == 1 &&
            results_le_or_unord((double)(g_ghostBestTime525E44 / 100), g_raceTime553090)) {
            rows++;
        }

        for (i = 0; i < rows; ++i) {
            for (j = 0; j < g_NumRacers; ++j) {
                int32_t place = *(int32_t *)((uint8_t *)g_pGameRacerStates + (uint32_t)j * RESULTS_RACER_STRIDE + 0x3a0);
                if (place - i == 1)
                    break;
            }
            if (g_raceOrderingModeFlag553068 == 1 && j == g_NumRacers)
                j = 0;

            if (j < g_NumRacers && g_PlayerCarChoice > 0 && g_PlayerCarChoice < 6 && g_resetWord54F978 == 1) {
                int32_t w = g_gameWidth553000;
                int32_t pos = (int32_t)g_resetRacePosition54F9D0;
                if (g_gameMode527F6C == 3) {
                    if (pos == i) {
                        Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, y2 - 0x36, g_resetTurbo5DB038, y2,
                                       g_gameSurfaceBuffer563DB0, w / 2 - 0xa0, sy,
                                       g_pShadeTable5DFE64, 0x140, w);
                    } else if (pos < i) {
                        if ((i & 1) == 0) {
                            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x37, y2 - 0x36, 0x73, y2,
                                           g_gameSurfaceBuffer563DB0, w / 2 - 0x69, sy,
                                           g_pShadeTable5DFE64, 0x140, w);
                        } else {
                            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0xcd, y2 - 0x36, 0x109, y2,
                                           g_gameSurfaceBuffer563DB0, w / 2 + 0x2d, sy,
                                           g_pShadeTable5DFE64, 0x140, w);
                        }
                        Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x69, y2 - 0x27, 0xd7, y2 - 0xf,
                                       g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0x37, sy + 0xf,
                                       g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
                    }
                } else {
                    if (pos == i) {
                        Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, y2 - 0x36, g_resetTurbo5DB038, y2,
                                       g_gameSurfaceBuffer563DB0, w / 2 - 0xa0, sy,
                                       g_pShadeTable5DFE64, 0x140, w);
                    } else if (pos > i) {
                        if (g_PlayerCarChoice == 1) {
                            if ((i & 1) == 0) {
                                Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0, y2 - 0x36, 0x32, y2,
                                               g_gameSurfaceBuffer563DB0, w / 2 - 0xa0, sy,
                                               g_pShadeTable5DFE64, 0x140, w);
                            } else {
                                Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x10e, y2 - 0x36, 0x140, y2,
                                               g_gameSurfaceBuffer563DB0, w / 2 + 0x6e, sy,
                                               g_pShadeTable5DFE64, 0x140, w);
                            }
                            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x32, y2 - 0x27, 0x10e, y2 - 0xf,
                                           g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0x6e, sy + 0xf,
                                           g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
                        } else if (g_PlayerCarChoice == 3 || g_PlayerCarChoice == 5) {
                            if ((i & 1) == 0) {
                                Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x1e, y2 - 0x36, 0x50, y2,
                                               g_gameSurfaceBuffer563DB0, w / 2 - 0x82, sy,
                                               g_pShadeTable5DFE64, 0x140, w);
                            } else {
                                Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0xed, y2 - 0x36, 0x122, y2,
                                               g_gameSurfaceBuffer563DB0, w / 2 + 0x4d, sy,
                                               g_pShadeTable5DFE64, 0x140, w);
                            }
                            Race_ShadeBlit(g_pGameSurfaceBuffer563D40, 0x50, y2 - 0x27, 0xed, y2 - 0xf,
                                           g_gameSurfaceBuffer563DB0, g_gameWidth553000 / 2 - 0x50, sy + 0xf,
                                           g_pShadeTable5DFE64, 0x140, g_gameWidth553000);
                        }
                    }
                }
            }

            y2 += 0x3c;
            sy += row_step;
        }
    }

    if (g_raceNetworkState[0] != 2)
        Race_DrawResultsPrompt();

    g_menuRasterContext.command_list = (int32_t)(uint32_t)g_lisaDrawCommands;
    g_menuRasterContext.framebuffer = g_gameSurfaceBuffer563DB0;
    g_menuRasterContext.secondary_buffer = g_gameSurfaceBuffer563DB0;
    g_menuRasterContext.lookup = g_pActiveTAB;
    g_menuRasterContext.left = 0;
    g_menuRasterContext.top = 0;
    g_menuRasterContext.right = g_gameWidth553000 - 1;
    g_menuRasterContext.bottom = g_gameHeight563C10 - 1;
    return g_gameHeight563C10 - 1;
}
