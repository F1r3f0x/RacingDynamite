/* Windows game state dispatcher; original translation unit unknown. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "main.h"
#include "race.h"
#include "log.h"

/* Authenticated readonly span at VA 0x004797D0. The eight zero bytes have
 * no evidenced type; member volatility retains the six separate native reads. */
typedef struct GameStateNumeric {
    double racer_limit;
    uint8_t opaque_zero[8];
    double timer_sentinel;
    double tick_scale;
    double waiting_y_fraction;
    double waiting_x_fraction;
} GameStateNumeric;
typedef char GameStateNumericLayout[(sizeof(double) == 8 && sizeof(GameStateNumeric) == 48 &&
    offsetof(GameStateNumeric, opaque_zero) == 8 && offsetof(GameStateNumeric, timer_sentinel) == 16 &&
    offsetof(GameStateNumeric, tick_scale) == 24 && offsetof(GameStateNumeric, waiting_y_fraction) == 32 &&
    offsetof(GameStateNumeric, waiting_x_fraction) == 40) ? 1 : -1];
const volatile GameStateNumeric g_stateDispatcherNumeric = {1800.0, {0}, -1.0, 0.036, 0.45, 0.5};

/* Shared Windows game state variables for Game_StateDispatcher */
extern volatile int32_t g_variable54F9C8;            /* VA 0x0054F9C8 */
extern volatile int32_t g_variable527F70;            /* VA 0x00527F70 */
extern volatile int32_t g_variable5285C8;            /* VA 0x005285C8 */
volatile int32_t g_variable4949B8 = 0;            /* VA 0x004949B8 */
extern volatile double g_raceDeltaTime563D80;      /* VA 0x00563D80 */
extern volatile int32_t g_raceExitFlag563D88;        /* VA 0x00563D88 */
extern volatile int32_t g_variable5532C8;            /* VA 0x005532C8 */
extern volatile int32_t g_variable553070;            /* VA 0x00553070 */
extern volatile int32_t g_variable553280;            /* VA 0x00553280 */
extern uint8_t * volatile g_pCarNameHandles553788;/* VA 0x00553788 */
extern volatile int32_t g_variable5DAFF8;            /* VA 0x005DAFF8 */
extern volatile int32_t g_variable5530B8;            /* VA 0x005530B8 */
extern volatile double g_subTickAccumulator54F9A0; /* VA 0x0054F9A0 */
extern volatile double g_cameraTickAccumulator563BD0; /* VA 0x00563BD0 */
extern volatile double g_cameraTickTimeElapsed563D48; /* VA 0x00563D48 */
volatile int32_t g_variable4949A0 = 0;            /* VA 0x004949A0 */

extern volatile int32_t g_gameMainState;             /* VA 0x00639394 */
extern volatile int32_t g_multiplayerMode;           /* VA 0x0050F9E4 */
extern volatile int32_t g_nativeStage;               /* VA 0x00493734 */
extern volatile int32_t g_gameMenuState;             /* VA 0x00563C3C */
extern volatile int32_t g_gameMenuSelected;          /* VA 0x00563D9C */
extern volatile int32_t g_gameRaceLoadStage;         /* VA 0x00553290 */
extern volatile int32_t g_ChampionshipCredits;       /* VA 0x00552F28 */
extern volatile int32_t g_gameInRace;                /* VA 0x00525E5C */
extern volatile int32_t g_gameFlag563BF4;            /* VA 0x00563BF4 */
extern volatile int32_t g_racePaused;                /* VA 0x00494990 */
extern volatile double g_raceOrderingElapsedTime5285D8; /* VA 0x005285D8 */
extern volatile int32_t g_gameHostQuitFlag;          /* VA 0x005532AC */
extern volatile int32_t g_gameHostRestartFlag;       /* VA 0x00563CE4 */
extern volatile int32_t g_gameNetworkEventCode;      /* VA 0x0054F97C */
extern uint8_t * volatile g_pGameRacerStates;        /* VA 0x005DAFFC */
extern int32_t g_NumRacers;                          /* VA 0x006192F0 */
extern uint8_t * volatile g_pGamePlayers;            /* VA 0x00552FFC */
extern uint8_t * volatile g_pVehicleCameraStates;    /* VA 0x00563D54 */
extern volatile int32_t g_ActiveVehicleIndex;            /* VA 0x005285C0 */
extern volatile int32_t g_IsSplitScreen;             /* VA 0x0055306C */
extern volatile int32_t g_gameMode527F6C;            /* VA 0x00527F6C */
extern volatile double g_RaceTimer_P2;               /* VA 0x00552E48 */
extern volatile int32_t g_raceOrderingModeFlag553068; /* VA 0x00553068 */
extern volatile int32_t g_TimeTrialActive;           /* VA 0x00563DA0 */
extern volatile int32_t g_IsAttractDemoMode;         /* VA 0x005DAFF0 */
extern volatile uint32_t g_nativeLastFrameTime;      /* VA 0x0049373C */
extern volatile int32_t g_racePauseElapsedMilliseconds; /* VA 0x00525E48 */
extern volatile double g_raceTime553090;             /* VA 0x00553090 */
extern volatile int32_t g_CurrentCdTrackNumber;      /* VA 0x00552E54 */
extern int32_t g_gameWidth553000;           /* VA 0x00553000 */
extern int32_t g_gameHeight563C10;          /* VA 0x00563C10 */
extern uint8_t g_gameSurfaceBuffer563DB0[64000];     /* VA 0x00563DB0 */
extern volatile int32_t g_cdAudioMediaPresent;       /* VA 0x0050EF4C */
extern volatile int32_t g_ConfirmationPromptType;    /* VA 0x00601674 */

