#include <string.h>

#include "input_directinput.h"
#include "platform.h"
#include "race.h"
#include "race_state_reset.h"
#include "surface.h"

extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;

static IDirectInputDeviceAVtbl keyboard_methods;
static IDirectInputDeviceA keyboard;
static RaceNotification notice[RACE_MAX_NOTIFICATIONS];
static uint32_t racers[2][0x484c / 4];
static unsigned char players[2][0x4c];

static int restore(void)
{
    return 1;
}

static HRESULT WINAPI read_keys(LPDIRECTINPUTDEVICEA device, DWORD width,
    DIDEVICEOBJECTDATA *records, LPDWORD count, DWORD flags)
{
    if (device != &keyboard || width != sizeof(*records) || flags != 0 || *count != 32)
        ExitProcess(40);
    *count = 0;
    return 0;
}

static int present(const unsigned char *pixels, int pitch, int x, int y, int width, int height,
    GfxSurfaceRecord *target, int dx, int dy)
{
    if (target != &g_nativePrimarySurface || notice[0].active != 1 || notice[1].active ||
        strcmp(notice[0].text, "MICK HAS QUIT THE GAME") != 0 || notice[0].duration_ticks != 80 ||
        notice[0].target_player != -1 || notice[0].y_offset != 8 || notice[0].elapsed_ticks ||
        g_gamePlayerQuitFlags[0] || g_gamePlayerQuitFlags[1] != 1 || g_gameHostQuitFlag ||
        racers[1][0x528 / 4] != 1)
        ExitProcess(42);
    if (racers[1][0x374 / 4] != 0 || racers[1][0x378 / 4] != 0xa5)
        ExitProcess(55);
    ExitProcess(0);
    return 0;
}

int main(void)
{
    keyboard_methods.GetDeviceData = read_keys;
    keyboard.lpVtbl = &keyboard_methods;
    g_nativeKeyboardDevice = &keyboard;
    g_surfaceRestore = restore;
    g_surfaceCopyPixels = present;
    g_raceViewportMode4949C4 = 1;
    g_NumRacers = 0;
    g_pRaceNotifications = notice;
    g_pGamePlayers = (unsigned char *)players;
    g_pGameRacerStates = (unsigned char *)racers;
    g_MultiplayerMode = 0;
    g_raceActivePhase552F18 = 4;
    g_gameInRace = 1;
    g_gameLanguageId = 0;
    g_RaceTimer_P2 = -1.0;
    g_resetWords54F948[0] = 0;
    g_resetWords54F948[1] = 0xc0240000; /* -10 avoids a physics pass. */
    g_nativeLastFrameTime = 50;
    g_gameNetworkEventCode = 102;
    g_gameQuittingPlayerIndex = 1;
    racers[1][0x374 / 4] = 2;
    racers[1][0x378 / 4] = 0xa5;
    strcpy((char *)&players[1][0x3c], "MICK");
    Game_StateDispatcher();
    return 43;
}
