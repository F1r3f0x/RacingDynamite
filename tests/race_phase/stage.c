#include <windows.h>
#include "platform.h"
#include "race.h"
#include "track_spline_load.h"

extern uint8_t * volatile g_raceTrackPositions;
extern volatile int32_t g_raceExitRequested, g_racePausePending;
static uint32_t placements[1] = {2};
static uint32_t animation[] = {
    0xffffffffu, 1, 2, 0,
    80, 40, 10, 3600, 7201, 0xffffffffu,
    310, 27, 99, 200, 180, 3599
};

/* Stop at the spline loader's first racer position read. No race resources
 * are installed in this console fixture. */
static int missing_racer(EXCEPTION_POINTERS *info)
{
    EXCEPTION_RECORD *fault = info->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        fault->NumberParameters >= 2 && !fault->ExceptionInformation[0] &&
        !fault->ExceptionInformation[1])
        return EXCEPTION_EXECUTE_HANDLER;
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void)
{
    static const short order[] = {1, 2, 3, 6, 4, 0, 5};
    int i;
    for (i = 0; i < 7; ++i)
        g_trackSplineOrder[i] = -1;
    g_pActivePLC = placements;
    g_raceTrackPositions = (uint8_t *)animation;
    g_NumRacers = 0;
    g_pGameRacerStates = NULL;
    g_gameMainState = g_gameMenuState = g_gameMenuSelected = 0;
    g_raceExitRequested = g_racePausePending = 42;
    g_gameRaceLoadStage = 3;
    __try {
        Game_StateDispatcher();
        return 40;
    } __except (missing_racer(GetExceptionInformation())) {
        if (g_raceExitRequested || g_racePausePending != 42 || g_gameRaceLoadStage != 3)
            return 42;
        for (i = 0; i < 7; ++i)
            if (g_trackSplineOrder[i] != order[i])
                return 43;
        if (animation[4] != (uint32_t)-230 || animation[5] != 13 || animation[6] != (uint32_t)-89 ||
            animation[10] != 230 || animation[11] != (uint32_t)-13 || animation[12] != 89)
            return 41;
    }
    return 0;
}
