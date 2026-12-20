#include "menu.h"
#include "menu_runtime.h"
#include "joystick.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_menuSubState;
extern volatile int32_t g_menuUnknown4be5a0;
extern volatile int32_t g_menuUnknown4be72c;
extern volatile int32_t g_menuUnknown4be828;
extern volatile double g_menuDeltaTime;
extern volatile MenuStoredDouble g_menuTimer850;
extern volatile MenuStoredDouble g_menuTimer5a8;
extern volatile MenuStoredDouble g_menuTransitionTimerStorageB;
extern volatile int32_t g_menuMasterVolume;
extern volatile int32_t g_menuAudioEnabled;
extern volatile int32_t g_menuAudioInitialized;
extern volatile int32_t g_menuUnknown4be8bc;
extern volatile int32_t g_menuUnknown4be62c;
extern volatile int32_t g_menuUnknown4bf550;
extern volatile int32_t g_menuUnknown4be87c;
extern volatile int32_t g_menuUnknown4be594;
extern volatile int32_t g_menuUnknown4be588;
extern volatile int32_t g_menuUnknown4be724;
extern volatile int32_t g_menuUnknown4bf564;
extern volatile int32_t g_menuUnknown4be608;
extern volatile int32_t g_menuUnknown4be634;

static uint8_t s_ctrl[0x100];
static int32_t (*volatile s_keep_tick)(void) = Menu_Tick;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int32_t rc;
    if (!s_keep_tick) return fail(1);

    memset(s_ctrl, 0, sizeof(s_ctrl));
    g_menuSubState = 1;
    g_menuUnknown4be5a0 = 7;
    g_menuUnknown4be72c = 10;
    rc = Menu_Tick();
    if (rc != 7 || g_menuUnknown4be72c != 10) return fail(2);

    g_menuSubState = 2;
    g_menuUnknown4be5a0 = 3;
    rc = Menu_Tick();
    if (rc != 3 || g_menuUnknown4be72c != 10) return fail(3);
    return 0;
}
