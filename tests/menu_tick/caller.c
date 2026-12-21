#include "menu.h"
#include "menu_runtime.h"
#include "joystick.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_menuSubState;
extern volatile int32_t g_menuTickResult;
extern volatile int32_t g_menuPresentedFrameCount;
extern volatile int32_t g_menuExitRequested;
extern volatile double g_menuDeltaTime;
extern volatile MenuStoredDouble g_menuTimer850;
extern volatile MenuStoredDouble g_menuTimer5a8;
extern volatile MenuStoredDouble g_menuTransitionTimerStorageB;
extern volatile int32_t g_menuMasterVolume;
extern volatile int32_t g_menuAudioEnabled;
extern volatile int32_t g_menuAudioInitialized;
extern volatile int32_t g_menuAppliedCdMusicLevel;
extern volatile int32_t g_menuAppliedCdTrackMode;
extern volatile int32_t g_menuPendingSceneInit;
extern volatile int32_t g_menuCarSelectAnimTimer;
extern volatile int32_t g_menuSinglePlayerPageTimer;
extern volatile int32_t g_menuTwoPlayerPageTimer;
extern volatile int32_t g_menuTrackPreviewAnimTimer;
extern volatile int32_t g_menuKeyConflictTimer;
extern volatile int32_t g_menuCdPollTimer;
extern volatile int32_t g_menuPendingMultiplayerSelection;

static uint8_t s_ctrl[0x100];
static int32_t (*volatile s_keep_tick)(void) = Menu_Tick;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int32_t rc;
    if (!s_keep_tick) return fail(1);

    memset(s_ctrl, 0, sizeof(s_ctrl));
    g_menuSubState = 1;
    g_menuTickResult = 7;
    g_menuPresentedFrameCount = 10;
    rc = Menu_Tick();
    if (rc != 7 || g_menuPresentedFrameCount != 10) return fail(2);

    g_menuSubState = 2;
    g_menuTickResult = 3;
    rc = Menu_Tick();
    if (rc != 3 || g_menuPresentedFrameCount != 10) return fail(3);
    return 0;
}
