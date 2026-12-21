#ifndef MAIN_H
#define MAIN_H
#include "race_network_state.h"
#include "game_saved_settings.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mem.h"
#include "lisa3d.h"
#include "geputget.h"
#include "scenery_particle.h"

/* Verified Windows Game State Dispatcher (IGN_WIN.EXE @ 0x004172B0) */
int32_t Game_StateDispatcher(void);

/* Windows game-state dispatcher globals and child prototypes */
extern volatile int32_t g_raceActiveFlag;            /* VA 0x0054F9C8 */
extern volatile int32_t g_raceExitRequested;            /* VA 0x00527F70 */
extern volatile int32_t g_racePausePending;            /* VA 0x005285C8 */
extern volatile int32_t g_raceLoadCompleted;            /* VA 0x004949B8 */
extern volatile double g_raceDeltaTime;        /* VA 0x00563D80 */
extern volatile int32_t g_raceExitFlag;        /* VA 0x00563D88 */
extern volatile int32_t g_raceCountdownSkipFlag;            /* VA 0x005532C8 */
extern volatile int32_t g_raceCountdownClearedFlag;            /* VA 0x00553070 */
extern volatile int32_t g_raceActiveRacerCount;            /* VA 0x00553280 */
extern uint8_t * volatile g_pCarNameHandles;   /* VA 0x00553788 */
extern volatile int32_t g_raceAudioMixEnabled;            /* VA 0x005DAFF8 */
extern volatile int32_t g_ghostDisabledFlag;            /* VA 0x005530B8 */
extern volatile double g_subTickAccumulator;   /* VA 0x0054F9A0 */
extern volatile double g_cameraTickAccumulator; /* VA 0x00563BD0 */
extern volatile double g_cameraTickTimeElapsed; /* VA 0x00563D48 */
extern volatile int32_t g_cdCheckLastTime;            /* VA 0x004949A0 */
extern volatile int32_t g_raceConfirmDialogActive;            /* VA 0x005532B0 */

void Game_ProcessCDPrompt(void);
void Race_LoadStage3(void);
void Race_LoadStage2(void);
void Race_LoadStage1(void);
void Race_UpdateCountdown(void);
void Menu_SendRaceState(int32_t *p_multiplayer_mode, uint8_t *p_racer_states, uint8_t *session);
void Menu_ReceiveRaceState(int32_t *p_multiplayer_mode, uint8_t *p_racer_states, uint8_t *session, double elapsed_time);
void Race_UpdateRacerMidpoint(int32_t racer_index);
void Race_StepPhysicsFrame(double delta_time);
void Race_ResetVehicleToRoad(void);
void Race_UpdateVehicleObjects(int32_t racer_index);
int32_t Lisa_RemoveObjectFromCell(uint8_t *car_name_handle);
int32_t Log_Printf(const char *format, ...);
void Race_UpdateChaseCamera(void);
void Race_DispatchVehicleEffects(void);
void Audio_MixCallback(void);
void Race_UpdateWeatherBounds(void);
void Race_UpdateWrongWayWarning(int32_t racer_index, double delta_time);
void Race_UpdateGhostMotion(void);
void Race_PresentScreenThunk(void);
void Race_UpdateVehicleVisualEffects(void);
void Input_DispatchActiveControl(void);
void Race_UpdateVehicleTransitionParent(void);
void Race_SpawnPeriodicExhaustParticles(void);
void Race_UpdateSceneryParticles(void);
void PosAnim_UpdatePlayback(void);
void Race_RenderViewportFrame(double delta_time);
void Input_PollJoystickControls(void);
void Menu_WaitForLoadReady(int32_t *p_multiplayer_mode);
void Menu_WaitForStartReady(int32_t *p_multiplayer_mode);
void Race_ResetRacerTiming(void); /* Windows VA 0x0041F8F0 */
void Race_Teardown(void);
int Menu_Tick(void);
double Timer_GetDeltaTime(void);
void Input_ProcessRaceHotkeys(void);
int sprintf(char *buffer, const char *format, ...);

#endif /* MAIN_H */