int32_t Network_CloseSession(void);
int32_t Menu_InitMenuData(void);
int32_t Menu_Shutdown(void);
int Gfx_SurfaceRestoreDispatch(void);
void Input_PollNative(void);
void Game_ProcessNetworkHostEvents(void);
int32_t Audio_IsCDPlaying(void);
int32_t Audio_PlayCDTrack(int32_t track);
int Font_DrawText(const char *text, int font_id, int x, int y);
int32_t Audio_CheckCDMediaPresent(void);
int32_t Audio_InitCDTracks(void);
void Race_DrawConfirmDialog(void);
void Race_DrawPauseMenu(void);

/**
 * @original Game_StateDispatcher (IGN_WIN.EXE @ 0x004172B0, original source unknown)
 * @fidelity ADAPTED
 * @notes All original returns clear EAX. The frame-tick caller discards that value.
 */
int32_t Game_StateDispatcher(void) {
    /* The inactive-menu word and the waiting text share incoming ESP - 100.
     * An unsupported language leaves the previous contents visible to the font. */
    union {
        volatile int32_t selection;
        char message[100];
    } scratch;
    int32_t menu_code;

    if (g_gameMainState == 2) {
        Game_ProcessCDPrompt();
    }

    if (g_gameMainState == 1) {
        Network_CloseSession();
        g_multiplayerMode = 0;
        if (!Menu_InitMenuData()) {
            goto exit_game;
        }
        g_gameMainState = 0;
        g_gameMenuSelected = 0;
        g_gameMenuState = 1;
    }

    if (g_gameMenuState == 1) {
        menu_code = Menu_Tick();
        if (menu_code > 1) {
            g_gameMenuSelected = 1;
            g_gameMainState = 0;
            g_gameMenuState = 0;
        }
    } else {
        menu_code = scratch.selection;
    }

    if (g_gameMenuSelected == 1) {
        if (Menu_Shutdown()) {
            if (menu_code == 2) {
                g_gameRaceLoadStage = 1;
                g_ChampionshipCredits = 3;
                g_gameMainState = 0;
                g_gameMenuState = 0;
                g_gameMenuSelected = 0;
                g_variable54F9C8 = 0;
            } else if (menu_code == 3) {
                goto exit_game;
            }
        }
    }

    if (g_gameRaceLoadStage == 3) {
        g_variable527F70 = 0;
        Race_LoadStage3();
        g_variable5285C8 = 0;
        g_variable4949B8 = 1;
        g_gameRaceLoadStage = 0;
        g_gameInRace = 1;
        g_gameFlag563BF4 = 0;
    }
    if (g_gameRaceLoadStage == 2) {
        Race_LoadStage2();
        g_gameRaceLoadStage = 3;
        g_gameInRace = 0;
        g_gameFlag563BF4 = 0;
    }
    if (g_gameRaceLoadStage == 1) {
        Race_LoadStage1();
        g_gameRaceLoadStage = 2;
        g_gameInRace = 0;
        g_gameFlag563BF4 = 0;
    }

    if (g_gameInRace == 1) {
        double delta_time;
        int32_t cd_check_time;

        Gfx_SurfaceRestoreDispatch();
        delta_time = Timer_GetDeltaTime();
        Input_PollNative();

        if ((!g_racePaused || g_MultiplayerMode != 2) && delta_time >= 1.0 && g_raceActivePhase552F18 == 4) {
            double elapsed = g_raceOrderingElapsedTime5285D8;
            g_raceDeltaTime563D80 = delta_time;
            g_raceOrderingElapsedTime5285D8 = elapsed + delta_time;
            Race_UpdateCountdown();

            {
                int32_t quit_time = g_gameHostQuitFlag;
                if (quit_time > 0) {
                    if ((g_gameHostQuitFlag = (int32_t)((double)quit_time + g_raceDeltaTime563D80)) > 30) {
                        g_raceExitFlag563D88 = 1;
                        g_variable527F70 = 0;
                    }
                }
            }

            if (g_gameHostRestartFlag > 0) {
                if ((g_gameHostRestartFlag = (int32_t)((double)g_gameHostRestartFlag +
                                                       g_raceDeltaTime563D80)) > 30) {
                    g_raceExitFlag563D88 = 1;
                    g_variable527F70 = 1;
                }
            }

            if (g_MultiplayerMode != 2) {
                if (g_gameNetworkEventCode != 0) {
                    Game_ProcessNetworkHostEvents();
                }
                *(double *)(g_pGameRacerStates + 0x614) = g_raceOrderingElapsedTime5285D8;
                if (g_MultiplayerMode == 3) {
                    int32_t i;
                    uint32_t racer_offset = 0;
                    uint32_t player_offset = 0;
                    for (i = 0; i < g_NumRacers; i++, racer_offset += 0x484C, player_offset += 0x4C) {
                        if (*(int32_t *)(g_pGamePlayers + player_offset + 4) == 1) {
                            *(double *)(g_pGameRacerStates + racer_offset + 0x614) =
                                g_raceOrderingElapsedTime5285D8;
                        }
                    }
                }
                Menu_SendRaceState((int32_t *)&g_MultiplayerMode, g_pGameRacerStates, g_pVehicleCameraStates);
                Menu_ReceiveRaceState((int32_t *)&g_MultiplayerMode, g_pGameRacerStates, g_pVehicleCameraStates,
                             g_raceOrderingElapsedTime5285D8);
                if (g_gameNetworkEventCode != 0) {
                    Game_ProcessNetworkHostEvents();
                }
                {
                    int32_t remaining = g_NumRacers;
                    int32_t active_count = 0;
                    if (remaining > 0) {
                        uint8_t *finish_field = g_pGameRacerStates + 0x528;
                        do {
                            if (*(int32_t *)finish_field == 1) {
                                active_count++;
                            }
                            if (*(int32_t *)(finish_field + (0x4844 - 0x528)) == 10 && g_variable5532C8 == 0) {
                                g_variable5532C8 = 1;
                            }
                            finish_field += 0x484C;
                        } while (--remaining);
                    }
                    g_variable553070 = 0;
                    g_variable553280 = active_count;
                }
            }

            {
                int32_t i;
                for (i = 0; i < g_NumRacers; i++) {
                    Race_UpdateRacerMidpoint(i);
                }
            }

            Race_StepPhysicsFrame(g_raceDeltaTime563D80);

            if ((g_ActiveVehicleIndex = 0) < g_NumRacers) {
                do {
                    uint8_t *racer;
                    if (*(double *)(g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C + 8) >
                        g_stateDispatcherNumeric.racer_limit) {
                        Race_ResetVehicleToRoad();
                    }
                    racer = g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C;
                    if (*(int32_t *)(racer + 0x354) == 0 && *(int32_t *)(racer + 0x358) == 0) {
                        Race_UpdateVehicleObjects(g_ActiveVehicleIndex);
                    } else {
                        *(int32_t *)(racer + 0x118) = 0;
                        *(int32_t *)(racer + 0x11C) = 0;
                        if (*(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * 0x4C + 4) == 2) {
                            int32_t name_index = g_ActiveVehicleIndex;
                            if (name_index != 0) {
                                uint8_t *car_name_handle = g_pCarNameHandles553788 + name_index * 32;
                                if (*(int32_t *)(car_name_handle + 0x1C) == 1) {
                                    if (Lisa_RemoveObjectFromCell(car_name_handle)) {
                                        Log_Printf("FEL VID LI_HIDEOBJECT HANDLE CAR NAME\n");
                                    }
                                }
                            }
                        }
                    }
                    Race_UpdateChaseCamera();
                    Race_DispatchVehicleEffects();
                    if (g_variable5DAFF8 == 1) {
                        Audio_MixCallback();
                    }
                    {
                        int32_t screen_index = g_ActiveVehicleIndex;
                        if (screen_index == 0 || (screen_index == 1 && g_IsSplitScreen == 1)) {
                            Race_UpdateWeatherBounds();
                            Race_UpdateWrongWayWarning(g_ActiveVehicleIndex, delta_time);
                        }
                    }
                } while (++g_ActiveVehicleIndex < g_NumRacers);
            }

            if (g_gameMode527F6C == 2 && g_RaceTimer_P2 == g_stateDispatcherNumeric.timer_sentinel &&
                g_raceOrderingModeFlag553068 == 1 && g_variable5530B8 == 0) {
                Race_UpdateGhostMotion();
            }
            Race_PresentScreenThunk();

            /* The two accumulators compare their extended sums before the binary64 stores. */
            if ((g_subTickAccumulator54F9A0 += delta_time) > 1.0) {
                do {
                    Race_UpdateVehicleVisualEffects();
                    if (!g_TimeTrialActive && !g_IsAttractDemoMode) {
                        Input_ProcessRaceHotkeys();
                    }
                    if ((g_ActiveVehicleIndex = 0) < g_NumRacers) {
                        do {
                            if (*(int32_t *)(g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C + 0x604) == 0) {
                                int32_t p_field4 = *(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * 0x4C + 4);
                                if (p_field4 == 0 || (p_field4 == 2 && g_ActiveVehicleIndex == 0)) {
                                    Input_DispatchActiveControl();
                                }
                            }
                            if (*(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * 0x4C + 4) == 2 &&
                                g_ActiveVehicleIndex != 0) {
                                Race_UpdateVehicleTransitionParent();
                                if (*(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * 0x4C) == 8) {
                                    Race_SpawnPeriodicExhaustParticles();
                                }
                            }
                            if (*(int32_t *)(g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C + 0x350) == 1) {
                                Race_ResetVehicleToRoad();
                            }
                        } while (++g_ActiveVehicleIndex < g_NumRacers);
                    }
                    Race_UpdateSceneryParticles();
                } while ((g_subTickAccumulator54F9A0 -= 1.0) > 1.0);
            }

            {
                int32_t elapsed_ticks = (int32_t)(g_nativeLastFrameTime - (uint32_t)g_racePauseElapsedMilliseconds);
                if ((g_cameraTickAccumulator563BD0 +=
                     ((double)elapsed_ticks * g_stateDispatcherNumeric.tick_scale) -
                     g_cameraTickTimeElapsed563D48) >= 1.0) {
                    do {
                        PosAnim_UpdatePlayback();
                    } while ((g_cameraTickAccumulator563BD0 -= 1.0) >= 1.0);
                }
                elapsed_ticks = (int32_t)(g_nativeLastFrameTime - (uint32_t)g_racePauseElapsedMilliseconds);
                g_cameraTickTimeElapsed563D48 = (double)elapsed_ticks * g_stateDispatcherNumeric.tick_scale;
            }
            Race_RenderViewportFrame(delta_time);
        } else {
            if (!g_TimeTrialActive && !g_IsAttractDemoMode) {
                Input_ProcessRaceHotkeys();
                if (g_racePaused == 1 && *(int32_t *)(g_pGamePlayers + 8) > 0) {
                    Input_PollJoystickControls();
                }
            }
        }

        cd_check_time = (int32_t)g_raceTime553090;
        if (g_variable4949A0 + 5 < cd_check_time) {
            if (g_variable63949B != 0) {
                g_variable4949A0 = cd_check_time;
                if (Audio_IsCDPlaying() == 0) {
                    Audio_PlayCDTrack(g_CurrentCdTrackNumber);
                }
            }
        }

        if (g_raceActivePhase552F18 == 2) {
            int32_t rows = g_gameHeight563C10;
            uint32_t row_offset = 0;

            while (rows > 0) {
                int32_t width = g_gameWidth553000;
                if (width > 0) {
                    memset(g_gameSurfaceBuffer563DB0 + row_offset, 0, (size_t)width);
                }
                row_offset += (uint32_t)g_gameWidth553000;
                --rows;
            }

            if (g_gameLanguageId == 0) {
                sprintf(scratch.message, "WAITING FOR OTHER PLAYERS");
            } else if (g_gameLanguageId == 1) {
                sprintf(scratch.message, "WARTE AUF WEITERE SPIELER");
            } else if (g_gameLanguageId == 2) {
                sprintf(scratch.message, "IN ATTESA DI ALTRI GIOCATORI");
            } else if (g_gameLanguageId == 3) {
                sprintf(scratch.message, "ESPERANDO A OTROS JUGADORES");
            } else if (g_gameLanguageId == 4) {
                sprintf(scratch.message, "VbNTAR Pa ANDRA SPELARE");
            } else if (g_gameLanguageId == 5) {
                sprintf(scratch.message, "ATTENTE DES AUTRES JOUEURS");
            }

            g_fonts[g_SystemFonts[7]].alignment = 1;
            Font_DrawText(scratch.message, g_SystemFonts[7],
                          (int32_t)((double)g_gameWidth553000 *
                                    g_stateDispatcherNumeric.waiting_x_fraction),
                          (int32_t)((double)g_gameHeight563C10 *
                                    g_stateDispatcherNumeric.waiting_y_fraction));
            g_fonts[g_SystemFonts[7]].alignment = 0;

            if (g_racePaused == 0) {
                Race_PresentScreenThunk();
            }
            Menu_WaitForLoadReady((int32_t *)&g_MultiplayerMode);
            if (g_raceActivePhase552F18 == 3) {
                Audio_CheckCDMediaPresent();
                if (g_cdAudioMediaPresent == 1) {
                    Audio_InitCDTracks();
                    Audio_PlayCDTrack(g_CurrentCdTrackNumber);
                }
            }
        }

        if (g_raceActivePhase552F18 == 3) {
            Menu_WaitForStartReady((int32_t *)&g_MultiplayerMode);
            if (g_raceActivePhase552F18 == 4) {
                Timer_GetDeltaTime();
                Race_ResetRacerTiming();
                g_RaceTimer_P2 = 0.0;
            }
        }

        if (g_racePaused == 1) {
            if (g_MultiplayerMode == 2) {
                Race_RenderViewportFrame(0.0);
                if (g_variable5532B0 != 1) {
                    if (g_ConfirmationPromptType == 0) {
                        Race_DrawPauseMenu();
                    } else {
                        Race_DrawConfirmDialog();
                    }
                }
                Race_PresentScreenThunk();
                if (g_IsAttractDemoMode > 0) {
                    if ((g_IsAttractDemoMode =
                             (int32_t)((double)g_IsAttractDemoMode + delta_time)) > 20) {
                        g_raceExitFlag563D88 = 1;
                    }
                }
            } else {
                if (g_variable5532B0 != 1) {
                    if (g_ConfirmationPromptType == 0) {
                        Race_DrawPauseMenu();
                    } else {
                        Race_DrawConfirmDialog();
                    }
                    Race_PresentScreenThunk();
                }
            }
        }

        if (g_ConfirmationPromptType == 1) {
            Race_DrawConfirmDialog();
        }

        if (g_raceExitFlag563D88 != 0) {
            g_gameRaceLoadStage = 0;
            g_gameInRace = 0;
            g_gameFlag563BF4 = 1;
        }
    }

    if (g_gameFlag563BF4 == 1) {
        Race_Teardown();
        if (g_variable527F70 == 1) {
            g_variable54F9C8 = 0;
            g_gameInRace = 0;
            g_gameFlag563BF4 = 0;
            g_gameRaceLoadStage = 1;
        } else {
            g_variable54F9C8 = 1;
            g_gameRaceLoadStage = 0;
            g_gameInRace = 0;
            g_gameFlag563BF4 = 0;
            g_gameMainState = 1;
        }
    }
    return 0;

exit_game:
    g_nativeStage = 2;
    return 0;
}
