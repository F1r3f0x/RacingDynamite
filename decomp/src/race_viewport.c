/* Complete pure C viewport/render coordinator; original filename unknown. */
#include "race_viewport.h"
#include "race_player_hud.h"
#include "race_results_ui.h"
#include "race_ghost_save.h"
#include "race_state_reset.h"
#include "race_road_reset.h"
#include "menu.h"
#include "platform.h"
#include "lisa3d.h"
#include "geputget.h"
#include "raster_context.h"
#include "crt_float_to_integer.h"
#include <math.h>
#include <string.h>
extern volatile uint32_t g_gameStateArray54F920[10];
extern uint8_t * volatile g_pCarNameHandles553788;
extern volatile int32_t g_raceTrialLimitFlag563C60;
extern int32_t g_CurrentTrackIndex;
int32_t Lisa_RemoveObjectFromCell(uint8_t *car_name_handle);
extern volatile int32_t g_viewportFrozenPosition[3];
extern volatile int32_t g_viewportFrozenAngles[3];
extern volatile uint32_t g_viewportDebugFlags;
extern volatile int32_t g_viewportDebugMode;
extern volatile double g_viewportTrackingOffsets[3];
extern volatile int32_t g_viewportTrackedRacer;
const double g_viewportWaveStep = 0.1;
const double g_viewportOrbitDistance = -150.0;
const double g_viewportOrbitHeight = 100.0;
const double g_viewportNegativeAngleScale = -572.957795130822;
const double g_viewportQuarterTurn = 900.0;
const double g_viewportAngleZero = 0.0;
const double g_viewportFullTurn = 3600.0;
const double g_viewportAngleMaximum = 3599.0;
const double g_viewportFinishThreshold = 120.0;
const double g_viewportFlybyPhaseScale = 0.05;
const double g_viewportFlybyAmplitude = 8.0;
const float g_viewportFlybyDegrees = 180.0f;
const double g_viewportFlybyAngleScale = 3.1830988618379;
const double g_viewportPositiveAngleScale = 572.957795130822;
const double g_viewportBlinkBegin = 60.0;
const double g_viewportBlinkEnd = 130.0;
const double g_viewportBlinkScale = 0.125;
#pragma data_seg(".RTEXT$W0")
int32_t g_viewportTrackBackground[7] = {189,41,121,103,114,190,229};
#pragma data_seg()

/* @original Race_RenderViewportFrame (IGN_WIN.EXE @ 0x00436990, original source unknown)
 * Pure C viewport/render coordinator: paused clear, track projection/sky strip/fill,
 * primary/split cameras with orbit override, finish flyby/leader focus, debug
 * tracking/frozen fallback, blink toggles, scene/HUD/results/border/fade dispatch.
 */
