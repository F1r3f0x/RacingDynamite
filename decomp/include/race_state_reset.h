#ifndef IGNITION_RACE_STATE_RESET_H
#define IGNITION_RACE_STATE_RESET_H
#include <stdint.h>
void Race_ResetState(void);
extern volatile uint32_t g_resetShake527F40[2]; /* VA 0x00527F40; observed 8-byte view. */
extern volatile uint32_t g_resetTrack619310; /* VA 0x00619310; observed 4-byte view. */
extern volatile uint32_t g_resetBeep563C38; /* VA 0x00563C38; observed 4-byte view. */
extern volatile uint32_t g_resetWord5285D0; /* VA 0x005285D0; observed 4-byte view. */
extern volatile uint32_t g_resetWords54F948[2]; /* VA 0x0054F948; observed 8-byte view. */
extern volatile uint32_t g_resetWord5DB03C; /* VA 0x005DB03C; observed 4-byte view. */
extern volatile uint32_t g_resetHudPhase552F68[2]; /* VA 0x00552F68; observed 8-byte view. */
extern volatile uint32_t g_resetWord563CE0; /* VA 0x00563CE0; observed 4-byte view. */
extern volatile uint32_t g_resetWord5531B8; /* VA 0x005531B8; observed 4-byte view. */
extern volatile uint32_t g_resetWord54F988; /* VA 0x0054F988; observed 4-byte view. */
extern volatile uint32_t g_resetWord525E2C; /* VA 0x00525E2C; observed 4-byte view. */
extern volatile uint32_t g_resetFinish5531C0[2]; /* VA 0x005531C0; observed 8-byte view. */
extern volatile uint32_t g_resetWord563C64; /* VA 0x00563C64; observed 4-byte view. */
extern volatile uint32_t g_resetMusicVolume552F4C; /* VA 0x00552F4C; observed 4-byte view. */
extern volatile uint32_t g_resetWord54F978; /* VA 0x0054F978; observed 4-byte view. */
extern volatile uint32_t g_resetSavedPositions563D00[8]; /* VA 0x00563D00; observed 32-byte view. */
extern volatile uint32_t g_resetPlayerWords553010[8]; /* VA 0x00553010; observed 32-byte view. */
extern volatile uint32_t g_resetWord563D44; /* VA 0x00563D44; observed 4-byte view. */
extern uint32_t g_resetEliminationCount527F24; /* VA 0x00527F24; observed 4-byte view. */
extern volatile uint32_t g_resetRacePosition54F9D0; /* VA 0x0054F9D0; observed 4-byte view. */
extern volatile uint32_t g_resetTurbo5DB038; /* VA 0x005DB038; observed 4-byte view. */
extern volatile uint32_t g_resetHudTimers6192A0[20]; /* VA 0x006192A0; observed 80-byte view. */
#endif
