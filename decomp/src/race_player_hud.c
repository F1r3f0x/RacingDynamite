/* Complete Windows player HUD; original source filename unknown. */
#include "race_player_hud.h"
#include "race_results_helpers.h"
#include "race_state_reset.h"
#include "menu.h"
#include "platform.h"
extern uint8_t * volatile g_pGamePlayers;
extern volatile double g_raceDeltaTime563D80;
#include "random.h"
#include "crt_float_to_integer.h"
#include <stdio.h>
#include <math.h>
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile int32_t g_hudFinishX[];
extern volatile int32_t g_hudFinishY[];
extern volatile GfxSpriteTransform g_hudFinishTransform;
const double g_hudHalf=0.5;
const double g_hudJitterPlus=0.04;
const double g_hudJitterMinus=-0.04;
const double g_hudNoCountdown=-1.0;
const double g_hudDecrease=-0.5;
const double g_hudLowPower=20.0;
const double g_hudCountdown100=100.0;
const double g_hudProgressDelay=250.0;
const double g_hudFinishedFrames=10.0;
const double g_hudCountdown50=50.0;
const double g_hudCountdown150=150.0;
const double g_hudCountdown200=200.0;
const double g_hudJitterRange=90.0;
const double g_hudJitterCenter=45.0;
const double g_hudFinishFrameRange=12.0;
char g_hudPositionFormat[3]="%d";
char g_hudWarningFrench[32]="ATTENTION, VOUS ETES DERNIER!";
char g_hudWarningSwedish[28]="VARNING, DU LIGGER SIST!";
char g_hudWarningSpanish[24]="AVISO, ERES EL ULTIMO";
char g_hudWarningItalian[24]="ATTENZIONE, SEI ULTIMO";
char g_hudWarningGerman[20]="SIE SIND LETZTER!";
char g_hudWarningEnglish[24]="WARNING, YOU'RE LAST!";
char g_hudPositionTotalFormat[8]="%d/%d";
char g_hudUnknownTime[12]="--:--:--";

#pragma data_seg(".RTEXT$V5")
int32_t g_raceHudAssetCoordinateWide[28] = {
    66, 12, -110, -56, -146, -176, -138,
    -125, -87, -110, -72, 6, 52, -46,
    -260, -46, -304, -38, -156, -10, 28,
    -202, 28, -50, 96, 60, -352, 2,
};
/* VA00497D78; root3EF30 indexes from this array minus one word.
 * Keep immediately after the canonical wide coordinate record. */
int32_t g_hudRoadIcons[80] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    1, 0, 3, 2, 5, 4, 7, 6, 8, 9,
    11, 10, 12, 13, 14, 15, 16, 17, 18, 19,
};
#pragma data_seg()

#define HUD_PLAYER_STRIDE 0x4c
#define HUD_CONFIG_STRIDE 0xc8
#define HUD_RACER_STRIDE  0x484c

#define HUD_IS_NAN_BITS(u0, u1) \
    ((((u1) & 0x7ff00000u) == 0x7ff00000u) && (((u1) & 0x000fffffu) != 0 || (u0) != 0))
#define HUD_IS_NAN(val) \
    ((cmp_a.d = (val)), HUD_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]))
#define HUD_NONZERO(val) \
    ((cmp_a.d = (val)), (((cmp_a.u[1] & 0x7fffffffu) | cmp_a.u[0]) != 0))
#define HUD_EQ_OR_UNORD(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (HUD_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) || HUD_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) || (cmp_a.d == cmp_b.d)))
#define HUD_LT_OR_UNORD(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (HUD_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) || HUD_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) || (cmp_a.d < cmp_b.d)))

/* @original Race_DrawPlayerHud (IGN_WIN.EXE @ 0x0043EF30, original source unknown)
 * Pure C behavioral port; preserves live pointer reads, x87 unordered branches,
 * split DWORD clamps, shared transform state and road-icon base-1 lookup. */
