#include "race_viewport.h"
#include "race.h"
#include "race_state_reset.h"
#include "race_results_ui.h"
#include "menu.h"
#include "platform.h"
#include "lisa3d.h"
#include <string.h>

extern volatile uint32_t g_gameStateArray54F920[10];
extern volatile int32_t g_raceTrialLimitFlag563C60;
extern volatile uint32_t g_resetShake527F40[2];
extern volatile int32_t g_racePaused;
extern int32_t g_CurrentTrackIndex;
extern uint8_t * volatile g_pCarNameHandles553788;
extern volatile int32_t g_variable5532B0;
extern volatile int32_t g_raceExitFlag563D88;
extern volatile int32_t g_ShowDebugCoords;

static uint8_t s_racers[2 * 0x484c];
static uint8_t s_players[2 * 0x4c];
static uint8_t s_cfgs[2 * 0xc8];
static uint8_t s_cam[0x100];
static uint8_t s_descs[64 * 4];
static int32_t s_road[12];
static int32_t s_seg[6];
static uint32_t s_cmds[16];
static uint8_t s_grad[1024];
static uint8_t s_lut[65536];
static void (*volatile s_keep_vp)(double) = Race_RenderViewportFrame;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    if (!s_keep_vp) return fail(1);

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_cfgs, 0, sizeof(s_cfgs));
    memset(s_cam, 0, sizeof(s_cam));
    memset(s_descs, 0, sizeof(s_descs));
    memset(s_road, 0, sizeof(s_road));
    memset(s_seg, 0, sizeof(s_seg));
    memset(s_cmds, 0, sizeof(s_cmds));
    memset(s_grad, 0, sizeof(s_grad));
    memset(s_lut, 0, sizeof(s_lut));

    g_lisaDrawCommands = s_cmds;
    g_lisaCamera = (LisaCamera *)s_cam;
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pVehicleConfigs = s_cfgs;
    g_pCarNameHandles553788 = s_descs;
    g_pTrackRoadSequence = s_road;
    g_TrackSegmentTable = s_seg;
    g_gameViewGradientTable = s_grad;
    g_pShadeTable5DFE64 = s_lut;
    g_menuUnknown4be610 = s_lut;
    g_menuFrameBuffer = g_gameSurfaceBuffer563DB0;

    g_NumRacers = 1;
    g_leaderVehicle4949A4 = 0;
    g_CurrentTrackIndex = 5;
    g_IsSplitScreen = 0;
    g_SplitScreenMode = 0;
    g_ScreenSizeSetting = 1;
    g_gameMode527F6C = 1; /* skip ghost save file write */
    g_raceTrialLimitFlag563C60 = 1;
    g_resetMusicVolume552F4C = 1;
    g_raceExitFlag563D88 = 0;
    g_variable5532B0 = 1; /* skip HUD draw with uninitialized sprites */
    g_ShowDebugCoords = 0;
    g_racePaused = 1;
    g_menuResolutionMode = 0;
    g_gameWidth553000 = g_screenResolutions[0].width = 8;
    g_gameHeight563C10 = g_screenResolutions[0].height = 4;
    g_RaceTimer = 10.0;
    g_RaceTimer_P2 = 0.0;
    g_gameStateArray54F920[3] = 0;
    g_gameStateArray54F920[5] = 0;
    g_resetShake527F40[0] = 10;
    g_resetShake527F40[1] = 20;
    *(int32_t *)(s_racers + 0x364) = 0x20;
    *(int32_t *)(s_descs + 32 + 0x1c) = 2;
    memset(g_gameSurfaceBuffer563DB0, 0xaa, 32);

    Race_RenderViewportFrame(2.0);
    if (g_raceExitFlag563D88 != 2) return fail(2);
    if (g_resetShake527F40[0] != 12) return fail(3);
    if (g_gameSurfaceBuffer563DB0[0] != 0) return fail(4);
    return 0;
}
