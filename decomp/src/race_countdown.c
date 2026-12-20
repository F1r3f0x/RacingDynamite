/* Original Windows countdown/finish update; source filename unknown. */
#include "race_countdown.h"
#include "race.h"
#include "platform.h"

extern volatile int32_t g_variable5532C8; /* VA 0x005532C8, game state. */
extern volatile double g_raceDeltaTime563D80; /* VA 0x00563D80, game state. */

extern volatile int32_t g_raceTrialLimitFlag563C60;
const volatile double g_countdownIdle4799F8 = -1.0;
const volatile double g_countdownScale479A00 = 0.036;
const volatile double g_countdownStart479A08 = 200.0;
const volatile double g_countdownSkip479A10 = 5555.555555555556;
const volatile double g_countdownFinish479A18 = 120.0;
typedef char Countdown_DwordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Countdown_DoubleSize[(sizeof(double) == 8) ? 1 : -1];

/* @original Race_UpdateCountdown (IGN_WIN.EXE @ 0x00420D10, original source unknown) */
void Race_UpdateCountdown(void)
{
    double scaled, finish_timer, now;
    int32_t count;
    uint8_t *racers;

    if (g_RaceTimer_P2 > g_countdownIdle4799F8) {
        scaled = (double)(int32_t)(g_nativeLastFrameTime -
            *(const uint32_t *)&g_racePauseElapsedMilliseconds) * g_countdownScale479A00;
        g_RaceTimer_P2 = scaled;
        if (scaled >= g_countdownStart479A08 || g_variable5532C8 == 1) {
            volatile int32_t *first_racer_start_field;

            /* Unordered comparisons take the forced-start calculation too. */
            if (!(g_RaceTimer_P2 >= g_countdownStart479A08)) {
                now = (double)*(const int32_t *)&g_nativeLastFrameTime;
                g_racePauseElapsedMilliseconds = (int32_t)(-(g_countdownSkip479A10 - now));
                goto start_countdown;
            }
            (void)Timer_GetDeltaTime();
            Race_ResetRacerTiming();
        start_countdown:
            g_RaceTimer_P2 = -1.0;
            first_racer_start_field = (volatile int32_t *)(g_pGameRacerStates + 0x4844);
            g_variable5532C8 = 2;
            *first_racer_start_field = 10;
        }
    }
    *(volatile uint32_t *)&g_raceOrderingResetState5530E0 += 1u;
    Race_UpdateLapTimes();
    if (g_IsSplitScreen == 1) {
        racers = g_pGameRacerStates;
        if (*(volatile int32_t *)(racers + 0x528) == 1 &&
            *(volatile int32_t *)(racers + 0x4d74) == 1 &&
            g_SplitScreenMode == 0) {
            finish_timer = g_RaceTimer;
            if (finish_timer >= g_countdownFinish479A18) {
                g_SplitScreenMode = 1;
                (void)Race_ConfigureScreenResolution();
            }
        }
    }
    if (g_TimeTrialActive > 0) {
        count = (int32_t)((double)*(const int32_t *)&g_TimeTrialActive + g_raceDeltaTime563D80);
        g_TimeTrialActive = count;
        if (count > 20) g_raceTrialLimitFlag563C60 = 1;
    }
}
