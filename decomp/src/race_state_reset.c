/* Original Windows race-state reset; source filename unknown. */
#include "race_state_reset.h"
#include "race.h"
#include "race_countdown.h"
#include "platform.h"
#include "joystick.h"
#include "mem.h"
#include <stddef.h>

extern volatile int32_t g_variable553280, g_variable553070, g_variable5530B8;
extern volatile int32_t g_variable5532C8;
extern volatile double g_subTickAccumulator54F9A0;
extern volatile double g_cameraTickAccumulator563BD0;
extern volatile double g_cameraTickTimeElapsed563D48;
extern int32_t g_CurrentTrackIndex, g_NumRacers;

/* Native DWORD stores retain the original interleaved double publications. */
typedef char Reset_Dword[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Reset_Double[(sizeof(double) == 8) ? 1 : -1];
typedef char Reset_JoystickStride[(sizeof(JoystickDeviceState) == 68) ? 1 : -1];
typedef char Reset_JoystickEnable[(offsetof(JoystickDeviceState, enabled) == 4) ? 1 : -1];

extern volatile uint32_t g_resetShake527F40[2]; /* VA 0x00527F40. */
extern volatile uint32_t g_resetTrack619310; /* VA 0x00619310. */
extern volatile uint32_t g_resetBeep563C38; /* VA 0x00563C38. */
extern volatile uint32_t g_resetWord5285D0; /* VA 0x005285D0. */
extern volatile uint32_t g_resetWords54F948[2]; /* VA 0x0054F948. */
extern volatile uint32_t g_resetWord5DB03C; /* VA 0x005DB03C. */
extern volatile uint32_t g_resetHudPhase552F68[2]; /* VA 0x00552F68. */
extern volatile uint32_t g_resetWord563CE0; /* VA 0x00563CE0. */
extern volatile uint32_t g_resetWord5531B8; /* VA 0x005531B8. */
extern volatile uint32_t g_resetWord54F988; /* VA 0x0054F988. */
extern volatile uint32_t g_resetWord525E2C; /* VA 0x00525E2C. */
extern volatile uint32_t g_resetFinish5531C0[2]; /* VA 0x005531C0. */
extern volatile uint32_t g_resetWord563C64; /* VA 0x00563C64. */
extern volatile uint32_t g_resetMusicVolume552F4C; /* VA 0x00552F4C. */
extern volatile uint32_t g_resetWord54F978; /* VA 0x0054F978. */
extern volatile uint32_t g_resetSavedPositions563D00[8]; /* VA 0x00563D00. */
extern volatile uint32_t g_resetPlayerWords553010[8]; /* VA 0x00553010. */
extern volatile uint32_t g_resetWord563D44; /* VA 0x00563D44. */
extern uint32_t g_resetEliminationCount527F24; /* VA 0x00527F24. */
extern volatile uint32_t g_resetRacePosition54F9D0; /* VA 0x0054F9D0. */
extern volatile uint32_t g_resetTurbo5DB038; /* VA 0x005DB038. */
extern volatile uint32_t g_resetHudTimers6192A0[20]; /* VA 0x006192A0. */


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

    g_variable553280 = 0;
    g_variable553070 = 0;
    g_PlayerCarChoice = 0;
    g_raceTrialLimitFlag563C60 = 0;
    RESET_HALF(g_RaceTimer, 0) = 0;
    g_resetShake527F40[0] = 0xffffffffu;
    g_resetShake527F40[1] = 0xffffffffu;

    track = *(volatile int32_t *)&g_CurrentTrackIndex;
    RESET_HALF(g_raceOrderingElapsedTime5285D8, 0) = 0;
    RESET_HALF(g_raceOrderingElapsedTime5285D8, 1) = 0;
    g_resetTrack619310 = track;
    g_resetBeep563C38 = 0;
    g_resetWord5285D0 = 0;
    g_resetWords54F948[0] = 0;
    RESET_HALF(g_subTickAccumulator54F9A0, 0) = 0;
    g_resetWords54F948[1] = 0;
    RESET_HALF(g_subTickAccumulator54F9A0, 1) = 0;
    g_resetWord5DB03C = 0;
    *(volatile int32_t *)&g_leaderVehicle4949A4 = 0;
    g_raceOrderingResetState5530E0 = 0;
    g_racePaused = 0;
    g_pauseMenuSelection = 0;
    g_SplitScreenMode = 0;
    g_resetHudPhase552F68[0] = 0;
    g_gameNetworkEventCode = 0;
    g_resetHudPhase552F68[1] = 0;
    g_resetWord563CE0 = 0;
    g_resetWord5531B8 = 0;
    g_resetWord54F988 = 0;
    g_TimeTrialActive = 0;
    g_IsAttractDemoMode = 0;
    g_resetWord525E2C = 0;
    g_ConfirmationPromptType = 0;
    g_resetFinish5531C0[0] = 0;
    g_resetFinish5531C0[1] = 0;
    RESET_HALF(g_cameraTickAccumulator563BD0, 0) = 0;
    RESET_HALF(g_cameraTickTimeElapsed563D48, 0) = 0;
    RESET_HALF(g_cameraTickAccumulator563BD0, 1) = 0;
    RESET_HALF(g_cameraTickTimeElapsed563D48, 1) = 0;
    g_variable5532C8 = 0;
    g_resetWord563C64 = 0xffffffffu;
    g_resetMusicVolume552F4C = 100;
    RESET_HALF(g_RaceTimer, 1) = 0xbff00000u;
    g_resetWord54F978 = 1;

    if (g_gameMode527F6C == 0 && g_gameSavedSettings.unknown_4bf673 == 0) {
        /* The game uses the full count even beyond the eight known slots. */
        volatile uint32_t *position = g_resetSavedPositions563D00;
        int32_t count = RESET_RACER_COUNT;
        for (i = 0; i < count; ++i)
            position[i] = 0;
    }
    for (i = 0; i < 8; ++i)
        g_gamePlayerQuitFlags[i] = 0;
    for (i = 0; i < 8; ++i)
        g_resetPlayerWords553010[i] = 0;

    racers = RESET_RACER_COUNT;
    mode = g_gameMode527F6C;
    g_resetWord563D44 = 0;
    *(volatile uint32_t *)&g_resetEliminationCount527F24 = racers;
    if (mode == 2) {
        pool = g_variable55307C;
        g_variable5530B8 = 0;
        g_raceOrderingTrackIndex552F54 = 0;
        g_pRaceOrderingTrackRecords563D7C = (uint8_t *)Mem_Calloc(pool, RECORD_BYTES);
        charge = (uint32_t)RACE_LIVE_ALLOCATION_BYTES;
        records = g_pRaceOrderingTrackRecords563D7C;
        RACE_LIVE_ALLOCATION_BYTES = (int32_t)(charge + RECORD_BYTES);
        if (!records)
            Mem_FatalOutOfMemory();
    }

    if (g_gameMode527F6C == 3) {
        g_resetTurbo5DB038 = 0;
        g_resetRacePosition54F9D0 = (uint32_t)RESET_RACER_COUNT - 1u;
    } else {
        g_resetRacePosition54F9D0 = 0;
        g_resetTurbo5DB038 = 0;
    }
    for (i = 0; i < 10; ++i) {
        g_resetHudTimers6192A0[i] = 100;
        g_resetHudTimers6192A0[i + 10] = 100;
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
