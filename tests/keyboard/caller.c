#include <windows.h>
#include "input.h"
#include "input_directinput.h"
#include "menu.h"
#include "platform.h"
#include "race.h"

extern void Input_DispatchActiveControl(void);
extern volatile uint32_t g_raceControlRawFirst, g_raceControlRawSecond;
extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;
extern volatile unsigned char *volatile g_nativeCharacterQueueCursor;
extern volatile uint32_t g_nativeRepeatEpoch, g_nativeRepeatCounters[256];
extern volatile int32_t g_nativeKeyboardAcquired;
extern volatile uint32_t g_nativeInputTimerActive, g_nativeInputPeriod;
extern volatile UINT g_nativeInputTimerId;
extern volatile int32_t g_nativeRepeatDelay, g_nativeRepeatInterval;

static void (*volatile toggle)(void *, uint8_t) = Menu_ToggleScreenModeCallback;
static int32_t (*volatile dispatch)(void) = Game_StateDispatcher;
static IDirectInputDeviceAVtbl methods;
static IDirectInputDeviceA keyboard = {&methods};
static DIDEVICEOBJECTDATA *events;
static unsigned char queue[64];
static int polls, keys, failed;

static HRESULT WINAPI fetch(LPDIRECTINPUTDEVICEA self, DWORD size,
                            DIDEVICEOBJECTDATA *data, LPDWORD count, DWORD flags)
{
    if (self != &keyboard || size != 16 || *count != 32 || flags)
        failed = 1;
    if (polls)
        return (HRESULT)0x8007001e;
    *count = 2;
    events = data;
    data[0].dwOfs = 0x11e;
    data[0].dwData = 0x80;
    data[1].dwOfs = 30;
    data[1].dwData = 0;
    return 1;
}

static HRESULT WINAPI acquire(LPDIRECTINPUTDEVICEA self)
{
    if (self != &keyboard || g_nativeKeyboardAcquired)
        failed = 1;
    return 1;
}

static void key_event(int pressed, int code)
{
    if (code != 30 || pressed != (keys == 0) || Input_ReadHeldNative(code) != pressed)
        failed = 1;
    if (!keys)
        events[0].dwOfs = 0x120;
    ++keys;
}

static void poll_complete(void)
{
    if (keys != 2)
        failed = 1;
    ++polls;
}

static int missing_racer(EXCEPTION_POINTERS *info)
{
    EXCEPTION_RECORD *fault = info->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        fault->NumberParameters >= 2 && !fault->ExceptionInformation[0] &&
        fault->ExceptionInformation[1] == 0x27c)
        return EXCEPTION_EXECUTE_HANDLER;
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void)
{
    unsigned i;
    if (toggle != Menu_ToggleScreenModeCallback || dispatch != Game_StateDispatcher)
        return 40;
    g_nativeWindowInstance = GetModuleHandleA(NULL);
    g_nativeWindow = CreateWindowExA(0, "STATIC", "Keyboard fixture", WS_POPUP, 0, 0, 16, 16,
                                     NULL, NULL, g_nativeWindowInstance, NULL);
    if (!g_nativeWindow)
        return 48;
    g_nativeInputTimerActive = 0;
    g_nativeLastFrameTime = 97;
    g_nativeRepeatDelay = -1;
    g_nativeRepeatInterval = 15;
    if (Input_ReinitializeNative() != 1)
        return 42;
    if (!g_nativeKeyboardDevice || g_nativeInputTimerActive || g_nativeInputTimerId ||
        g_nativeRepeatDelay != -1 || g_nativeRepeatInterval != 15)
        return 49;
    if (g_nativeRepeatEpoch != 97)
        return 50;
    Input_ShutdownNative();
    g_nativeInputTimerActive = 1;
    g_nativeInputPeriod = 30000;
    g_nativeLastFrameTime = 102;
    if (Input_ReinitializeNative() != 1 || !g_nativeKeyboardDevice ||
        g_nativeInputTimerActive != 1 || !g_nativeInputTimerId)
        return 51;
    if (g_nativeRepeatEpoch != 102)
        return 52;
    Input_ShutdownNative();
    DestroyWindow(g_nativeWindow);

    methods.GetDeviceData = fetch;
    methods.Acquire = acquire;
    g_nativeKeyboardDevice = &keyboard;
    g_nativeCharacterQueueCursor = queue;
    g_inputKeyEventCallback = key_event;
    g_inputPollCallback = poll_complete;
    g_nativeLastFrameTime = 200;
    Input_TimerCallbackNative(1, 0, 0, 0, 0);
    if (failed || keys != 2 || polls != 1 || g_nativeRepeatEpoch != 200 ||
        Input_ReadHeldNative(30) || Input_ConsumePressNative(30) || Input_ConsumeRepeatNative(30) ||
        g_nativeRepeatCounters[30])
        return 44;
    if (queue[0] != 'D' || queue[32] != 'D' || g_nativeCharacterQueueCursor != queue + 1)
        return 41;
    g_nativeLastFrameTime = 215;
    Input_TimerCallbackNative(1, 0, 0, 0, 0);
    if (failed || polls != 2 || g_nativeRepeatEpoch != 200 || g_nativeKeyboardAcquired != 1)
        return 45;

    g_racePaused = -1;
    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = NULL;
    g_pGamePlayers = NULL;
    g_raceControlRawFirst = g_raceControlRawSecond = 77;
    for (i = 0; i < 16; ++i)
        g_raceControlCache[i] = 0xff;
    __try {
        Input_DispatchActiveControl();
        return 46;
    } __except (missing_racer(GetExceptionInformation())) {
        if (g_raceControlRawFirst || g_raceControlRawSecond)
            return 43;
        for (i = 0; i < 16; ++i)
            if (g_raceControlCache[i])
                return 47;
    }
    return 0;
}
