/* Original Windows race-state reset; source filename unknown. */
#include "race_state_reset.h"
#include "race.h"
#include "race_countdown.h"
#include "platform.h"
#include "joystick.h"
#include "mem.h"
#include <stddef.h>

extern volatile int32_t g_raceActiveRacerCount, g_raceCountdownClearedFlag, g_ghostDisabledFlag;
extern volatile int32_t g_raceCountdownSkipFlag;
extern volatile double g_subTickAccumulator;
extern volatile double g_cameraTickAccumulator;
extern volatile double g_cameraTickTimeElapsed;
extern int32_t g_CurrentTrackIndex, g_NumRacers;

/* Native DWORD stores retain the original interleaved double publications. */
typedef char Reset_Dword[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Reset_Double[(sizeof(double) == 8) ? 1 : -1];
typedef char Reset_JoystickStride[(sizeof(JoystickDeviceState) == 68) ? 1 : -1];
typedef char Reset_JoystickEnable[(offsetof(JoystickDeviceState, enabled) == 4) ? 1 : -1];

extern volatile uint32_t g_resetShake[2]; /* VA 0x00527F40. */
extern volatile uint32_t g_resetTrack; /* VA 0x00619310. */
extern volatile uint32_t g_resetBeep; /* VA 0x00563C38. */
extern volatile uint32_t g_raceEventPendingFlag; /* VA 0x005285D0. */
extern volatile uint32_t g_physicsStepAccumulator[2]; /* VA 0x0054F948. */
extern volatile uint32_t g_raceResetStateWord; /* VA 0x005DB03C. */
extern volatile uint32_t g_resetHudPhase[2]; /* VA 0x00552F68. */
extern volatile uint32_t g_resultsTransitionStarted; /* VA 0x00563CE0. */
extern volatile uint32_t g_physicsStepToggle; /* VA 0x005531B8. */
extern volatile uint32_t g_resultsCreditSpendDelay; /* VA 0x0054F988. */
extern volatile uint32_t g_viewportWavePhase; /* VA 0x00525E2C. */
extern volatile uint32_t g_resetFinish[2]; /* VA 0x005531C0. */
extern volatile uint32_t g_raceResetSentinel; /* VA 0x00563C64. */
extern volatile uint32_t g_resetMusicVolume; /* VA 0x00552F4C. */
extern volatile uint32_t g_resultsCarPreviewToggle; /* VA 0x0054F978. */
extern volatile uint32_t g_resetSavedPositions[8]; /* VA 0x00563D00. */
extern volatile uint32_t g_resetPlayerWords[8]; /* VA 0x00553010. */
extern volatile uint32_t g_physicsStepRacerCursor; /* VA 0x00563D44. */
extern uint32_t g_resetEliminationCount; /* VA 0x00527F24. */
extern volatile uint32_t g_resetRacePosition; /* VA 0x0054F9D0. */
extern volatile uint32_t g_resetTurbo; /* VA 0x005DB038. */
extern volatile uint32_t g_resetHudTimers[20]; /* VA 0x006192A0. */


/* Several shared doubles are cleared one word at a time, interleaved
 * with other state. The race timer becomes -1.0 only at the last store. */
#define RESET_HALF(field, index) (((volatile uint32_t *)&(field))[index])
#define RESET_RACER_COUNT (*(volatile int32_t *)&g_NumRacers)

/* @original Race_ResetState (IGN_WIN.EXE @ 0x0041FE60) */
void Race_ResetState(void)
{
    enum { RECORD_BYTES = 0x49d40 };
    volatile int32_t track, racers, mode, pool;
    int32_t device, second_enabled;
    volatile uint32_t charge;
    uint8_t *volatile records;
    int i;

    g_raceActiveRacerCount = 0;
    g_raceCountdownClearedFlag = 0;
    g_PlayerCarChoice = 0;
    g_raceTrialLimitFlag = 0;
    RESET_HALF(g_RaceTimer, 0) = 0;
    g_resetShake[0] = 0xffffffffu;
    g_resetShake[1] = 0xffffffffu;

    track = *(volatile int32_t *)&g_CurrentTrackIndex;
    RESET_HALF(g_raceOrderingElapsedTime, 0) = 0;
    RESET_HALF(g_raceOrderingElapsedTime, 1) = 0;
    g_resetTrack = track;
    g_resetBeep = 0;
    g_raceEventPendingFlag = 0;
    g_physicsStepAccumulator[0] = 0;
    RESET_HALF(g_subTickAccumulator, 0) = 0;
    g_physicsStepAccumulator[1] = 0;
    RESET_HALF(g_subTickAccumulator, 1) = 0;
    g_raceResetStateWord = 0;
    *(volatile int32_t *)&g_leaderVehicle = 0;
    g_raceOrderingResetState = 0;
    g_racePaused = 0;
    g_pauseMenuSelection = 0;
    g_SplitScreenMode = 0;
    g_resetHudPhase[0] = 0;
    g_gameNetworkEventCode = 0;
    g_resetHudPhase[1] = 0;
    g_resultsTransitionStarted = 0;
    g_physicsStepToggle = 0;
    g_resultsCreditSpendDelay = 0;
    g_TimeTrialActive = 0;
    g_IsAttractDemoMode = 0;
    g_viewportWavePhase = 0;
    g_ConfirmationPromptType = 0;
    g_resetFinish[0] = 0;
    g_resetFinish[1] = 0;
    RESET_HALF(g_cameraTickAccumulator, 0) = 0;
    RESET_HALF(g_cameraTickTimeElapsed, 0) = 0;
    RESET_HALF(g_cameraTickAccumulator, 1) = 0;
    RESET_HALF(g_cameraTickTimeElapsed, 1) = 0;
    g_raceCountdownSkipFlag = 0;
    g_raceResetSentinel = 0xffffffffu;
    g_resetMusicVolume = 100;
    RESET_HALF(g_RaceTimer, 1) = 0xbff00000u;
    g_resultsCarPreviewToggle = 1;

    if (g_gameMode == 0 && g_gameSavedSettings.unknown_4bf673 == 0) {
        /* The game uses the full count even beyond the eight known slots. */
        volatile uint32_t *position = g_resetSavedPositions;
        int32_t count = RESET_RACER_COUNT;
        for (i = 0; i < count; ++i)
            position[i] = 0;
    }
    for (i = 0; i < 8; ++i)
        g_gamePlayerQuitFlags[i] = 0;
    for (i = 0; i < 8; ++i)
        g_resetPlayerWords[i] = 0;

    racers = RESET_RACER_COUNT;
    mode = g_gameMode;
    g_physicsStepRacerCursor = 0;
    *(volatile uint32_t *)&g_resetEliminationCount = racers;
    if (mode == 2) {
        pool = g_raceMemoryPool;
        g_ghostDisabledFlag = 0;
        g_raceOrderingTrackIndex = 0;
        g_pRaceOrderingTrackRecords = (uint8_t *)Mem_Calloc(pool, RECORD_BYTES);
        charge = (uint32_t)RACE_LIVE_ALLOCATION_BYTES;
        records = g_pRaceOrderingTrackRecords;
        RACE_LIVE_ALLOCATION_BYTES = (int32_t)(charge + RECORD_BYTES);
        if (!records)
            Mem_FatalOutOfMemory();
    }

    if (g_gameMode == 3) {
        g_resetTurbo = 0;
        g_resetRacePosition = (uint32_t)RESET_RACER_COUNT - 1u;
    } else {
        g_resetRacePosition = 0;
        g_resetTurbo = 0;
    }
    for (i = 0; i < 10; ++i) {
        g_resetHudTimers[i] = 100;
        g_resetHudTimers[i + 10] = 100;
    }

    second_enabled = 0;
    device = *(volatile int32_t *)(g_pGamePlayers + 8);
    if (device == 1 || device == 3) {
        device = *(volatile int32_t *)(g_pGamePlayers + 76 + 8);
        second_enabled = (device == 1 || device == 3);
    }
    g_joystickDevices[0].enabled = 1;
    g_joystickDevices[1].enabled = second_enabled;
}

#undef RESET_HALF
#undef RESET_RACER_COUNT
