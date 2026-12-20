#ifndef IGNITION_RACE_STATE_RESET_H
#define IGNITION_RACE_STATE_RESET_H
#include <stdint.h>
void Race_ResetState(void);
extern volatile uint32_t g_resetShake[2]; /* VA 0x00527F40; observed 8-byte view. */
extern volatile uint32_t g_resetTrack; /* VA 0x00619310; observed 4-byte view. */
extern volatile uint32_t g_resetBeep; /* VA 0x00563C38; observed 4-byte view. */
extern volatile uint32_t g_raceEventPendingFlag; /* VA 0x005285D0; observed 4-byte view. */
extern volatile uint32_t g_physicsStepAccumulator[2]; /* VA 0x0054F948; observed 8-byte view. */
extern volatile uint32_t g_raceResetStateWord; /* VA 0x005DB03C; observed 4-byte view. */
extern volatile uint32_t g_resetHudPhase[2]; /* VA 0x00552F68; observed 8-byte view. */
extern volatile uint32_t g_resultsTransitionStarted; /* VA 0x00563CE0; observed 4-byte view. */
extern volatile uint32_t g_physicsStepToggle; /* VA 0x005531B8; observed 4-byte view. */
extern volatile uint32_t g_resultsCreditSpendDelay; /* VA 0x0054F988; observed 4-byte view. */
extern volatile uint32_t g_viewportWavePhase; /* VA 0x00525E2C; observed 4-byte view. */
extern volatile uint32_t g_resetFinish[2]; /* VA 0x005531C0; observed 8-byte view. */
extern volatile uint32_t g_raceResetSentinel; /* VA 0x00563C64; observed 4-byte view. */
extern volatile uint32_t g_resetMusicVolume; /* VA 0x00552F4C; observed 4-byte view. */
extern volatile uint32_t g_resultsCarPreviewToggle; /* VA 0x0054F978; observed 4-byte view. */
extern volatile uint32_t g_resetSavedPositions[8]; /* VA 0x00563D00; observed 32-byte view. */
extern volatile uint32_t g_resetPlayerWords[8]; /* VA 0x00553010; observed 32-byte view. */
extern volatile uint32_t g_physicsStepRacerCursor; /* VA 0x00563D44; observed 4-byte view. */
extern uint32_t g_resetEliminationCount; /* VA 0x00527F24; observed 4-byte view. */
extern volatile uint32_t g_resetRacePosition; /* VA 0x0054F9D0; observed 4-byte view. */
extern volatile uint32_t g_resetTurbo; /* VA 0x005DB038; observed 4-byte view. */
extern volatile uint32_t g_resetHudTimers[20]; /* VA 0x006192A0; observed 80-byte view. */
#endif
