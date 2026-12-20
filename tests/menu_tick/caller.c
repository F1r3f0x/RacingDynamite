#include "menu.h"
#include "menu_runtime.h"
#include "joystick.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_menuSubState;
extern volatile int32_t g_menuStateSlot12;
extern volatile int32_t g_menuStateSlot38;
extern volatile int32_t g_menuStateSlot39;
extern volatile double g_menuDeltaTime;
extern volatile MenuStoredDouble g_menuTimer850;
extern volatile MenuStoredDouble g_menuTimer5a8;
extern volatile MenuStoredDouble g_menuTransitionTimerStorageB;
extern volatile int32_t g_menuMasterVolume;
extern volatile int32_t g_menuAudioEnabled;
extern volatile int32_t g_menuAudioInitialized;
extern volatile int32_t g_menuStateSlot52;
extern volatile int32_t g_menuStateSlot29;
extern volatile int32_t g_menuStateSlot53;
extern volatile int32_t g_menuStateSlot47;
extern volatile int32_t g_menuStateSlot09;
extern volatile int32_t g_menuStateSlot07;
extern volatile int32_t g_menuStateSlot36;
extern volatile int32_t g_menuStateSlot56;
extern volatile int32_t g_menuStateSlot23;
extern volatile int32_t g_menuStateSlot30;

static uint8_t s_ctrl[0x100];
static int32_t (*volatile s_keep_tick)(void) = Menu_Tick;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int32_t rc;
    if (!s_keep_tick) return fail(1);

    memset(s_ctrl, 0, sizeof(s_ctrl));
    g_menuSubState = 1;
    g_menuStateSlot12 = 7;
    g_menuStateSlot38 = 10;
    rc = Menu_Tick();
    if (rc != 7 || g_menuStateSlot38 != 10) return fail(2);

    g_menuSubState = 2;
    g_menuStateSlot12 = 3;
    rc = Menu_Tick();
    if (rc != 3 || g_menuStateSlot38 != 10) return fail(3);
    return 0;
}
