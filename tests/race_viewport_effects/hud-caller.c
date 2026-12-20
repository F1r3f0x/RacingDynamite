#include <windows.h>
#include <stdio.h>
#include "race.h"
#include "platform.h"
#include "race_player_hud.h"

extern int32_t g_raceHudAssetCoordinateCompact[28];

static RaceNotification notices[5];
static uint32_t viewport[19];
static uint8_t config[200];
static uint8_t racer[0x484c], camera[464];
static uint32_t commands[8], packet[64];
static uint8_t shade[65536];
static int notice_draws, clip_calls;

static int clip(int x, int y, int right, int bottom)
{
    ++clip_calls;
    return 1;
}

static int draw(GfxSpriteHandle *handle, Point2D *position, const GfxSpriteTransform *transform)
{
    if ((uintptr_t)handle == 101) {
        if (transform || g_fonts[0].alignment != 1 || notice_draws != 0 ||
            position->x != 158 * 256 || position->y != 112 * 256)
            ExitProcess(65);
        g_SystemFonts[6] = 1;
        ++notice_draws;
    }
    return 1;
}

static int show_fault(const EXCEPTION_POINTERS *details)
{
    const EXCEPTION_RECORD *fault = details->ExceptionRecord;
    fprintf(stderr, "HUD fault at %p, code %08lx, referenced %08lx, notices %d, clips %d\n",
            fault->ExceptionAddress, fault->ExceptionCode,
            fault->NumberParameters > 1 ? fault->ExceptionInformation[1] : 0,
            notice_draws, clip_calls);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    g_pRaceNotifications = notices;
    notices[0].active = 1;
    notices[0].text[0] = 'A';
    notices[0].y_offset = 5;
    notices[0].elapsed_ticks = 5;
    notices[0].target_player = -1;
    notices[1] = notices[0];
    notices[1].elapsed_ticks = 6;
    g_gameWidth553000 = 320;
    g_raceHudFontLayoutIndex527F2C = 6;
    g_TimeTrialActive = 0;
    g_gameMode527F6C = 1;
    g_gameResolutionMode = 0;
    g_SpeedoPosition = g_raceHudPositionCompact;
    g_raceHudCoordinateTable = g_raceHudAssetCoordinateCompact;
    g_NumRacers = 0;
    g_RaceTimer = 0.0;
    g_pGamePlayers = (uint8_t *)viewport;
    g_pVehicleConfigs = config;
    g_pGameRacerStates = racer;
    g_pVehicleCameraStates = camera;
    if (Lisa_InitRasterizerBridge(320, 200, 8) != 1)
        ExitProcess(70);
    g_pShadeTable5DFE64 = shade;
    g_lisaDrawCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packet;
    viewport[0x34 / 4] = 320;
    viewport[0x38 / 4] = 120;

    g_spriteSetClip = clip;
    g_spriteDraw = draw;
    g_fonts[0].in_use = 1;
    g_fonts[0].is_proportional = 1;
    g_fonts[0].widths[33] = 4;
    g_fonts[0].glyph_present[33] = 1;
    g_fonts[0].glyph_handles[33] = (GfxSpriteHandle *)101;
    g_fonts[1].alignment = 2;
    __try {
        Race_DrawPlayerHud(0, 0);
    } __except (show_fault(GetExceptionInformation())) {
        return 71;
    }
    if (notice_draws != 1 || !clip_calls || g_fonts[0].alignment != 1 || g_fonts[1].alignment != 0)
        ExitProcess(66);
    return 0;
}