void Race_RenderViewportFrame(double delta_time)
{
    double prim_x, prim_y, prim_z, prim_pitch, prim_yaw;
    double sec_x = 0.0, sec_y = 0.0, sec_z = 0.0, sec_pitch = 0.0, sec_yaw = 0.0;
    uint8_t *lisa_cam;
    uint8_t *racer0;
    uint8_t *cfg;
    uint8_t *players;
    uint32_t leader_off;
    int32_t leader;
    int32_t split_active;

    if (g_gameStateArray54F920[3] == 1) {
        volatile float phase = *(volatile float *)&g_resetWord525E2C + (float)g_viewportWaveStep;
        *(volatile float *)&g_resetWord525E2C = phase;
        *(double *)((uint8_t *)g_lisaCamera + 0x30) = sin((double)phase);
    }

    if (g_racePaused == 1) {
        int32_t total = g_gameWidth553000 * g_gameHeight563C10;
        if (total > 0) {
            memset(g_gameSurfaceBuffer563DB0, 0, (uint32_t)total);
        }
    }

    leader = g_leaderVehicle4949A4;
    leader_off = (uint32_t)leader * 0x484cu;
    lisa_cam = (uint8_t *)g_lisaCamera;

    if (g_CurrentTrackIndex == 5) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + leader_off + 0x364);
        *(int32_t *)(lisa_cam + 0xa4) = (sec > 0x1b && sec < 0x46) ? 0x1e : 0;
    } else if (g_CurrentTrackIndex == 3) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + leader_off + 0x364);
        if (sec > 0 && sec < 0x1e) {
            *(int32_t *)(lisa_cam + 0xa4) = 0x19;
        } else if (sec > 0xbb && sec < 0xc5) {
            *(int32_t *)(lisa_cam + 0xa4) = 0x1e;
        } else {
            *(int32_t *)(lisa_cam + 0xa4) = 0;
        }
    } else if (g_CurrentTrackIndex == 2) {
        int32_t strip_h = (g_gameHeight563C10 / 200) * 25;
        uint8_t *p = g_pGamePlayers + (uint32_t)leader * 0x4cu;
        int32_t y0 = *(int32_t *)(p + 0x30);
        int32_t x0 = *(int32_t *)(p + 0x2c);
        int32_t x1 = *(int32_t *)(p + 0x34);
        int32_t y, x;
        for (y = y0; y < y0 + strip_h; ++y) {
            int32_t row_off = y * g_gameWidth553000;
            for (x = x0; x < x1; ++x) {
                g_gameSurfaceBuffer563DB0[row_off + x] = 0x72;
            }
        }
        if (g_IsSplitScreen == 1 && g_SplitScreenMode == 0) {
            uint8_t *p1 = g_pGamePlayers;
            int32_t p1y0 = *(int32_t *)(p1 + 0x7c);
            int32_t p1x0 = *(int32_t *)(p1 + 0x78);
            int32_t p1x1 = *(int32_t *)(p1 + 0x80);
            for (y = p1y0; y < p1y0 + strip_h; ++y) {
                int32_t row_off = y * g_gameWidth553000;
                for (x = p1x0; x < p1x1; ++x) {
                    g_gameSurfaceBuffer563DB0[row_off + x] = 0x72;
                }
            }
        }
    } else if (g_CurrentTrackIndex == 1) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + leader_off + 0x364);
        *(int32_t *)(lisa_cam + 0xa4) = (sec > -0x7c && sec < -0x71) ? 0x1e : 0;
    } else if (g_CurrentTrackIndex == 0) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + leader_off + 0x364);
        if (sec > 0x24 && sec < 0x2e) {
            *(int32_t *)(lisa_cam + 0xa4) = 0x1e;
        } else if (sec > 0x7c && sec < 0x8c) {
            *(int32_t *)(lisa_cam + 0xa4) = 0x23;
        } else {
            *(int32_t *)(lisa_cam + 0xa4) = 0;
        }
    } else if (g_CurrentTrackIndex == 4) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + leader_off + 0x364);
        *(int32_t *)(lisa_cam + 0xa4) = (sec > 6 && sec < 0x0e) ? 0x23 : 0;
    }

    if (g_gameStateArray54F920[5] == 1) {
        uint8_t bg = (uint8_t)g_viewportTrackBackground[g_CurrentTrackIndex];
        uint8_t *p = g_pGamePlayers + (uint32_t)leader * 0x4cu;
        int32_t y0 = *(int32_t *)(p + 0x30), y1 = *(int32_t *)(p + 0x38);
        int32_t x0 = *(int32_t *)(p + 0x2c), x1 = *(int32_t *)(p + 0x34);
        int32_t y, x;
        for (y = y0; y < y1; ++y) {
            int32_t row_off = y * g_gameWidth553000;
            for (x = x0; x < x1; ++x) {
                g_gameSurfaceBuffer563DB0[row_off + x] = bg;
            }
        }
        if (g_IsSplitScreen == 1 && g_SplitScreenMode == 0) {
            uint8_t *p1 = g_pGamePlayers;
            int32_t p1y0 = *(int32_t *)(p1 + 0x7c), p1y1 = *(int32_t *)(p1 + 0x84);
            int32_t p1x0 = *(int32_t *)(p1 + 0x78), p1x1 = *(int32_t *)(p1 + 0x80);
            for (y = p1y0; y < p1y1; ++y) {
                int32_t row_off = y * g_gameWidth553000;
                for (x = p1x0; x < p1x1; ++x) {
                    g_gameSurfaceBuffer563DB0[row_off + x] = bg;
                }
            }
        }
    }

    racer0 = g_pGameRacerStates + leader_off;
    cfg = g_pVehicleConfigs + (uint32_t)leader * 0xc8u;
    if (*(int32_t *)(racer0 + 0x5a4) == 0) {
        prim_x = *(double *)(cfg + 0x78);
        prim_y = *(double *)(cfg + 0x88);
        prim_z = *(double *)(cfg + 0x38) + *(double *)(cfg + 0x00);
        prim_pitch = *(double *)(cfg + 0x48) + *(double *)(cfg + 0x40) + *(double *)(cfg + 0x30);
        prim_yaw = *(double *)(cfg + 0x68);
    } else {
        prim_x = *(double *)(cfg + 0x90);
        prim_y = *(double *)(cfg + 0xa0);
        prim_z = *(double *)(cfg + 0x38) + *(double *)(cfg + 0x00);
        prim_pitch = *(double *)(cfg + 0x48) + *(double *)(cfg + 0x40) + *(double *)(cfg + 0x30);
        prim_yaw = *(double *)(cfg + 0x70);
    }

    if (g_gameStateArray54F920[5] == 1) {
        double heading = *(double *)(racer0 + 0xf8);
        prim_x = cos(heading) * g_viewportOrbitDistance + *(double *)(racer0 + 0x00);
        prim_y = sin(heading) * g_viewportOrbitDistance + *(double *)(racer0 + 0x10);
        prim_z = *(double *)(racer0 + 0x08) + g_viewportOrbitHeight;
        prim_pitch = 150.0;
        prim_yaw = heading * g_viewportNegativeAngleScale + g_viewportQuarterTurn;
        if (prim_yaw < g_viewportAngleZero) {
            do {
                prim_yaw += g_viewportFullTurn;
            } while (prim_yaw < g_viewportAngleZero);
        }
        if (prim_yaw >= g_viewportAngleMaximum) {
            do {
                prim_yaw -= g_viewportFullTurn;
            } while (prim_yaw >= g_viewportAngleMaximum);
        }
    }

    split_active = (g_IsSplitScreen == 1 && g_SplitScreenMode == 0) ? 1 : 0;
    if (split_active) {
        uint8_t *cfg1 = g_pVehicleConfigs + 0xc8u;
        if (*(int32_t *)(g_pGameRacerStates + 0x4df0) == 0) {
            sec_x = *(double *)(cfg1 + 0x78);
            sec_y = *(double *)(cfg1 + 0x88);
            sec_z = *(double *)(cfg1 + 0x38) + *(double *)(cfg1 + 0x00);
            sec_pitch = *(double *)(cfg1 + 0x40) + *(double *)(cfg1 + 0x30) + *(double *)(cfg1 + 0x48);
            sec_yaw = *(double *)(cfg1 + 0x68);
        } else {
            sec_x = *(double *)(cfg1 + 0x90);
            sec_y = *(double *)(cfg1 + 0xa0);
            sec_z = *(double *)(cfg1 + 0x38) + *(double *)(cfg1 + 0x00);
            sec_pitch = *(double *)(cfg1 + 0x40) + *(double *)(cfg1 + 0x30) + *(double *)(cfg1 + 0x48);
            sec_yaw = *(double *)(cfg1 + 0x70);
        }
        if (g_gameStateArray54F920[5] == 1) {
            uint8_t *r1 = g_pGameRacerStates + 0x484cu;
            double heading = *(double *)(r1 + 0xf8);
            sec_x = cos(heading) * g_viewportOrbitDistance + *(double *)(r1 + 0x00);
            sec_y = sin(heading) * g_viewportOrbitDistance + *(double *)(r1 + 0x10);
            sec_z = *(double *)(r1 + 0x08) + g_viewportOrbitHeight;
            sec_pitch = 150.0;
            sec_yaw = heading * g_viewportNegativeAngleScale + g_viewportQuarterTurn;
            if (sec_yaw < g_viewportAngleZero) {
                do {
                    sec_yaw += g_viewportFullTurn;
                } while (sec_yaw < g_viewportAngleZero);
            }
            if (sec_yaw >= g_viewportAngleMaximum) {
                do {
                    sec_yaw -= g_viewportFullTurn;
                } while (sec_yaw >= g_viewportAngleMaximum);
            }
        }
    }

    if (g_resetShake527F40[0] < 0x78u) {
        g_resetShake527F40[0] = (uint32_t)(int32_t)((double)(int32_t)g_resetShake527F40[0] + delta_time);
    }
    if (g_resetShake527F40[1] < 0x78u) {
        g_resetShake527F40[1] = (uint32_t)(int32_t)((double)(int32_t)g_resetShake527F40[1] + delta_time);
    }

    if (g_RaceTimer > 0.0 && g_RaceTimer < g_viewportFinishThreshold) {
        uint8_t *rs = g_pGameRacerStates;
        g_RaceTimer += delta_time;
        if (*(int32_t *)(rs + 0x528) == 1 && *(int32_t *)(rs + 0x5d4) < 0x19) {
            *(int32_t *)(rs + 0x5d4) = (int32_t)((double)*(int32_t *)(rs + 0x5d4) + delta_time);
        }
        rs = g_pGameRacerStates;
        if (*(int32_t *)(rs + 0x4d74) == 1 && *(int32_t *)(rs + 0x4e20) < 0x19) {
            *(int32_t *)(rs + 0x4e20) = (int32_t)((double)*(int32_t *)(rs + 0x4e20) + delta_time);
        }
    } else if (g_PlayerCarChoice != 7 && g_RaceTimer >= g_viewportFinishThreshold) {
        int32_t ready = 0;
        uint8_t *rs = g_pGameRacerStates;
        if (g_IsSplitScreen == 0 && *(int32_t *)(rs + 0x528) == 1) {
            ready = 1;
        } else if (g_IsSplitScreen == 1 && *(int32_t *)(rs + 0x528) == 1 && *(int32_t *)(rs + 0x4d74) == 1) {
            ready = 1;
        }
        if (ready) {
            if (g_CinematicCameraAngleState != 3) {
                int32_t idx = (g_CurrentTrackIndex * 3 + g_CinematicCameraAngleState) * 5;
                double bob = sin(g_raceOrderingElapsedTime5285D8 * g_viewportFlybyPhaseScale) * g_viewportFlybyAmplitude;
                prim_x = (double)g_TrackFlybyCameras[idx + 0];
                prim_z = (double)g_TrackFlybyCameras[idx + 1] + bob;
                prim_y = (double)g_TrackFlybyCameras[idx + 2];
                prim_pitch = (double)(g_TrackFlybyCameras[idx + 3] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                prim_yaw = (double)(g_TrackFlybyCameras[idx + 4] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                if (split_active) {
                    int32_t sidx = g_CurrentTrackIndex * 15;
                    sec_x = (double)g_TrackFlybyCameras[sidx + 0];
                    sec_z = (double)g_TrackFlybyCameras[sidx + 1] + bob;
                    sec_y = (double)g_TrackFlybyCameras[sidx + 2];
                    sec_pitch = (double)(g_TrackFlybyCameras[sidx + 3] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                    sec_yaw = (double)(g_TrackFlybyCameras[sidx + 4] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                }
            } else {
                g_resultsState601664 = (uint32_t)Race_UpdateLeader();
                if ((int32_t)(g_NumRacers - g_resultsState601664) == -1) {
                    int32_t sidx = g_CurrentTrackIndex * 15;
                    double bob;
                    g_CinematicCameraAngleState = 0;
                    g_leaderVehicle4949A4 = 0;
                    prim_x = (double)g_TrackFlybyCameras[sidx + 0];
                    bob = sin(g_raceOrderingElapsedTime5285D8 * g_viewportFlybyPhaseScale) * g_viewportFlybyAmplitude;
                    prim_z = (double)g_TrackFlybyCameras[sidx + 1] + bob;
                    prim_y = (double)g_TrackFlybyCameras[sidx + 2];
                    prim_pitch = (double)(g_TrackFlybyCameras[sidx + 3] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                    prim_yaw = (double)(g_TrackFlybyCameras[sidx + 4] * g_viewportFlybyDegrees) * g_viewportFlybyAngleScale;
                    if (split_active) {
                        sec_x = prim_x;
                        sec_y = prim_y;
                        sec_z = prim_z;
                        sec_pitch = prim_pitch;
                        sec_yaw = prim_yaw;
                    }
                } else {
                    uint8_t *lcfg = g_pVehicleConfigs + (uint32_t)g_leaderVehicle4949A4 * 0xc8u;
                    prim_x = *(double *)(lcfg + 0x90);
                    prim_y = *(double *)(lcfg + 0xa0);
                    prim_z = *(double *)(lcfg + 0x38) + *(double *)(lcfg + 0x00);
                    prim_pitch = *(double *)(lcfg + 0x48) + *(double *)(lcfg + 0x40) + *(double *)(lcfg + 0x30);
                    prim_yaw = *(double *)(lcfg + 0x70);
                }
            }
        }
    }

    if (g_variable5532B0 == 1) {
        prim_x = g_CameraPosX;
        prim_z = g_CameraPosY;
        prim_y = g_CameraPosZ;
        prim_pitch = g_CameraAngleX * g_viewportPositiveAngleScale;
        prim_yaw = g_CameraAngleY * g_viewportPositiveAngleScale;
    }

    lisa_cam = (uint8_t *)g_lisaCamera;
    *(int32_t *)(lisa_cam + 0x38) = 0;
    *(double *)(lisa_cam + 0x00) = prim_x;
    *(double *)(lisa_cam + 0x08) = prim_z;
    *(double *)(lisa_cam + 0x10) = prim_y;
    *(double *)(lisa_cam + 0x18) = prim_pitch;
    *(double *)(lisa_cam + 0x20) = prim_yaw;
    *(double *)(lisa_cam + 0x28) = 0.0;
    *(int32_t *)(lisa_cam + 0x7c) = 0;
    cfg = g_pVehicleConfigs + (uint32_t)g_leaderVehicle4949A4 * 0xc8u;
    *(double *)(lisa_cam + 0x80) = *(double *)(cfg + 0x58);
    *(int32_t *)(lisa_cam + 0x88) = (int32_t)*(double *)(cfg + 0x60);
    if (g_IsSplitScreen == 0) {
        *(int32_t *)(lisa_cam + 0x9c) = g_gameWidth553000 / 2;
    } else if (g_IsSplitScreen == 1) {
        *(int32_t *)(lisa_cam + 0x9c) = (g_gameWidth553000 / 4) * 3;
    }
    if (g_SplitScreenMode == 1) {
        *(int32_t *)(lisa_cam + 0x9c) = g_gameWidth553000 / 2;
    }

    if (g_variable5532B0 == 1) {
        *(uint32_t *)(lisa_cam + 0x7c) = g_viewportDebugFlags;
        if (g_viewportDebugMode == 1) {
            uint8_t *tr = g_pGameRacerStates + (uint32_t)g_viewportTrackedRacer * 0x484cu;
            *(int32_t *)(lisa_cam + 0x38) = 1;
            *(int32_t *)(lisa_cam + 0x70) = (int32_t)*(double *)(tr + 0x00);
            *(int32_t *)(lisa_cam + 0x74) = (int32_t)*(double *)(tr + 0x08);
            *(int32_t *)(lisa_cam + 0x78) = (int32_t)*(double *)(tr + 0x10);
        } else if (g_viewportDebugMode == 2) {
            uint8_t *tr = g_pGameRacerStates + (uint32_t)g_viewportTrackedRacer * 0x484cu;
            if (*(int32_t *)(tr + 0x354) == 0 &&
                *(int32_t *)(tr + 0x358) == 0 &&
                *(int32_t *)(tr + 0x35c) == 0) {
                *(int32_t *)(lisa_cam + 0x38) = 1;
                *(double *)(lisa_cam + 0x00) = *(double *)(tr + 0x00) + g_viewportTrackingOffsets[1];
                g_CameraPosX = *(double *)(lisa_cam + 0x00);
                *(double *)(lisa_cam + 0x08) = *(double *)(tr + 0x08) + g_viewportTrackingOffsets[0];
                g_CameraPosY = *(double *)(lisa_cam + 0x08);
                *(double *)(lisa_cam + 0x10) = *(double *)(tr + 0x10) + g_viewportTrackingOffsets[2];
                g_CameraPosZ = *(double *)(lisa_cam + 0x10);
                *(int32_t *)(lisa_cam + 0x70) = (int32_t)*(double *)(tr + 0x00);
                *(int32_t *)(lisa_cam + 0x74) = (int32_t)*(double *)(tr + 0x08);
                *(int32_t *)(lisa_cam + 0x78) = (int32_t)*(double *)(tr + 0x10);
                g_viewportFrozenPosition[0] = (int32_t)*(double *)(lisa_cam + 0x00);
                g_viewportFrozenPosition[1] = (int32_t)*(double *)(lisa_cam + 0x08);
                g_viewportFrozenPosition[2] = (int32_t)*(double *)(lisa_cam + 0x10);
                g_viewportFrozenAngles[0] = *(int32_t *)(lisa_cam + 0x70);
                g_viewportFrozenAngles[2] = *(int32_t *)(lisa_cam + 0x70);
                g_viewportFrozenAngles[1] = *(int32_t *)(lisa_cam + 0x70);
            } else {
                *(int32_t *)(lisa_cam + 0x38) = 1;
                *(double *)(lisa_cam + 0x00) = (double)g_viewportFrozenPosition[0];
                *(double *)(lisa_cam + 0x08) = (double)g_viewportFrozenPosition[0];
                *(double *)(lisa_cam + 0x10) = (double)g_viewportFrozenPosition[0];
                *(int32_t *)(lisa_cam + 0x70) = g_viewportFrozenAngles[0];
                *(int32_t *)(lisa_cam + 0x74) = g_viewportFrozenAngles[2];
                *(int32_t *)(lisa_cam + 0x78) = g_viewportFrozenAngles[1];
            }
        }
    }

    if (g_RaceTimer_P2 >= g_viewportBlinkBegin &&
        g_RaceTimer_P2 < g_viewportBlinkEnd &&
        ((int32_t)(g_RaceTimer_P2 * g_viewportBlinkScale) % 2) == 0) {
        uint8_t *desc = g_pCarNameHandles553788 + (uint32_t)g_NumRacers * 32u;
        if (*(int32_t *)(desc + 0x1c) == 0) {
            Lisa_MoveDynamicObject((volatile LisaObjectDescriptor *)desc);
        }
    }

    players = g_pGamePlayers + (uint32_t)g_leaderVehicle4949A4 * 0x4cu;
    g_menuRasterContext.command_list = (int32_t)g_lisaDrawCommands;
    g_menuRasterContext.framebuffer = g_gameSurfaceBuffer563DB0;
    g_menuRasterContext.secondary_buffer = g_gameSurfaceBuffer563DB0;
    g_menuRasterContext.lookup = g_pActiveTAB;
    g_menuRasterContext.left = *(int32_t *)(players + 0x2c);
    g_menuRasterContext.top = *(int32_t *)(players + 0x30);
    g_menuRasterContext.right = *(int32_t *)(players + 0x34) - 1;
    g_menuRasterContext.bottom = *(int32_t *)(players + 0x38) - 1;

    if (g_RaceTimer < g_viewportFinishThreshold) {
        int32_t sec = *(int32_t *)(g_pGameRacerStates + (uint32_t)g_leaderVehicle4949A4 * 0x484cu + 0x364);
        int32_t reg;
        if (sec >= 0) {
            reg = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + sec * 24);
        } else {
            reg = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + (-sec) * 24 + 12);
        }
        g_lisaVisibilityRegion = *(int32_t *)((const uint8_t *)g_TrackSegmentTable + reg * 12);
    } else {
        g_lisaVisibilityRegion = 0;
    }

    Lisa_RenderScene();
    Race_ExecuteRasterCommands(&g_menuRasterContext);

    {
        uint8_t *desc = g_pCarNameHandles553788 + (uint32_t)g_NumRacers * 32u;
        if (*(int32_t *)(desc + 0x1c) == 1) {
            Lisa_RemoveObjectFromCell(desc);
        }
    }

    if ((*(int32_t *)(g_pGameRacerStates + 0x528) == 0 || g_RaceTimer <= g_viewportFinishThreshold) &&
        g_variable5532B0 == 0) {
        Race_DrawPlayerHud(g_leaderVehicle4949A4, 0);
    }

    if (split_active) {
        uint8_t *cfg1 = g_pVehicleConfigs + 0xc8u;
        uint8_t *p1 = g_pGamePlayers;
        uint8_t *desc1;
        int32_t sec1, reg1;

        lisa_cam = (uint8_t *)g_lisaCamera;
        *(int32_t *)(lisa_cam + 0x38) = 0;
        *(double *)(lisa_cam + 0x00) = sec_x;
        *(double *)(lisa_cam + 0x08) = sec_z;
        *(double *)(lisa_cam + 0x10) = sec_y;
        *(double *)(lisa_cam + 0x18) = sec_pitch;
        *(double *)(lisa_cam + 0x20) = sec_yaw;
        *(double *)(lisa_cam + 0x28) = 0.0;
        *(int32_t *)(lisa_cam + 0x7c) = 0;
        *(double *)(lisa_cam + 0x80) = *(double *)(cfg1 + 0x58);
        *(int32_t *)(lisa_cam + 0x88) = (int32_t)*(double *)(cfg1 + 0x60);
        *(int32_t *)(lisa_cam + 0x9c) = g_gameWidth553000 / (g_IsSplitScreen * 2 + 2);

        g_menuRasterContext.command_list = (int32_t)g_lisaDrawCommands;
        g_menuRasterContext.framebuffer = g_gameSurfaceBuffer563DB0;
        g_menuRasterContext.secondary_buffer = g_gameSurfaceBuffer563DB0;
        g_menuRasterContext.lookup = g_pActiveTAB;
        g_menuRasterContext.left = *(int32_t *)(p1 + 0x78);
        g_menuRasterContext.top = *(int32_t *)(p1 + 0x7c);
        g_menuRasterContext.right = *(int32_t *)(p1 + 0x80) - 1;
        g_menuRasterContext.bottom = *(int32_t *)(p1 + 0x84) - 1;

        if (g_RaceTimer_P2 >= g_viewportBlinkBegin &&
            g_RaceTimer_P2 < g_viewportBlinkEnd &&
            ((int32_t)(g_RaceTimer_P2 * g_viewportBlinkScale) % 2) == 0) {
            desc1 = g_pCarNameHandles553788 + (uint32_t)g_NumRacers * 32u + 32u;
            if (*(int32_t *)(desc1 + 0x1c) == 0) {
                Lisa_MoveDynamicObject((volatile LisaObjectDescriptor *)desc1);
            }
        }

        sec1 = *(int32_t *)(g_pGameRacerStates + 0x4bb0);
        if (sec1 >= 0) {
            reg1 = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + sec1 * 24);
        } else {
            reg1 = *(int32_t *)((const uint8_t *)g_pTrackRoadSequence + (-sec1) * 24 + 12);
        }
        g_lisaVisibilityRegion = *(int32_t *)((const uint8_t *)g_TrackSegmentTable + reg1 * 12);
        Lisa_RenderScene();
        Race_ExecuteRasterCommands(&g_menuRasterContext);

        desc1 = g_pCarNameHandles553788 + (uint32_t)g_NumRacers * 32u + 32u;
        if (*(int32_t *)(desc1 + 0x1c) == 1) {
            Lisa_RemoveObjectFromCell(desc1);
        }

        if (*(int32_t *)(g_pGameRacerStates + 0x4d74) == 0 || g_RaceTimer <= g_viewportFinishThreshold) {
            Race_DrawPlayerHud(1, 1);
        }
    }

    Race_DrawDebugCoords();

    if (!(0.0 > g_RaceTimer_P2) && g_RaceTimer_P2 < g_viewportOrbitHeight) {
        Race_DrawTransitionWave((int32_t)g_RaceTimer_P2);
    }

    {
        uint8_t *rs = g_pGameRacerStates;
        int32_t all_done = 0;
        if (g_IsSplitScreen == 0 && *(int32_t *)(rs + 0x528) == 1) {
            all_done = 1;
        } else if (g_IsSplitScreen == 1 && *(int32_t *)(rs + 0x528) == 1 && *(int32_t *)(rs + 0x4d74) == 1) {
            all_done = 1;
        }
        if (all_done && g_RaceTimer >= g_viewportFinishThreshold &&
            g_raceTrialLimitFlag563C60 == 0 && g_variable5532B0 == 0) {
            Race_UpdateResultsUi();
        }
    }

    if (g_ScreenSizeSetting == 0 && (g_IsSplitScreen == 0 || g_SplitScreenMode == 1)) {
        Point2D pos;
        int32_t right = *(int32_t *)(g_pGamePlayers + 0x34);
        int32_t bottom = *(int32_t *)(g_pGamePlayers + 0x38);
        pos.x = 0;
        pos.y = 0;
        Gfx_DrawDispatch((GfxSpriteHandle *)g_gameSysGfxHandles[0], &pos, 0);
        pos.x = (right - g_pSysGfxSpriteTable[2]) << 8;
        pos.y = 0;
        Gfx_DrawDispatch((GfxSpriteHandle *)g_gameSysGfxHandles[1], &pos, 0);
        pos.x = 0;
        pos.y = (bottom - g_pSysGfxSpriteTable[3]) << 8;
        Gfx_DrawDispatch((GfxSpriteHandle *)g_gameSysGfxHandles[2], &pos, 0);
        pos.x = (right - g_pSysGfxSpriteTable[2]) << 8;
        pos.y = (bottom - g_pSysGfxSpriteTable[3]) << 8;
        Gfx_DrawDispatch((GfxSpriteHandle *)g_gameSysGfxHandles[3], &pos, 0);
    }

    if (g_raceTrialLimitFlag563C60 == 1) {
        g_resetMusicVolume552F4C = (uint32_t)(int32_t)((double)(int32_t)g_resetMusicVolume552F4C - delta_time);
        if ((int32_t)g_resetMusicVolume552F4C <= 0) {
            Race_SaveGhostAndStandings();
            g_raceExitFlag563D88 = 2;
        }
        Race_DrawTransitionWave((int32_t)g_resetMusicVolume552F4C);
    }

    if (split_active) {
        int32_t mid = g_gameWidth553000 / 2;
        int32_t x, y;
        for (x = mid - 1; x < mid + 1; ++x) {
            int32_t h = g_gameHeight563C10;
            uint8_t *dst = g_gameSurfaceBuffer563DB0 + x;
            for (y = 0; y < h; ++y) {
                *dst = 0;
                dst += g_gameWidth553000;
            }
        }
    }
}