void Race_DrawPlayerHud(int32_t player_index, uint32_t forwarded_word)
{
    int32_t player_offset = player_index * HUD_PLAYER_STRIDE;
    int32_t racer_offset = player_index * HUD_RACER_STRIDE;
    int32_t config_offset = player_index * HUD_CONFIG_STRIDE;
    uint8_t *player;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
    Point2D position;
    double progress[8];
    char text[32];
    volatile union {
        double d;
        uint32_t u[2];
    } divisor_bits;
    volatile union {
        double d;
        uint32_t u[2];
    } cmp_a, cmp_b;

    (void)forwarded_word;

    player = g_pGamePlayers + player_offset;
    Gfx_SetClipDispatch(
        *(int32_t *)(player + 0x2c),
        *(int32_t *)(player + 0x30),
        *(int32_t *)(player + 0x34),
        *(int32_t *)(player + 0x38));

    /* Only signed-zero shake config or exact pause==1 suppresses jitter. */
    if (HUD_NONZERO(*(double *)(g_pVehicleConfigs + config_offset + 0x38)) &&
        g_racePaused != 1) {
        double unit = Random_GetUnitFloat();
        int is_minus = HUD_LT_OR_UNORD(unit, g_hudHalf);
        double shake = *(double *)(g_pVehicleConfigs + config_offset + 0x38);
        double jitter = shake * (is_minus ? g_hudJitterMinus : g_hudJitterPlus);
        player = g_pGamePlayers + player_offset;
        left = (int32_t)((double)*(int32_t *)(player + 0x2c) + jitter);
        top = (int32_t)((double)*(int32_t *)(player + 0x30) + jitter);
        right = (int32_t)((double)*(int32_t *)(player + 0x34) + jitter);
        bottom = (int32_t)((double)*(int32_t *)(player + 0x38) + jitter);
    } else {
        player = g_pGamePlayers + player_offset;
        left = *(int32_t *)(player + 0x2c);
        top = *(int32_t *)(player + 0x30);
        right = *(int32_t *)(player + 0x34);
        bottom = *(int32_t *)(player + 0x38);
    }

    /* Lap-clock panels snapshot font/coordinates before each formatter call. */
    if (g_gameMode527F6C != 3) {
        int32_t text_x = left + 7;
        int32_t draw_y;
        int32_t draw_font;
        char *label;
        uint8_t *racer;
        int32_t laps;

        position.x = text_x << 8;
        position.y = (top + 7) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[0], &position, 0);

        g_spriteRenderLookup = g_pShadeTable5DFE64;
        if (HUD_EQ_OR_UNORD(g_RaceTimer_P2, g_hudNoCountdown)) {
            draw_y = g_SpeedoPosition[0] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            racer = g_pGameRacerStates + racer_offset;
            label = Race_FormatLapTime(*(double *)(racer + 0x3a4));
        } else {
            draw_y = g_SpeedoPosition[0] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = g_hudUnknownTime;
        }
        Font_DrawText(label, draw_font, text_x, draw_y);

        position.x = text_x << 8;
        position.y = (g_raceHudCoordinateTable[0] + top) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[1], &position, 0);

        if (HUD_EQ_OR_UNORD(g_RaceTimer_P2, g_hudNoCountdown)) {
            racer = g_pGameRacerStates + racer_offset;
            laps = *(int32_t *)(racer + 0x374);
            draw_y = g_SpeedoPosition[1] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            if (laps == 0) {
                label = Race_FormatLapTime(*(double *)(racer + 0x3ac));
            } else {
                label = Race_FormatLapTime(*(double *)(racer + 0x3bc));
            }
        } else {
            draw_y = g_SpeedoPosition[1] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = g_hudUnknownTime;
        }
        Font_DrawText(label, draw_font, text_x, draw_y);

        racer = g_pGameRacerStates + racer_offset;
        laps = *(int32_t *)(racer + 0x374);
        if (laps == 1) {
            draw_y = g_SpeedoPosition[2] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = Race_FormatLapTime(*(double *)(racer + 0x3ac));
            Font_DrawText(label, draw_font, text_x, draw_y);
        } else if (laps > 1) {
            draw_y = g_SpeedoPosition[2] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = Race_FormatLapTime(*(double *)(racer + 0x3c4));
            Font_DrawText(label, draw_font, text_x, draw_y);
        }

        racer = g_pGameRacerStates + racer_offset;
        laps = *(int32_t *)(racer + 0x374);
        if (laps == 2) {
            draw_y = g_SpeedoPosition[3] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = Race_FormatLapTime(*(double *)(racer + 0x3ac));
            Font_DrawText(label, draw_font, text_x, draw_y);
        } else if (laps > 2) {
            draw_y = g_SpeedoPosition[3] + top;
            draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 17];
            label = Race_FormatLapTime(*(double *)(racer + 0x3cc));
            Font_DrawText(label, draw_font, text_x, draw_y);
        }
    }

    /* Live standings branch; mode 3 displays current/total and keeps original rank field. */
    if (g_NumRacers > 1 || g_raceOrderingModeFlag553068 == 1) {
        uint8_t *racer;
        int32_t rank;
        int32_t draw_y;
        int32_t draw_x;
        int32_t draw_font;

        if (g_gameMode527F6C != 3) {
            position.x = (g_raceHudCoordinateTable[1] + left) << 8;
            position.y = (g_raceHudCoordinateTable[2] + bottom) << 8;
            Gfx_DrawDispatch(g_raceHudAssetHandles[2], &position, 0);
            racer = g_pGameRacerStates + racer_offset;
            rank = *(int32_t *)(racer + 0x528) ? *(int32_t *)(racer + 0x3a0) : *(int32_t *)(racer + 0x39c);
            sprintf(text, g_hudPositionFormat, rank);
        } else {
            racer = g_pGameRacerStates + racer_offset;
            if (*(int32_t *)(racer + 0x528) == 0) {
                sprintf(text, g_hudPositionTotalFormat,
                        *(int32_t *)(racer + 0x39c), g_resetEliminationCount527F24);
            } else {
                sprintf(text, g_hudPositionFormat, *(int32_t *)(racer + 0x39c));
            }
        }
        draw_y = g_SpeedoPosition[5] + bottom;
        draw_x = g_SpeedoPosition[4] + left;
        draw_font = (int32_t)g_raceHudAssetHandles[g_ActiveFontColor + 23];
        Font_DrawText(text, draw_font, draw_x, draw_y);
    }

    Race_DrawSpeedometer(player_index);

    /* Power-level smoothing, sequential increase/decrease checks and split DWORD clamps. */
    {
        uint8_t *racer = g_pGameRacerStates + racer_offset;
        int32_t target_int = *(int32_t *)(racer + 0x27c) << 2;
        double target = (double)target_int;
        double level = *(double *)(racer + 0x280);

        divisor_bits.u[0] = (uint32_t)target_int;
        divisor_bits.u[1] = 0;

        if (!HUD_IS_NAN(level) && target > level) {
            *(double *)(racer + 0x280) = level + g_raceDeltaTime563D80 * g_hudHalf;
            racer = g_pGameRacerStates + racer_offset;
            target_int = *(int32_t *)(racer + 0x27c) << 2;
            target = (double)target_int;
            divisor_bits.d = target;
            if (HUD_LT_OR_UNORD(target, *(double *)(racer + 0x280))) {
                *(uint32_t *)(racer + 0x284) = divisor_bits.u[1];
                *(uint32_t *)(racer + 0x280) = divisor_bits.u[0];
            }
        }

        racer = g_pGameRacerStates + racer_offset;
        target_int = *(int32_t *)(racer + 0x27c) << 2;
        target = (double)target_int;
        divisor_bits.u[0] = (uint32_t)target_int;
        if (HUD_LT_OR_UNORD(target, *(double *)(racer + 0x280))) {
            *(double *)(racer + 0x280) = *(double *)(racer + 0x280) + g_raceDeltaTime563D80 * g_hudDecrease;
            racer = g_pGameRacerStates + racer_offset;
            target_int = *(int32_t *)(racer + 0x27c) << 2;
            target = (double)target_int;
            divisor_bits.d = target;
            if (!HUD_IS_NAN(*(double *)(racer + 0x280)) && target > *(double *)(racer + 0x280)) {
                *(uint32_t *)(racer + 0x284) = divisor_bits.u[1];
                *(uint32_t *)(racer + 0x280) = divisor_bits.u[0];
            }
        }

        position.x = (g_raceHudCoordinateTable[3] + right) << 8;
        position.y = (g_raceHudCoordinateTable[4] + bottom) << 8;
        {
            int32_t frame_index = (int32_t)*(double *)(g_pGameRacerStates + racer_offset + 0x280);
            Gfx_DrawDispatch(g_raceHudAssetHandles[frame_index + 5], &position, 0);
        }
    }

    /* Font-specific divisor; unsupported colors retain the previous scratch words. */
    if (g_ActiveFontColor == 0) {
        divisor_bits.u[0] = 0xcccccccdU;
        divisor_bits.u[1] = 0x4010ccccU;
    }
    if (g_ActiveFontColor == 1) {
        divisor_bits.u[0] = 0xcccccccdU;
        divisor_bits.u[1] = 0x4000ccccU;
    }
    if (g_ActiveFontColor == 2) {
        divisor_bits.u[0] = 0x00000000U;
        divisor_bits.u[1] = 0x3ff00000U;
    }

    /* Publish two 48-byte power triangles with live pointer reads and ordered writes. */
    {
        uint32_t *cmds = g_lisaDrawCommands;
        volatile uint32_t *pkt;
        double divisor = divisor_bits.d;
        int32_t y_base;
        double power_val;

        cmds[0] = (uint32_t)g_lisaRasterPacketStorage;
        g_lisaDrawCommands[1] = (uint32_t)(g_lisaRasterPacketStorage + 0x30);
        g_lisaDrawCommands[2] = 0;

        ((volatile uint32_t *)g_lisaRasterPacketStorage)[0] = 0xf;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[1] = (uint32_t)((g_raceHudCoordinateTable[0x11] + right) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[2] = (uint32_t)((g_raceHudCoordinateTable[0x12] + bottom) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[3] = 0;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[4] = (uint32_t)((g_raceHudCoordinateTable[0x11] + right) << 8);
        power_val = *(double *)(g_pGameRacerStates + racer_offset + 0x534);
        y_base = g_raceHudCoordinateTable[0x12] + bottom;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[5] = (uint32_t)((int32_t)((double)y_base - power_val / divisor) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[6] = 0;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[7] = (uint32_t)((g_raceHudCoordinateTable[0x13] + right) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[8] = (uint32_t)((g_raceHudCoordinateTable[0x12] + bottom) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[9] = 0;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[10] = 0xd7;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[11] = 0;

        ((volatile uint32_t *)g_lisaRasterPacketStorage)[12] = 0xf;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[13] = (uint32_t)((g_raceHudCoordinateTable[0x13] + right) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[14] = (uint32_t)((g_raceHudCoordinateTable[0x12] + bottom) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[15] = 0;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[16] = (uint32_t)((g_raceHudCoordinateTable[0x11] + right) << 8);
        power_val = *(double *)(g_pGameRacerStates + racer_offset + 0x534);
        y_base = g_raceHudCoordinateTable[0x12] + bottom;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[17] = (uint32_t)((int32_t)((double)y_base - power_val / divisor) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[18] = 0;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[19] = (uint32_t)((g_raceHudCoordinateTable[0x13] + right) << 8);
        power_val = *(double *)(g_pGameRacerStates + racer_offset + 0x534);
        y_base = g_raceHudCoordinateTable[0x12] + bottom;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[20] = (uint32_t)((int32_t)((double)y_base - power_val / divisor) << 8);
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[21] = 0;
        pkt = (volatile uint32_t *)g_lisaRasterPacketStorage;
        pkt[22] = 0xd7;
        ((volatile uint32_t *)g_lisaRasterPacketStorage)[23] = 0;

        Race_ExecuteRasterCommands(&g_menuRasterContext);

        position.x = (g_raceHudCoordinateTable[0x0d] + right) << 8;
        position.y = (g_raceHudCoordinateTable[0x0e] + bottom) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[14], &position, 0);
    }

    /* Warning animation uses raw C0 comparisons, including unordered, and pause/network conjunction. */
    {
        uint8_t *racer = g_pGameRacerStates + racer_offset;
        int32_t warn_state = *(int32_t *)(racer + 0x53c);
        double power = *(double *)(racer + 0x534);

        if (warn_state == 0 &&
            !HUD_LT_OR_UNORD(power, g_hudLowPower) &&
            HUD_LT_OR_UNORD(power, g_hudCountdown100)) {
            position.x = (g_raceHudCoordinateTable[0x0f] + right) << 8;
            position.y = (g_raceHudCoordinateTable[0x10] + bottom) << 8;
            Gfx_DrawDispatch(g_raceHudAssetHandles[15], &position, 0);
        } else if (warn_state == 0 && !HUD_LT_OR_UNORD(power, g_hudCountdown100)) {
            int32_t *flash_timer;
            if (g_racePaused == 0 || g_raceNetworkState[0] != 2) {
                flash_timer = (int32_t *)(racer + 0x540);
                *flash_timer = *flash_timer + 1;
                flash_timer = (int32_t *)(g_pGameRacerStates + racer_offset + 0x540);
                if (*flash_timer > 14) {
                    *flash_timer = 0;
                }
            }
            position.x = (g_raceHudCoordinateTable[0x0f] + right) << 8;
            position.y = (g_raceHudCoordinateTable[0x10] + bottom) << 8;
            if (*(int32_t *)(g_pGameRacerStates + racer_offset + 0x540) < 7) {
                Gfx_DrawDispatch(g_raceHudAssetHandles[16], &position, 0);
            } else {
                Gfx_DrawDispatch(g_raceHudAssetHandles[15], &position, 0);
            }
        } else if (warn_state > 0 || HUD_LT_OR_UNORD(power, g_hudLowPower)) {
            int32_t *flash_timer;
            if (g_racePaused == 0 || g_raceNetworkState[0] != 2) {
                flash_timer = (int32_t *)(racer + 0x540);
                *flash_timer = *flash_timer + 1;
                flash_timer = (int32_t *)(g_pGameRacerStates + racer_offset + 0x540);
                if (*flash_timer > 1) {
                    *flash_timer = 0;
                }
            }
            position.x = (g_raceHudCoordinateTable[0x0f] + right) << 8;
            position.y = (g_raceHudCoordinateTable[0x10] + bottom) << 8;
            {
                int32_t icon_idx = *(int32_t *)(g_pGameRacerStates + racer_offset + 0x540);
                Gfx_DrawDispatch(g_raceHudAssetHandles[icon_idx + 15], &position, 0);
            }
        }
    }

    /* Signed road direction and flash counter; negative direction uses alternate 12-byte half. */
    {
        uint8_t *racer = g_pGameRacerStates + racer_offset;
        if (*(int32_t *)(racer + 0x528) == 0 &&
            HUD_EQ_OR_UNORD(g_RaceTimer_P2, g_hudNoCountdown)) {
            int32_t sec = *(int32_t *)(racer + 0x364);
            int32_t seg_idx;
            if (sec >= 0) {
                seg_idx = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + sec * 24);
            } else {
                int32_t abs_sec = -sec;
                seg_idx = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + abs_sec * 24 + 12);
            }

            if (*(int32_t *)(racer + 0x580) > 25 && *(int32_t *)(racer + 0x368) > sec) {
                uint8_t *p = g_pGamePlayers + player_offset;
                int32_t p_left = *(int32_t *)(p + 0x2c);
                int32_t center_x = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudAssetTable[0x8a] / 2;
                position.x = center_x << 8;
                position.y = (g_raceHudCoordinateTable[0x1b] + top) << 8;
                Gfx_DrawDispatch(g_raceHudAssetHandles[48], &position, 0);
            } else {
                int32_t icon = *(int32_t *)((const uint8_t *)g_TrackSegmentTable + seg_idx * 12 + 8);
                if (icon > 0) {
                    int32_t flash = ++(*(int32_t *)(racer + 0x5f8));
                    if (((flash / 4) % 2) == 0 || flash >= 24) {
                        uint8_t *p = g_pGamePlayers + player_offset;
                        int32_t p_left = *(int32_t *)(p + 0x2c);
                        int32_t center_x = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudAssetTable[0x8a] / 2;
                        int32_t clamped_icon;
                        int32_t handle_idx;
                        position.x = center_x << 8;
                        position.y = (g_raceHudCoordinateTable[0x1b] + top) << 8;
                        clamped_icon = *(int32_t *)((const uint8_t *)g_TrackSegmentTable + seg_idx * 12 + 8);
                        if (clamped_icon > 16) {
                            clamped_icon = 16;
                        }
                        /* Road-icon lookup begins one DWORD before its canonical initialized table. */
                        handle_idx = g_hudRoadIcons[g_raceTrackStyle563CE8 * 20 + clamped_icon - 1];
                        Gfx_DrawDispatch(g_raceHudAssetHandles[handle_idx + 33], &position, 0);
                    }
                } else {
                    *(int32_t *)(racer + 0x5f8) = 0;
                }
            }
        }
    }

    /* Mode 3 last-place warning and elimination progress bar. */
    if (g_gameMode527F6C == 3) {
        uint8_t *racer = g_pGameRacerStates + racer_offset;
        int32_t progress_height;
        int32_t i;

        if (*(int32_t *)(racer + 0x39c) == (int32_t)g_resetEliminationCount527F24 &&
            *(int32_t *)(racer + 0x528) == 0 &&
            (g_racePaused == 0 || g_raceNetworkState[0] != 2)) {
            int32_t lang = *(const int32_t *)((const uint8_t *)&g_gameSavedSettings + 0x593);
            const char *msg = 0;
            if (lang == 0) {
                msg = g_hudWarningEnglish;
            } else if (lang == 1) {
                msg = g_hudWarningGerman;
            } else if (lang == 2) {
                msg = g_hudWarningItalian;
            } else if (lang == 3) {
                msg = g_hudWarningSpanish;
            } else if (lang == 4) {
                msg = g_hudWarningSwedish;
            } else if (lang == 5) {
                msg = g_hudWarningFrench;
            }
            if (msg != 0) {
                sprintf(text, msg);
            }
            if (player_index == 0 && g_IsSplitScreen == 0) {
                Race_AddNotification(text, 0, 1, -1);
            } else if (player_index == 0 && g_IsSplitScreen == 1) {
                Race_AddNotification(text, 0, 1, 0);
            } else if (player_index == 1 && g_IsSplitScreen == 1) {
                Race_AddNotification(text, 0, 1, 1);
            }
        }

        player = g_pGamePlayers + player_offset;
        position.x = (*(int32_t *)(player + 0x2c) + 8) << 8;
        position.y = (*(int32_t *)(player + 0x30) + 8) << 8;
        Gfx_DrawDispatch(
            (g_gameResolutionMode == 0) ? g_raceHudTallHandle : g_raceHudWideTallHandle,
            &position, 0);

        progress_height = (g_gameResolutionMode == 0) ? 120 : 300;
        for (i = g_NumRacers - 1; i >= 0; --i) {
            int32_t r_off = i * HUD_RACER_STRIDE;
            int32_t p_off = i * HUD_PLAYER_STRIDE;
            if (!HUD_LT_OR_UNORD(g_raceOrderingElapsedTime5285D8, g_hudProgressDelay)) {
                double sec_abs = fabs((double)*(int32_t *)(g_pGameRacerStates + r_off + 0x364));
                progress[i] = sec_abs / (double)g_TrackSplineCount;
            } else {
                progress[i] = 0.0;
            }

            if (*(int32_t *)(g_pGameRacerStates + r_off + 0x528) == 0) {
                int32_t dy = (int32_t)((double)progress_height * progress[i]);
                uint8_t *vp = g_pGamePlayers + player_offset;
                position.x = (*(int32_t *)(vp + 0x2c) + 5) << 8;
                position.y = (*(int32_t *)(vp + 0x30) - dy + progress_height + 5) << 8;
                Gfx_DrawDispatch(
                    g_raceHudAssetGridHandles[*(int32_t *)(g_pGamePlayers + p_off)],
                    &position, 0);

                if (*(int32_t *)(g_pGameRacerStates + r_off + 0x39c) == 1) {
                    vp = g_pGamePlayers + player_offset;
                    position.x = (*(int32_t *)(vp + 0x2c) + 0x13) << 8;
                    position.y = (*(int32_t *)(vp + 0x30) - dy + progress_height + 8) << 8;
                    Gfx_DrawDispatch(g_raceHudMarkerHandle, &position, 0);
                }
            }
        }

        for (i = g_NumRacers - 1; i >= 0; --i) {
            int32_t r_off = i * HUD_RACER_STRIDE;
            uint8_t *ri = g_pGameRacerStates + r_off;
            if (*(int32_t *)(ri + 0x528) == 1 &&
                HUD_LT_OR_UNORD(*(double *)(ri + 0x60c), g_hudFinishedFrames) &&
                *(int32_t *)(ri + 0x3a0) != 1) {
                uint8_t *vp = g_pGamePlayers + player_offset;
                int32_t dy = (int32_t)((double)progress_height * progress[i]);
                int32_t small_idx;
                position.x = *(int32_t *)(vp + 0x2c) << 8;
                position.y = (*(int32_t *)(vp + 0x30) - dy + progress_height) << 8;
                small_idx = (int32_t)*(double *)(ri + 0x60c);
                Gfx_DrawDispatch(g_raceHudSmallGridHandles[small_idx], &position, 0);
            }
        }

        /* Player 1 gets the original extra live progress publication. */
        if (player_index == 1 && *(int32_t *)(g_pGameRacerStates + 0x4d74) == 0) {
            double prog1;
            int32_t dy;
            uint8_t *vp;
            if (!HUD_LT_OR_UNORD(g_raceOrderingElapsedTime5285D8, g_hudProgressDelay)) {
                double sec_abs = fabs((double)*(int32_t *)(g_pGameRacerStates + 0x4bb0));
                prog1 = sec_abs / (double)g_TrackSplineCount;
            } else {
                prog1 = 0.0;
            }
            vp = g_pGamePlayers + player_offset;
            dy = (int32_t)((double)progress_height * prog1);
            position.x = (*(int32_t *)(vp + 0x2c) + 5) << 8;
            position.y = (*(int32_t *)(vp + 0x30) - dy + progress_height + 5) << 8;
            Gfx_DrawDispatch(
                g_raceHudAssetGridHandles[*(int32_t *)(g_pGamePlayers + 0x4c)],
                &position, 0);
        }
    }

    /* Countdown panels and once-per-phase spatial sounds. */
    if (!HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown50) &&
        HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown100)) {
        uint8_t *p = g_pGamePlayers + player_offset;
        int32_t p_left = *(int32_t *)(p + 0x2c);
        int32_t cx = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudCoordinateTable[0x18] / 2;
        position.x = cx << 8;
        position.y = (g_raceHudCoordinateTable[0x19] + top) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[29], &position, 0);
    } else if (!HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown100) &&
               HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown150)) {
        uint8_t *p;
        int32_t p_left;
        int32_t cx;
        if (g_resetBeep563C38 == 0) {
            uint8_t *racer = g_pGameRacerStates + racer_offset;
            float rx = (float)(int32_t)*(double *)(racer + 0x48);
            float rz = (float)(int32_t)*(double *)(racer + 0x50);
            Race_PlaySpatialSound(0, 4, 0, 0, 0x10000, 0x55f0, 0, rx, rz);
            g_resetBeep563C38 = 1;
        }
        p = g_pGamePlayers + player_offset;
        p_left = *(int32_t *)(p + 0x2c);
        cx = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudCoordinateTable[0x18] / 2;
        position.x = cx << 8;
        position.y = (g_raceHudCoordinateTable[0x19] + top) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[30], &position, 0);
    } else if (!HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown150) &&
               HUD_LT_OR_UNORD(g_RaceTimer_P2, g_hudCountdown200)) {
        uint8_t *p;
        int32_t p_left;
        int32_t cx;
        if (g_resetBeep563C38 == 1) {
            uint8_t *racer = g_pGameRacerStates + racer_offset;
            float rx = (float)(int32_t)*(double *)(racer + 0x48);
            float rz = (float)(int32_t)*(double *)(racer + 0x50);
            Race_PlaySpatialSound(0, 4, 0, 0, 0x10000, 0x55f0, 0, rx, rz);
            g_resetBeep563C38 = 2;
        }
        p = g_pGamePlayers + player_offset;
        p_left = *(int32_t *)(p + 0x2c);
        cx = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudCoordinateTable[0x18] / 2;
        position.x = cx << 8;
        position.y = (g_raceHudCoordinateTable[0x19] + top) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[31], &position, 0);
    } else if (HUD_EQ_OR_UNORD(g_RaceTimer_P2, g_hudNoCountdown) &&
               HUD_LT_OR_UNORD(g_raceOrderingElapsedTime5285D8, g_hudProgressDelay)) {
        uint8_t *p;
        int32_t p_left;
        int32_t cx;
        if (g_resetBeep563C38 == 2) {
            uint8_t *racer = g_pGameRacerStates + racer_offset;
            float rx = (float)(int32_t)*(double *)(racer + 0x48);
            float rz = (float)(int32_t)*(double *)(racer + 0x50);
            Race_PlaySpatialSound(0, 4, 1, 0, 0x10000, 0x55f0, 0, rx, rz);
            g_resetBeep563C38 = 3;
        }
        p = g_pGamePlayers + player_offset;
        p_left = *(int32_t *)(p + 0x2c);
        cx = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2 - g_raceHudCoordinateTable[0x18] / 2;
        position.x = cx << 8;
        position.y = (g_raceHudCoordinateTable[0x19] + top) << 8;
        Gfx_DrawDispatch(g_raceHudAssetHandles[32], &position, 0);
    }

    /* Finish panel gating and six timer/particle slots (40-byte player stride). */
    if ((HUD_IS_NAN(g_RaceTimer) || g_RaceTimer >= 0.0) &&
        (int32_t)g_resetShake527F40[player_index] < 120 &&
        !(g_gameMode527F6C == 2 && g_NumRacers <= 1)) {
        int32_t rank_fin = *(int32_t *)(g_pGameRacerStates + racer_offset + 0x3a0);
        int32_t rank_ok = (g_gameMode527F6C == 3) ? (rank_fin < 2) : (rank_fin < 4);
        if (rank_ok && *(int32_t *)(g_pGameRacerStates + racer_offset + 0x528) == 1) {
            uint8_t *racer = g_pGameRacerStates + racer_offset;
            int32_t timer_5d4 = *(int32_t *)(racer + 0x5d4);
            int32_t base_slot = player_index * 10;
            int32_t k;

            if (timer_5d4 > 0 &&
                *(int32_t *)(racer + 0x3a0) < 4 &&
                !(g_gameMode527F6C == 2 && g_NumRacers <= 1)) {
                uint8_t *p = g_pGamePlayers + player_offset;
                int32_t p_left = *(int32_t *)(p + 0x2c);
                const GfxSpriteTransform *xf;

                position.x = (p_left + (*(int32_t *)(p + 0x34) - p_left) / 2) << 8;
                position.y = ((bottom - top) / 2) << 8;
                g_hudFinishTransform.angle_radians = 0.0f;
                g_hudFinishTransform.scale = (float)((double)*(int32_t *)(racer + 0x5d4) * g_hudJitterPlus);
                xf = (*(int32_t *)(racer + 0x5d4) < 25) ? (const GfxSpriteTransform *)&g_hudFinishTransform : 0;
                Gfx_DrawDispatch((&g_raceHudPanelHandle)[*(int32_t *)(racer + 0x3a0)], &position, xf);

                if ((int32_t)g_resetHudTimers6192A0[base_slot] >= 100 &&
                    g_resetFinish5531C0[player_index] == 0) {
                    uint8_t *r2 = g_pGameRacerStates + racer_offset;
                    float rx = (float)(int32_t)*(double *)(r2 + 0x48);
                    float rz = (float)(int32_t)*(double *)(r2 + 0x50);
                    Race_PlaySpatialSound(0, 4, 5, 0, 0x10000, 0x55f0, 0, rx, rz);
                    g_resetFinish5531C0[player_index] = 1;
                }
            }

            for (k = 0; k < 6; ++k) {
                int32_t slot = base_slot + k;
                if ((int32_t)g_resetHudTimers6192A0[slot] > 12 &&
                    (int32_t)g_resetShake527F40[player_index] < 40) {
                    uint8_t *p = g_pGamePlayers + player_offset;
                    int32_t p_left = *(int32_t *)(p + 0x2c);
                    double rx_val = Random_GetUnitFloat() * g_hudJitterRange - g_hudJitterCenter;
                    int32_t cx = p_left + (*(int32_t *)(p + 0x34) - p_left) / 2;
                    double ry_val;
                    int32_t cy;

                    g_hudFinishX[slot] = (int32_t)(rx_val * (double)g_hudFinishTransform.scale + (double)cx);
                    ry_val = Random_GetUnitFloat() * g_hudJitterRange - g_hudJitterCenter;
                    cy = (bottom - top) / 2;
                    g_hudFinishY[slot] = (int32_t)(ry_val * (double)g_hudFinishTransform.scale + (double)cy);

                    if ((int32_t)g_resetHudTimers6192A0[slot] >= 100) {
                        g_resetHudTimers6192A0[slot] = (uint32_t)(int32_t)(Random_GetUnitFloat() * g_hudFinishFrameRange);
                    } else {
                        g_resetHudTimers6192A0[slot] = 0;
                    }
                }
                if ((int32_t)g_resetHudTimers6192A0[slot] < 13) {
                    g_hudFinishTransform.scale = 0.5f;
                    g_hudFinishTransform.angle_radians = 0.0f;
                    position.x = g_hudFinishX[slot] << 8;
                    position.y = g_hudFinishY[slot] << 8;
                }
            }
        }
    }

    /* Notifications run on every nonfaulting exit. */
    Race_DrawNotifications();
}
