#ifndef IGNITION_PLATFORM_H
#define IGNITION_PLATFORM_H

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "file.h"
#include "log.h"
#include "resources.h"
#include "joystick.h"
#include "race.h"

extern HINSTANCE volatile g_nativeWindowInstance; /* VA 0x004C5398 */
extern HWND volatile g_nativeWindow; /* VA 0x004C539C */
extern char g_nativeWindowClassName[]; /* VA 0x00493740 */
extern char g_nativeWindowTitle[]; /* VA 0x00493778 */
extern HCURSOR volatile g_nativeCursor; /* VA 0x004C5360 */
extern RECT volatile g_nativeWindowRect; /* VA 0x004C5350 */
extern int32_t g_nativeIsAppActive; /* VA 0x004C5384 */
extern volatile int32_t g_nativeInitialized; /* VA 0x004C5390 */
extern volatile int32_t g_nativeIsChangingDisplayMode; /* VA 0x0049372C */
extern volatile LARGE_INTEGER g_nativePerfFrequency; /* VA 0x004C5348 */
extern volatile int32_t g_nativePerfFrequencyAvailable; /* VA 0x00493720 */
extern LARGE_INTEGER g_nativeStartCounter; /* VA 0x004C5368 */
extern LARGE_INTEGER g_nativeCurrentCounter; /* VA 0x004C5378 */
extern volatile uint32_t g_nativeAccumulatedActiveTime; /* VA 0x004937AC */
extern uint32_t g_nativeLastActiveTime; /* VA 0x004937B8 */
extern const GUID g_nativeApplicationGuid; /* VA 0x00479558 */
extern const GUID * volatile g_nativeApplicationGuidPtr; /* VA 0x004C53A0 */
extern volatile int32_t g_nativeStage; /* VA 0x00493734 */
extern int32_t g_nativeInitGuard; /* VA 0x004937B0 */
extern volatile int32_t g_nativeShutdownGuard; /* VA 0x004937B4 */
extern volatile uint32_t g_nativeLastFrameTime; /* VA 0x0049373C */
extern volatile double g_timerFrameDeltaAccumulator; /* VA 0x00603AD0 */
extern volatile int32_t g_timerFrameRateEstimate; /* VA 0x00494984 */
extern volatile int32_t g_frameRateEstimateSum; /* VA 0x00494988 */
extern volatile int32_t g_frameRateSampleCount; /* VA 0x0049498C */

extern volatile int32_t g_gameMainState; /* VA 0x00639394 */
extern volatile int32_t g_gameMenuState; /* VA 0x00563C3C */
extern volatile int32_t g_gameMenuSelected; /* VA 0x00563D9C */
extern volatile int32_t g_gameRaceLoadStage; /* VA 0x00553290 */
extern volatile int32_t g_gameInRace; /* VA 0x00525E5C */
extern volatile int32_t g_gameFlag563BF4; /* VA 0x00563BF4 */
extern volatile int32_t g_gameGraphicsInitErrorFlag; /* VA 0x0054F970 */
extern volatile int32_t g_cdAudioMediaPresent; /* VA 0x0050EF4C */
/* Original InitState reads the first four CD length words at50f2cc. */
extern int32_t g_cdTrackLengths[150];
typedef volatile int32_t GameCdLengthStateView[4];
#define g_gameConfigValues (*(GameCdLengthStateView *)(void *)g_cdTrackLengths)
extern volatile int32_t g_CameraShakeActive; /* VA 0x004949E0 */
extern volatile int32_t g_gameStateFlag5530DC; /* VA 0x005530DC */
extern volatile int32_t g_gameSysGfxHandles[4]; /* VA 0x0054F960 */
extern volatile int32_t g_gameMouseCursorHandle; /* VA 0x00552D84 */
extern volatile int32_t g_gameMainPoolId; /* VA 0x005530E8 */

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd);
int32_t Game_ProcessFrame(void);
LRESULT CALLBACK Game_WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
uint32_t Game_GetTime(void);
double Timer_GetDeltaTime(void); /* VA 0x00420C00 */
int32_t Game_InitSubsystems(void);
void Game_PostClose(void);
void Game_ShutdownSubsystems(void);
void Game_SetPalette(const void *palette_container);

/* Game lifecycle entry points and downstream dependencies */
int32_t Game_InitGame(void);
int32_t Game_StateDispatcher(void); /* VA 0x004172B0; game_state module. */
int32_t Game_ShutdownGame(void);
int32_t Game_InitResources(void);
void Game_ProcessCDPrompt(void); /* VA 0x004182D0 */
int32_t Game_InitState(void);
int32_t Game_SetDisplayResolution(void);
void Game_SetDisplayLowRes(void); /* VA 0x00418610 */
void Game_InitViewGradientTable(void);
int32_t Game_CleanupResources(void);

extern volatile int32_t g_gameResolutionMode; /* VA 0x00552FC0 */
extern uint8_t *g_gameViewGradientTable; /* VA 0x00553080 */
extern uint8_t g_gameColorLookupBuffer[131072]; /* VA 0x00619330 */
extern uint8_t * volatile g_pGameColorLookup; /* VA 0x00525E64 */
extern uint8_t g_gamePaletteBuffer553470[768]; /* VA 0x00553470 */
extern int32_t g_gameWidth553000; /* VA 0x00553000 */
extern int32_t g_gameHeight563C10; /* VA 0x00563C10 */
extern uint8_t g_gameSurfaceBuffer563DB0[480000]; /* VA 0x00563DB0 */
extern int32_t g_sysGfxSpriteTableData[4]; /* VA 0x00497BB8 */
extern const int32_t * volatile g_pSysGfxSpriteTable; /* VA 0x00563C58 */
extern double g_gameVersionNumber; /* VA 0x00494978 */
extern volatile uint32_t g_gameStateArray54F920[10]; /* VA 0x0054F920 */
extern volatile int32_t g_gameNetworkEventCode; /* VA 0x0054F97C */
extern volatile int32_t g_gameHostQuitFlag; /* VA 0x005532AC */
extern volatile int32_t g_gameHostRestartFlag; /* VA 0x00563CE4 */
extern volatile int32_t g_gameQuittingPlayerIndex; /* VA 0x0054F9A8 */
extern volatile int32_t g_gamePlayerQuitFlags[8]; /* VA 0x006036F0 */
extern uint8_t * volatile g_pGamePlayers; /* VA 0x00552FFC */
extern uint8_t * volatile g_pGameRacerStates; /* VA 0x005DAFFC */
extern char g_networkEventMessages[6][3][50]; /* VA 0x00495BE8 */

/* Audio subsystem entry points called by Game_InitState */
int32_t Audio_CheckCDMediaPresent(void);
int32_t Audio_InitCDTracks(void);

/* Subsystem routines called by Game_InitResources */
int32_t Audio_OpenCD(void);
int32_t Audio_SetCDAudioEnabled(int32_t mode);
void Menu_InitBackground(void);
int32_t Log_Init(void);

/* Subsystem cleanup routines called by Game_CleanupResources */
int32_t Audio_StopCD(void);
int32_t Audio_CloseCD(void);
void Menu_FreeBackground(void);
int32_t Log_Printf(const char *format, ...);
int32_t Log_Shutdown(void);

/* Network host and race notification routines */
int32_t Race_AddNotification(const char *text, int32_t duration_ticks, int32_t y_offset, int32_t target_player);
void Game_ProcessNetworkHostEvents(void);

#endif /* IGNITION_PLATFORM_H */
