#include <windows.h>
#include <string.h>
#include "platform.h"
#include "race.h"
#include "input.h"

extern void Input_DispatchActiveControl(void);
extern volatile unsigned char g_nativeKeyboardHeld[256];
static int32_t player[19];
static uint8_t racer[0x484c];
static double road[6];
static DWORD blocked;

static int missing_gear(EXCEPTION_POINTERS *info)
{
    EXCEPTION_RECORD *fault = info->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        fault->NumberParameters >= 2 && !fault->ExceptionInformation[0] &&
        fault->ExceptionInformation[1] == blocked)
        return EXCEPTION_EXECUTE_HANDLER;
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void)
{
    uint8_t *bindings = (uint8_t *)player;
    uint8_t *page, *car;
    int32_t *gear = (int32_t *)(racer + 0x27c);
    volatile int32_t *controls = (volatile int32_t *)g_raceControlCache;
    DWORD protection;
    int i;

    g_ActiveVehicleIndex = 0;
    g_racePaused = 0;
    g_pGamePlayers = bindings;
    g_pGameRacerStates = racer;
    for (i = 0; i < 8; ++i)
        bindings[28+i] = (uint8_t)(20+i);

    /* A negative device skips both joystick and movement, but still shifts. */
    player[2] = -1;
    *gear = 1;
    g_nativeKeyboardHeld[24] = 1;
    Input_DispatchActiveControl();
    if (*gear != 2 || player[10] != 24)
        return 41;
    *gear = 1;
    Input_DispatchActiveControl();
    if (*gear != 1)
        return 42;
    g_nativeKeyboardHeld[24] = 0;
    Input_DispatchActiveControl();
    if (player[10])
        return 43;
    g_nativeKeyboardHeld[25] = 1;
    Input_DispatchActiveControl();
    if (*gear != 0 || player[10] != 25)
        return 44;

    /* Stop the actual control sink just after its four cache stores. */
    page = VirtualAlloc(NULL, 0x6000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!page || !VirtualProtect(page, 0x1000, PAGE_NOACCESS, &protection))
        return 45;
    car = page + 0xd00;
    blocked = (DWORD)(car + 0x27c);
    g_pGameRacerStates = car;
    player[2] = 0;
    g_pTrackRoadSequence = road;
    *(int32_t *)(car + 0x364) = -1;
    road[5] = 2.0;
    g_nativeKeyboardHeld[20] = g_nativeKeyboardHeld[22] = g_nativeKeyboardHeld[26] = 1;
    __try {
        Input_DispatchActiveControl();
        return 46;
    } __except (missing_gear(GetExceptionInformation())) {
        if (controls[0] != 100 || controls[1] || controls[2] != -100 || controls[3] != 2)
            return 47;
        if (player[9] != 20 || *(int32_t *)(car + 0x9a4) != 50 ||
            *(double *)(car + 0x9a8) != 2.0 - 1.5707963267949)
            return 48;
    }
    VirtualFree(page, 0, MEM_RELEASE);
    return 0;
}
