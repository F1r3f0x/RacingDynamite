/* Complete pure C per-racer physics tick; original filename unknown. */
#include "race_physics_tick.h"
#include "race_state_reset.h"
#include "race_ai_setup.h"
#include "race_vehicle_wreck.h"
#include "race_ghost_motion.h"
#include "race_road_reset.h"
#include "menu_spatial_raycast.h"
#include "game_saved_settings.h"
#include "platform.h"
#include "random.h"
#include "log.h"
#include "crt_exit.h"
#include "crt_float_to_integer.h"
#include "crt_inverse_trig_entry.h"
#include "crt_fmod.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct RaceSceneryParticleSource RaceSceneryParticleSource;
extern int32_t g_raceSmokeFrames[18][4];
extern int32_t g_CinematicCameraAngleState;
extern int32_t g_CurrentTrackIndex;
extern volatile int32_t g_IsSplitScreen;
extern int32_t g_NumRacers;
extern volatile double g_RaceTimer;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_gameMode527F6C;
extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern uint32_t * volatile g_pActivePLC;
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern uint8_t * volatile g_pVehicleCameraStates;
extern LisaObjectDescriptor * volatile g_posAnimatedDescriptors;
extern volatile int32_t g_raceNetworkState[3];
extern volatile SceneryParticle g_raceParticleScratch;
extern volatile RaceSceneryParticleSource * volatile g_raceSceneryParticleSources;
extern volatile double g_raceTime553090;
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile int32_t g_raceWeatherParticleCount552F78;
extern volatile uint32_t g_resetShake527F40[2];
extern volatile uint32_t g_resetWord5285D0;
extern volatile int32_t g_variable553280;
extern volatile uint32_t g_raceTrackBestTimeWords[2];
extern int32_t g_leaderDebounceTimer4949A8;
const double g_physicsRayHeight=50.0;
const double g_physicsSourceRange=200.0;
const double g_physicsContactRange=30.0;
const double g_physicsImpactRange=80.0;
const double g_physicsTrackHeightTolerance=5.0;
const double g_physicsSupportMargin=20.0;
const double g_physicsHalf=0.5;
const double g_physicsSuspensionBias=100.0;
const double g_physicsQuarter=0.25;
const double g_physicsMaximumGround=1800.0;
const double g_physicsMinimumGround=-1800.0;
const double g_physicsAsinMaximum=0.95;
const double g_physicsAsinMinimum=-0.95;
const double g_physicsAngleStep=0.1;
const double g_physicsNegativeAngleStep=-0.1;
const double g_physicsAirTurnScale=-0.6;
const double g_physicsSpinStep=0.078;
const double g_physicsTurn=6.2831853071796;
const double g_physicsDegrees=57.295779513082195;
const double g_physicsDegreesTenths=10.0;
const double g_physicsRollLimit=0.78539816339745;
const double g_physicsFixedScale=1024.0;
const double g_physicsCrashLoss=8.0;
const double g_physicsMinimumSpeed=-10.0;
const double g_physicsImpactRangeFour=4.0;
const double g_physicsTwo=2.0;
const double g_physicsThree=3.0;
const double g_physicsNegativeThree=-3.0;
const double g_physicsParticleBias=4.5;
const double g_physicsParticleReverse=-1.5;
const double g_physicsParticleSecondBias=2.5;
const double g_physicsLandingLoss=6.0;
const double g_physicsWheelScale=25.0;
const double g_physicsOne=1.0;
const double g_physicsParticleVerticalScale=150.0;
double g_physicsModelGrip[12]={1.3,1.0,1.3,1.1,1.1,1.2,1.01,1.2,1.5,1.0,1.45,1.3};
#pragma data_seg(".RTEXT$U4")
double g_physicsGroundGrip[30]={4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01,4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01,4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01};
#pragma data_seg()
double g_physicsAiGrip[44]={1.4,1.37,1.4,1.4,1.33,1.37,1.33,1.29,1.29,1.24,1.24,1.55,1.5,1.55,1.55,1.45,1.5,1.45,1.4,1.4,1.3,1.3,1.7,1.65,1.7,1.7,1.6,1.65,1.6,1.55,1.55,1.45,1.45,1.7,1.65,1.7,1.7,1.6,1.65,1.6,1.55,1.55,1.45,1.45};
RacePhysicsRecordMessages g_physicsRecordMessages={
    "RECORD DU CIRCUIT",
    "BAN REKORD",
    "RECORD DE PISTA",
    "RECORD DELLA PISTA",
    "STRECHENREKORD",
    "TRACK RECORD",
    "RECORD DU TOUR",
    "VARV REKORD",
    "RECORD DE VUELTA",
    "RECORD SUL GIRO",
    "RUNDENREKORD",
    "LAP RECORD",
};

/* @original Race_UpdateVehiclePhysics (IGN_WIN.EXE @ 0x00424570, original source unknown)
 * Pure C per-racer physics tick: four-wheel raycast sampling, surface/scenery event
 * handling, lap/record notifications, half-scale fallback raycast, pitch/roll solve,
 * grip averaging, particle spawning, transformation audio, and mesh restoration.
 */
void Race_UpdateVehiclePhysics(int32_t racer_index)
{
    uint32_t racer_off = (uint32_t)racer_index * 0x484cu;
    uint8_t *racer = g_pGameRacerStates + racer_off;
    uint8_t *player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
    uint8_t *cam = g_pVehicleCameraStates + (uint32_t)racer_index * 0x1d0u;
    int32_t packets[4][16];
    double wheel_heights[4];
    double fallback_heights[4];
    double ground = 0.0;
    double side_a = 0.0, side_b = 0.0;
    double diag_a = 0.0, diag_b = 0.0;
    int32_t supported_wheels = 0;
    int32_t impact = 0;
    int32_t terrain_event = 0;
    const volatile int32_t *special_pkt = 0;
    const volatile int32_t *ground_pkt = 0;
    const volatile int32_t *pkt = 0;
    int32_t w, i, same_sec, changed = 0;
    int32_t above_margin = 0;
    int32_t miss_count = 0;
    char record_msg[100];
    volatile int32_t *ps = (volatile int32_t *)&g_raceParticleScratch;

    for (w = 0; w < 4; ++w) {
        *(int32_t *)(racer + 0x160 + w * 4) = *(int32_t *)(racer + 0x150 + w * 4);
        *(int32_t *)(racer + 0x150 + w * 4) = -1;
    }

    for (w = 0; w < 4; ++w) {
        double heading, ch, sh, lx, lz, scale, wx, wz;
        int32_t ry, mat;

        racer = g_pGameRacerStates + racer_off;
        heading = *(double *)(racer + 0xf8);
        ch = cos(heading);
        sh = sin(heading);
        lx = *(double *)(racer + 0x2fc + w * 8);
        lz = *(double *)(racer + 0x31c + w * 8);
        scale = *(double *)(racer + 0x5cc);
        wx = (lx * ch - lz * sh) * scale + *(double *)(racer + 0x00);
        wz = (lz * ch + lx * sh) * scale + *(double *)(racer + 0x10);
        ry = (int32_t)(*(double *)(racer + 0x08) + g_physicsRayHeight);

        pkt = (const volatile int32_t *)Menu_RaycastSpatialGrid((int32_t)wx, ry, (int32_t)wz);

        if (w == 0) {
            int32_t has_ground = 0;
            if (g_resetWord5285D0 == 1) {
                racer = g_pGameRacerStates + racer_off;
                special_pkt = (const volatile int32_t *)Race_QueryGroundSurface(
                    (int32_t)*(double *)(racer + 0x00),
                    (int32_t)*(double *)(racer + 0x08),
                    (int32_t)*(double *)(racer + 0x10),
                    -1, 0x32);
                if (special_pkt[0] == 0x12d) {
                    terrain_event = 1;
                }
            }

            if (g_raceWeatherParticleCount552F78 > 0) {
                const volatile uint8_t *src_bytes = (const volatile uint8_t *)g_raceSceneryParticleSources;
                int32_t s;
                racer = g_pGameRacerStates + racer_off;
                for (s = 0; s < g_raceWeatherParticleCount552F78; ++s) {
                    int32_t desc_idx = *(const volatile int32_t *)(src_bytes + s * 16);
                    const uint8_t *desc = (const uint8_t *)g_posAnimatedDescriptors + (uint32_t)desc_idx * 32u;
                    double dx = *(double *)(racer + 0x00) - (double)*(const int32_t *)(desc + 4);
                    if (dx < g_physicsSourceRange) {
                        double dz = *(double *)(racer + 0x10) - (double)*(const int32_t *)(desc + 12);
                        if (dz < g_physicsSourceRange) {
                            if (g_CurrentTrackIndex == 5 &&
                                *(const int32_t *)((const uint8_t *)g_pActivePLC + (uint32_t)desc_idx * 20u + 8) == 0x12c) {
                                if (fabs(dx) < g_physicsContactRange) {
                                    double dy = *(double *)(racer + 0x08) - (double)*(const int32_t *)(desc + 8);
                                    if (fabs(dy) < g_physicsContactRange && fabs(dz) < g_physicsContactRange) {
                                        impact = 1;
                                    }
                                }
                            } else {
                                ground_pkt = (const volatile int32_t *)Race_FindGroundTriangle(
                                    (int32_t)*(double *)(racer + 0x00),
                                    (int32_t)*(double *)(racer + 0x08),
                                    (int32_t)*(double *)(racer + 0x10),
                                    racer_index);
                                if (ground_pkt[0] >= 0x12c) {
                                    has_ground = 1;
                                }
                                break;
                            }
                        }
                    }
                }
            }

            if (has_ground == 1 && ground_pkt != 0) {
                int32_t code = ground_pkt[0];
                if (code == 0x12c) {
                    impact = 1;
                }
                if (code == 0x12d) {
                    terrain_event = 1;
                }
                if (code == 0x131 && g_raceWeatherParticleCount552F78 > 0) {
                    const volatile uint8_t *src_bytes = (const volatile uint8_t *)g_raceSceneryParticleSources;
                    int32_t s;
                    racer = g_pGameRacerStates + racer_off;
                    for (s = 0; s < g_raceWeatherParticleCount552F78; ++s) {
                        int32_t desc_idx = *(const volatile int32_t *)(src_bytes + s * 16);
                        const uint8_t *desc = (const uint8_t *)g_posAnimatedDescriptors + (uint32_t)desc_idx * 32u;
                        double adx = fabs((double)*(const int32_t *)(desc + 4) - *(double *)(racer + 0x00));
                        if (adx < g_physicsImpactRange) {
                            double adz = fabs((double)*(const int32_t *)(desc + 12) - *(double *)(racer + 0x10));
                            if (adz < g_physicsImpactRange &&
                                *(const volatile int32_t *)(src_bytes + s * 16 + 12) > 0) {
                                terrain_event = 1;
                            }
                        }
                    }
                }
                if (code == 0x12e) {
                    terrain_event = 2;
                }
                if (code == 0x12f) {
                    terrain_event = 3;
                }
                if (code == 0x130) {
                    impact = 3;
                }
            }
        }

        racer = g_pGameRacerStates + racer_off;
        if (*(int32_t *)(racer + 0x378) == 3 &&
            pkt[14] == 0 &&
            (abs(*(int32_t *)(racer + 0x370)) - g_TrackSplineCount) == -1 &&
            *(int32_t *)(racer + 0x604) == 0) {
            int32_t laps;
            *(int32_t *)(racer + 0x374) += 1;
            *(int32_t *)(racer + 0x378) = 0;
            laps = *(int32_t *)(racer + 0x374);
            if (laps >= 3 && g_gameMode527F6C != 3) {
                *(int32_t *)(racer + 0x528) = 1;
                *(int32_t *)(racer + 0x3a0) = *(int32_t *)(racer + 0x39c);
                g_variable553280 += 1;
                if (racer_index == 0 || (racer_index == 1 && g_IsSplitScreen == 1)) {
                    g_RaceTimer = 0.0;
                    g_CinematicCameraAngleState = 3;
                    g_leaderDebounceTimer4949A8 = 0x64;
                    g_resetShake527F40[racer_index] = 0;
                }
            }
            *(int32_t *)(racer + 0x3b4) = *(int32_t *)(racer + 0x3ac);
            *(int32_t *)(racer + 0x3b8) = *(int32_t *)(racer + 0x3b0);
            if (*(int32_t *)(racer + 0x374) < 4) {
                int32_t slot = *(int32_t *)(racer + 0x374) * 8;
                *(int32_t *)(racer + slot + 0x3b4) = *(int32_t *)(racer + 0x3ac);
                *(int32_t *)(racer + slot + 0x3b8) = *(int32_t *)(racer + 0x3b0);
            }
            *(double *)(racer + 0x3d4) = g_raceTime553090;

            if (*(double *)(racer + 0x3b4) < *(volatile double *)g_raceTrackBestTimeWords) {
                const char *fmt = 0;
                int32_t lang;
                *(volatile uint32_t *)(g_raceTrackBestTimeWords + 0) = *(uint32_t *)(racer + 0x3b4);
                *(volatile uint32_t *)(g_raceTrackBestTimeWords + 1) = *(uint32_t *)(racer + 0x3b8);
                lang = *(const volatile int32_t *)((const volatile uint8_t *)&g_gameSavedSettings + 1427);
                if (lang == 0) fmt = g_physicsRecordMessages.lap_en;
                else if (lang == 1) fmt = g_physicsRecordMessages.lap_de;
                else if (lang == 2) fmt = g_physicsRecordMessages.lap_it;
                else if (lang == 3) fmt = g_physicsRecordMessages.lap_es;
                else if (lang == 4) fmt = g_physicsRecordMessages.lap_sv;
                else if (lang == 5) fmt = g_physicsRecordMessages.lap_fr;
                if (fmt != 0) {
                    sprintf(record_msg, fmt);
                }
                if (racer_index == 0 && g_IsSplitScreen == 0) {
                    Race_AddNotification(record_msg, 0x50, 8, -1);
                } else if (racer_index == 0 && g_IsSplitScreen == 1) {
                    Race_AddNotification(record_msg, 0x50, 8, 0);
                } else if (racer_index == 1 && g_IsSplitScreen == 1) {
                    Race_AddNotification(record_msg, 0x50, 8, 1);
                }
            }

            racer = g_pGameRacerStates + racer_off;
            if (*(int32_t *)(racer + 0x374) == 3 && g_gameMode527F6C != 3) {
                double track_best = *(const volatile double *)(
                    (const volatile uint8_t *)&g_gameSavedSettings + (uint32_t)g_CurrentTrackIndex * 120u + 467u);
                if (*(double *)(racer + 0x3a4) < track_best) {
                    const char *fmt = 0;
                    int32_t lang = *(const volatile int32_t *)((const volatile uint8_t *)&g_gameSavedSettings + 1427);
                    if (lang == 0) fmt = g_physicsRecordMessages.track_en;
                    else if (lang == 1) fmt = g_physicsRecordMessages.track_de;
                    else if (lang == 2) fmt = g_physicsRecordMessages.track_it;
                    else if (lang == 3) fmt = g_physicsRecordMessages.track_es;
                    else if (lang == 4) fmt = g_physicsRecordMessages.track_sv;
                    else if (lang == 5) fmt = g_physicsRecordMessages.track_fr;
                    if (fmt != 0) {
                        sprintf(record_msg, fmt);
                    }
                    if (racer_index == 0 && g_IsSplitScreen == 0) {
                        Race_AddNotification(record_msg, 0x50, 8, -1);
                    } else if (racer_index == 0 && g_IsSplitScreen == 1) {
                        Race_AddNotification(record_msg, 0x50, 8, 0);
                    } else if (racer_index == 1 && g_IsSplitScreen == 1) {
                        Race_AddNotification(record_msg, 0x50, 8, 1);
                    }
                }
            }
        }

        if (pkt[14] != 0x2710) {
            racer = g_pGameRacerStates + racer_off;
            *(int32_t *)(racer + 0x370) = pkt[14];
        }

        {
            double nx = (double)pkt[1], ny = (double)pkt[2], nz = (double)pkt[3];
            double dx = (double)(pkt[7] - pkt[4]), dy = (double)(pkt[8] - pkt[5]), dz = (double)(pkt[9] - pkt[6]);
            double px = wx - (double)pkt[4], pz = wz - (double)pkt[6];
            double num = nz * (dz - pz) + nx * (dx - px) + dy * ny;
            if (pkt[2] != 0) { num = num / ny; }
            wheel_heights[w] = num + (double)pkt[5];
        }
        racer = g_pGameRacerStates + racer_off;
        if (fabs(wheel_heights[w] + *(double *)(racer + 0x120)) >= g_physicsTrackHeightTolerance &&
            g_CurrentTrackIndex == 6 &&
            *(int32_t *)(racer + 0x364) > 0xc1 &&
            *(int32_t *)(racer + 0x364) < 0xc9) {
            wheel_heights[w] = -*(double *)(racer + 0x120);
        }

        if (w > 1) {
            side_b += wheel_heights[w];
        } else {
            side_a += wheel_heights[w];
        }
        if (w == 0 || w == 3) {
            diag_a += wheel_heights[w];
        } else {
            diag_b += wheel_heights[w];
        }

        for (i = 0; i < 16; ++i) {
            packets[w][i] = pkt[i];
        }

        racer = g_pGameRacerStates + racer_off;
        mat = packets[w][0];
        *(int32_t *)(racer + 0x150 + w * 4) = mat;
        *(int32_t *)(racer + 0x5d8 + w * 4) = mat;
        above_margin = !((g_physicsSupportMargin - wheel_heights[w]) > *(double *)(racer + 0x08));

        if (mat >= 0x50) {
            int32_t mark_wall = 0;
            if (mat == 0x50 || mat == 0x5a || mat == 0x5b) {
                mark_wall = 1;
            } else if ((mat == 0x51 || mat == 0x5c || mat == 0x5d) && above_margin == 0) {
                mark_wall = 1;
            } else if ((mat == 0x6e || mat == 0x78 || mat == 0x79 ||
                        mat == 0x82 || mat == 0x83 || mat == 0x8c || mat == 0x8d) &&
                       *(int32_t *)(racer + 0x274) == 0) {
                mark_wall = 1;
            } else if (mat == 0x6f && above_margin == 0 && *(int32_t *)(racer + 0x274) == 0) {
                mark_wall = 1;
            }
            if (mark_wall) {
                *(int32_t *)(racer + 0x57c) = 1;
                if (mat == 0x51 || mat == 0x5c || mat == 0x6f) {
                    continue;
                }
            }
        } else if (mat >= 0x0a && mat < 0x14) {
            *(int32_t *)(racer + 0x274) = 1;
        } else if (mat >= 0 && mat < 0x0a && above_margin == 0) {
            *(int32_t *)(racer + 0x274) = 0;
        }

        ground -= wheel_heights[w];
        supported_wheels += 1;
    }

    same_sec = (packets[0][14] == packets[1][14]) ? 1 : 0;
    racer = g_pGameRacerStates + racer_off;
    if (*(int32_t *)(racer + 0x270) == 1 ||
        *(int32_t *)(racer + 0x278) != 0 ||
        pkt[0] == -1 ||
        !same_sec ||
        packets[0][0] >= 0x64 ||
        *(int32_t *)(racer + 0x350) == 1) {
        packets[0][14] = *(int32_t *)(racer + 0x364);
        packets[0][15] = *(int32_t *)(racer + 0x36c);
    }

    if (packets[0][14] != 0x2710) {
        if (packets[0][14] != *(int32_t *)(racer + 0x364)) {
            changed = 1;
            *(int32_t *)(racer + 0x368) = *(int32_t *)(racer + 0x364);
        }
        *(int32_t *)(racer + 0x364) = packets[0][14];
        *(int32_t *)(racer + 0x36c) = packets[0][15];
    }

    if (changed == 1) {
        *(int32_t *)(racer + 0x608) = 0;
    } else if (*(int32_t *)(racer + 0x608) < 0x1d) {
        *(int32_t *)(racer + 0x608) += 1;
    }

    {
        int32_t q = g_TrackSplineCount / 4;
        int32_t stage = *(int32_t *)(racer + 0x378);
        int32_t apos = abs(*(int32_t *)(racer + 0x364));
        if (stage == 0 && apos >= q && apos < q * 2) {
            *(int32_t *)(racer + 0x378) = 1;
        } else if (stage == 1 && apos >= q * 2 && apos < q * 3) {
            *(int32_t *)(racer + 0x378) = 2;
        } else if (stage == 2 && apos >= q * 3 && apos < q * 4) {
            *(int32_t *)(racer + 0x378) = 3;
        }
    }

    if (packets[0][0] < 0 && packets[1][0] < 0 && packets[2][0] < 0 && packets[3][0] < 0) {
        impact = 1;
    }

    if (packets[0][0] > 0x28 && packets[1][0] > 0x28 &&
        packets[2][0] > 0x28 && packets[3][0] > 0x28 &&
        *(int32_t *)(racer + 0x270) == 0) {
        *(int32_t *)(racer + 0x5c8) += 1;
        if (*(int32_t *)(racer + 0x5c8) > 5) {
            impact = 1;
        }
    } else {
        *(int32_t *)(racer + 0x5c8) = 0;
    }

    *(int32_t *)(racer + 0x5fc) = 0;
    if (packets[0][0] > 0x13 || packets[1][0] > 0x13 ||
        packets[2][0] > 0x13 || packets[3][0] > 0x13) {
        ground = 0.0;
        side_a = 0.0;
        side_b = 0.0;
        diag_a = 0.0;
        diag_b = 0.0;
        *(int32_t *)(racer + 0x5fc) = 1;
        supported_wheels = 4;

        for (w = 0; w < 4; ++w) {
            double heading, ch, sh, lx, lz, scale, wx, wz;
            int32_t ry, mat;
            const volatile int32_t *hpkt;

            racer = g_pGameRacerStates + racer_off;
            heading = *(double *)(racer + 0xf8);
            ch = cos(heading);
            sh = sin(heading);
            lx = *(double *)(racer + 0x2fc + w * 8);
            lz = *(double *)(racer + 0x31c + w * 8);
            scale = *(double *)(racer + 0x5cc);
            wx = (lx * ch - lz * sh) * scale * g_physicsHalf + *(double *)(racer + 0x00);
            wz = (lz * ch + lx * sh) * scale * g_physicsHalf + *(double *)(racer + 0x10);
            ry = (int32_t)(*(double *)(racer + 0x08) + g_physicsRayHeight);
            hpkt = (const volatile int32_t *)Menu_RaycastSpatialGrid((int32_t)wx, ry, (int32_t)wz);

            {
                double nx = (double)hpkt[1], ny = (double)hpkt[2], nz = (double)hpkt[3];
                double dx = (double)(hpkt[7] - hpkt[4]), dy = (double)(hpkt[8] - hpkt[5]), dz = (double)(hpkt[9] - hpkt[6]);
                double px = wx - (double)hpkt[4], pz = wz - (double)hpkt[6];
                double num = nz * (dz - pz) + nx * (dx - px) + dy * ny;
                if (hpkt[2] != 0) { num = num / ny; }
                wheel_heights[w] = num + (double)hpkt[5];
            }
            racer = g_pGameRacerStates + racer_off;
            if (fabs(wheel_heights[w] + *(double *)(racer + 0x120)) >= g_physicsTrackHeightTolerance &&
                g_CurrentTrackIndex == 6 &&
                *(int32_t *)(racer + 0x364) > 0xc1 &&
                *(int32_t *)(racer + 0x364) < 0xc9) {
                wheel_heights[w] = -*(double *)(racer + 0x120);
            }
            if (w > 1) {
                side_b += wheel_heights[w];
            } else {
                side_a += wheel_heights[w];
            }
            if (w == 0 || w == 3) {
                diag_a += wheel_heights[w];
            } else {
                diag_b += wheel_heights[w];
            }
            for (i = 0; i < 16; ++i) {
                packets[w][i] = hpkt[i];
            }
            mat = packets[w][0];
            *(int32_t *)(racer + 0x150 + w * 4) = mat;
            if (mat >= 0x0a && mat < 0x14) {
                *(int32_t *)(racer + 0x274) = 1;
            } else if (mat >= 0 && mat < 0x0a && above_margin == 0) {
                *(int32_t *)(racer + 0x274) = 0;
            }
            ground -= wheel_heights[w];
        }
    }

    if (packets[0][0] < 0 && packets[1][0] < 0 && packets[2][0] < 0 && packets[3][0] < 0) {
        impact = 1;
    }

    racer = g_pGameRacerStates + racer_off;
    for (w = 0; w < 4; ++w) {
        if (packets[w][0] < 0) {
            const int32_t *prev = (const int32_t *)(racer + 0x170 + w * 64);
            for (i = 0; i < 16; ++i) {
                packets[w][i] = prev[i];
            }
        }
    }

    for (w = 0; w < 4; ++w) {
        fallback_heights[w] = wheel_heights[w];
    }
    {
        double susp_limit = *(double *)(racer + 0x118) * g_physicsHalf + g_physicsSuspensionBias;
        for (w = 0; w < 4; ++w) {
            int32_t delta = abs((int32_t)(-(*(double *)(racer + 0x120) + wheel_heights[w])));
            if ((double)delta >= susp_limit || packets[w][0] >= 0x50) {
                fallback_heights[w] = *(double *)(racer + 0x20) - *(double *)(racer + 0x120);
                miss_count += 1;
            }
        }
    }
    if (miss_count > 0 && miss_count < 4) {
        ground = 0.0;
        side_a = 0.0;
        side_b = 0.0;
        diag_a = 0.0;
        diag_b = 0.0;
        for (w = 0; w < 4; ++w) {
            wheel_heights[w] = fallback_heights[w];
            ground -= wheel_heights[w];
            if (w > 1) {
                side_b += wheel_heights[w];
            } else {
                side_a += wheel_heights[w];
            }
            if (w == 0 || w == 3) {
                diag_a += wheel_heights[w];
            } else {
                diag_b += wheel_heights[w];
            }
        }
    }

    {
        double avg_ground = ground * g_physicsQuarter;
        if (avg_ground >= g_physicsMaximumGround || avg_ground < g_physicsMinimumGround) {
            g_CameraShakeActive = 0;
        }
    }

    {
        int32_t mat0 = *(int32_t *)(racer + 0x150);
        int32_t mat1 = *(int32_t *)(racer + 0x154);
        int32_t mat2 = *(int32_t *)(racer + 0x158);
        int32_t mat3 = *(int32_t *)(racer + 0x15c);
        if (mat0 >= 0 && mat0 < 0x1e &&
            mat1 >= 0 && mat1 < 0x1e &&
            mat2 >= 0 && mat2 < 0x1e &&
            mat3 >= 0 && mat3 < 0x1e) {
            double avg_grip = (g_physicsGroundGrip[mat3] + g_physicsGroundGrip[mat2] +
                               g_physicsGroundGrip[mat0] + g_physicsGroundGrip[mat1]) * g_physicsQuarter;
            int32_t model_id;
            *(double *)(racer + 0x148) = avg_grip;
            player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
            cam = g_pVehicleCameraStates + (uint32_t)racer_index * 0x1d0u;
            model_id = *(int32_t *)player;
            if (*(int32_t *)(player + 4) != 1) {
                double model_grip = g_physicsModelGrip[model_id];
                *(double *)(cam + 0xc4) = avg_grip * model_grip;
                *(double *)(cam + 0xcc) = (model_grip * avg_grip) * ((const double *)&g_raceGhostStyleScores)[g_raceTrackStyle563CE8];
            } else {
                double base_grip = g_physicsModelGrip[11];
                int32_t ai_idx = g_raceAiModelRankIndex[model_id] + g_raceTrackStyle563CE8 * 11;
                *(double *)(cam + 0xc4) = avg_grip * base_grip;
                *(double *)(cam + 0xcc) = (g_physicsAiGrip[ai_idx] * avg_grip) * base_grip;
            }
        }
    }

    for (w = 0; w < 4; ++w) {
        for (i = 0; i < 16; ++i) {
            *(int32_t *)(g_pGameRacerStates + racer_off + 0x170 + (w * 16 + i) * 4) = packets[w][i];
        }
    }

    if (supported_wheels > 0) {
        ground = ground / (double)supported_wheels;
    } else {
        ground = (double)packets[0][5];
    }

    racer = g_pGameRacerStates + racer_off;
    {
        double target_roll, target_pitch;
        if (*(int32_t *)(racer + 0x270) == 0) {
            double denom = (double)(*(int32_t *)(racer + 0x5fc) + 1);
            double span_x = fabs((*(double *)(racer + 0x2fc) - *(double *)(racer + 0x314)) * *(double *)(racer + 0x5cc)) / denom;
            double span_z = fabs((*(double *)(racer + 0x31c) - *(double *)(racer + 0x324)) * *(double *)(racer + 0x5cc)) / denom;
            double sin_pitch = ((side_b * g_physicsHalf) - (side_a * g_physicsHalf)) / span_x;
            double sin_roll;
            if (sin_pitch >= g_physicsAsinMaximum) sin_pitch = g_physicsAsinMaximum;
            if (sin_pitch < g_physicsAsinMinimum) sin_pitch = g_physicsAsinMinimum;
            target_pitch = asin(sin_pitch);
            if (target_pitch - *(double *)(racer + 0x110) >= g_physicsAngleStep) {
                target_pitch = *(double *)(racer + 0x110) + g_physicsAngleStep;
            }
            if (target_pitch - *(double *)(racer + 0x110) < g_physicsNegativeAngleStep) {
                target_pitch = *(double *)(racer + 0x110) - g_physicsAngleStep;
            }

            sin_roll = ((diag_a * g_physicsHalf) - (diag_b * g_physicsHalf)) / span_z;
            if (sin_roll >= g_physicsAsinMaximum) sin_roll = g_physicsAsinMaximum;
            if (sin_roll < g_physicsAsinMinimum) sin_roll = g_physicsAsinMinimum;
            target_roll = asin(sin_roll * g_physicsAirTurnScale);
            if (target_roll - *(double *)(racer + 0x108) >= g_physicsAngleStep) {
                target_roll = *(double *)(racer + 0x108) + g_physicsAngleStep;
            }
            if (target_roll - *(double *)(racer + 0x108) < g_physicsNegativeAngleStep) {
                target_roll = *(double *)(racer + 0x108) - g_physicsAngleStep;
            }
        } else {
            target_roll = *(double *)(racer + 0x108);
            target_pitch = *(double *)(racer + 0x110);
        }

        *(double *)(racer + 0x128) = *(double *)(racer + 0x120);
        *(double *)(racer + 0x120) = ground;
        if ((*(int32_t *)(racer + 0x5fc) == 1 && *(int32_t *)(racer + 0x600) == 0) ||
            (*(int32_t *)(racer + 0x5fc) == 0 && *(int32_t *)(racer + 0x600) == 1)) {
            *(double *)(racer + 0x128) = ground;
        }
        *(int32_t *)(racer + 0x600) = *(int32_t *)(racer + 0x5fc);

        if (*(int32_t *)(racer + 0x270) == 0 && *(int32_t *)(racer + 0x554) == 0) {
            *(double *)(racer + 0x108) = target_roll;
            *(double *)(racer + 0x110) = target_pitch;
        } else if (*(int32_t *)(racer + 0x554) > 0) {
            *(int32_t *)(racer + 0x554) += 1;
            *(double *)(racer + 0x110) = fmod((double)*(int32_t *)(racer + 0x554) * g_physicsSpinStep, g_physicsTurn);
            if (*(int32_t *)(racer + 0x554) > 0x50) {
                *(double *)(racer + 0x584) = *(double *)(racer + 0x108) * g_physicsDegrees * g_physicsDegreesTenths;
                *(double *)(racer + 0x58c) = 0.0;
                *(double *)(racer + 0x110) = 0.0;
                *(int32_t *)(racer + 0x554) = 0;
            }
        } else if (*(double *)(racer + 0x110) < g_physicsRollLimit) {
            *(double *)(racer + 0x110) += *(double *)(racer + 0x130);
        }
    }

    if (impact > 0) {
        racer = g_pGameRacerStates + racer_off;
        if (impact == 1) {
            *(int32_t *)(racer + 0x354) = 1;
            ps[0] = 3;
            ps[1] = (int32_t)(*(double *)(racer + 0x48) * g_physicsFixedScale);
            ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_physicsFixedScale);
            ps[3] = (int32_t)(*(double *)(racer + 0x50) * g_physicsFixedScale);
            ps[4] = racer_index;
            ps[5] = 0;
            ps[6] = 0x50;
            ps[7] = 1;
            Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        } else if (impact == 2 || impact == 3) {
            if (impact == 2) {
                *(int32_t *)(racer + 0x358) = 1;
                ps[0] = 7;
            } else {
                *(int32_t *)(racer + 0x35c) = 1;
                ps[0] = 0x0a;
            }
            ps[1] = (int32_t)(*(double *)(racer + 0x48) * g_physicsFixedScale);
            ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_physicsFixedScale);
            ps[3] = (int32_t)(*(double *)(racer + 0x50) * g_physicsFixedScale);
            ps[4] = racer_index;
            ps[5] = 0;
            ps[6] = 0x50;
            Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        }
    }

    if (terrain_event > 0) {
        racer = g_pGameRacerStates + racer_off;
        if (terrain_event == 1 && *(int32_t *)(racer + 0x270) == 0 && *(int32_t *)(racer + 0x554) == 0) {
            volatile double up_r;
            *(int32_t *)(racer + 0x554) = 1;
            *(double *)(racer + 0x20) -= g_physicsCrashLoss;
            if (*(double *)(racer + 0x20) < g_physicsMinimumSpeed) {
                *(double *)(racer + 0x20) = g_physicsMinimumSpeed;
            }
            ps[0] = 5;
            ps[1] = (int32_t)(*(double *)(racer + 0x00) * g_physicsFixedScale);
            ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_physicsFixedScale);
            ps[3] = (int32_t)(*(double *)(racer + 0x10) * g_physicsFixedScale);
            ps[4] = (int32_t)((Random_GetUnitFloat() * g_physicsImpactRangeFour - g_physicsTwo) * g_physicsFixedScale);
            up_r = Random_GetUnitFloat() * g_physicsThree;
            ps[5] = (int32_t)((up_r + g_physicsThree) * g_physicsFixedScale);
            ps[6] = (int32_t)((Random_GetUnitFloat() * g_physicsImpactRangeFour - g_physicsTwo) * g_physicsFixedScale);
            ps[7] = 0x400;
            ps[8] = (int32_t)0xfffffe34u;
            ps[9] = 0;
            ps[10] = 0;
            ps[11] = 0;
            ps[12] = (int32_t)((Random_GetUnitFloat() * g_physicsSuspensionBias - g_physicsRayHeight) * g_physicsFixedScale);
            ps[13] = (int32_t)((Random_GetUnitFloat() * g_physicsSuspensionBias - g_physicsRayHeight) * g_physicsFixedScale);
            ps[14] = (int32_t)((Random_GetUnitFloat() * g_physicsSuspensionBias - g_physicsRayHeight) * g_physicsFixedScale);
            ps[15] = 0;
            ps[16] = 1;
            ps[17] = 0;
            ps[18] = 0;
            ps[19] = 0x1e;
            Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        }

        racer = g_pGameRacerStates + racer_off;
        if (terrain_event == 2 &&
            *(int32_t *)(racer + 0x270) == 0 &&
            fabs(*(double *)(racer + 0x08) - *(double *)(racer + 0x120)) < g_physicsRayHeight) {
            *(double *)(racer + 0x20) += Random_GetUnitFloat() * g_physicsNegativeThree - g_physicsParticleBias;
            cam = g_pVehicleCameraStates + (uint32_t)racer_index * 0x1d0u;
            *(double *)(cam + 0x30) += Random_GetUnitFloat() * g_physicsParticleReverse - g_physicsParticleSecondBias;
            *(int32_t *)(racer + 0x270) = 1;
            if (*(double *)(racer + 0x20) < g_physicsMinimumSpeed) {
                *(double *)(racer + 0x20) = g_physicsMinimumSpeed;
            }
            if (g_physicsTransformSoundCooldown == 0) {
                float sz = (float)(int32_t)*(double *)(racer + 0x10);
                float sx = (float)(int32_t)*(double *)(racer + 0x00);
                Race_PlaySpatialSound(1, 0, 8, 0, 0x10000, 0x55f0, 0, sx, sz);
                g_physicsTransformSoundCooldown = 0x0f;
            }
        }

        racer = g_pGameRacerStates + racer_off;
        if ((terrain_event == 3 && *(int32_t *)(racer + 0x558) == 0) ||
            (*(int32_t *)(racer + 0x55c) == 0 && *(int32_t *)(racer + 0x560) == 1)) {
            *(int32_t *)(racer + 0x55c) = 1;
            player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
            if (!(*(int32_t *)(player + 4) == 2 && racer_index != 0)) {
                *(int32_t *)(racer + 0x560) = 1;
            }
            *(int32_t *)(racer + 0x558) = 1;
            Race_ResetVehicleMesh(racer_index);
        }
    }

    if (g_physicsTransformSoundCooldown > 0) {
        g_physicsTransformSoundCooldown -= 1;
    }

    racer = g_pGameRacerStates + racer_off;
    if (*(int32_t *)(racer + 0x558) > 0) {
        *(int32_t *)(racer + 0x558) += 1;
        if (*(int32_t *)(racer + 0x558) >= 0xc8 ||
            (*(int32_t *)(racer + 0x55c) == 1 && *(int32_t *)(racer + 0x560) == 0)) {
            int32_t blocked = 0, other;
            for (other = 0; other < g_NumRacers; ++other) {
                const uint8_t *o = g_pGameRacerStates + (uint32_t)other * 0x484cu;
                if (fabs(*(double *)(racer + 0x00) - *(double *)(o + 0x00)) < g_physicsContactRange &&
                    fabs(*(double *)(racer + 0x10) - *(double *)(o + 0x10)) < g_physicsContactRange &&
                    other != racer_index) {
                    blocked = 1;
                    break;
                }
            }
            if (blocked) {
                *(int32_t *)(racer + 0x558) = 0xc8;
            } else {
                int32_t car_id, wheel;
                uint32_t option_a;
                volatile int32_t *dst;
                float sz, sx;

                *(int32_t *)(racer + 0x55c) = 0;
                player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
                if (!(*(int32_t *)(player + 4) == 2 && racer_index != 0)) {
                    *(int32_t *)(racer + 0x560) = 0;
                }
                car_id = *(int32_t *)player;
                option_a = ((uint32_t)racer_index & 0xffff0000u) | ((uint32_t)(racer_index + 0x64) & 0xffffu);
                if (Lisa_SetDynamicObjectMesh(
                        g_pRaceCarDescriptors5DB02C + racer_index,
                        g_ghostCarModels5DB000[car_id],
                        (void *)1,
                        option_a,
                        0,
                        (uint32_t)-1,
                        0) != 0) {
                    Log_Printf(g_raceRoadResetMeshError);
                    exit(1);
                }

                dst = (volatile int32_t *)(g_raceWheelGeometryScratch + (uint32_t)racer_index * 0x2080u + 8);
                for (wheel = 0; wheel < 4; ++wheel) {
                    int32_t cid = *(int32_t *)player;
                    int32_t vcount_w = g_pRaceWheelModelGeometry563DA4[cid * 4 + wheel].vertex_count;
                    const int32_t *src = (const int32_t *)((const uint8_t *)g_ghostWheelModels552E60[cid][wheel] + 8);
                    int32_t v;
                    for (v = 0; v < vcount_w; ++v) {
                        int32_t c2 = *(int32_t *)player;
                        dst[v * 3 + 0] = g_ghostWheelOffsetX5533B0[c2][wheel] + src[v * 3 + 0];
                        dst[v * 3 + 1] = src[v * 3 + 1];
                        dst[v * 3 + 2] = g_ghostWheelOffsetZ553300[c2][wheel] + src[v * 3 + 2];
                    }
                    dst += 0x820 / 4;
                }

                racer = g_pGameRacerStates + racer_off;
                *(int32_t *)(racer + 0x558) = 0;
                if (*(int32_t *)(racer + 0x270) == 0) {
                    *(double *)(racer + 0x20) -= g_physicsLandingLoss;
                }
                sz = (float)(int32_t)*(double *)(racer + 0x10);
                sx = (float)(int32_t)*(double *)(racer + 0x00);
                Race_PlaySpatialSound(0, 2, 7, 0, 0x10000, 0x55f0, 0, sx, sz);
            }
        }

        if ((int32_t)(Random_GetUnitFloat() * g_physicsLandingLoss) == 0) {
            volatile double rot_r, size_r;
            racer = g_pGameRacerStates + racer_off;
            ps[0] = 1;
            ps[1] = (int32_t)((Random_GetUnitFloat() * g_physicsRayHeight + *(double *)(racer + 0x00) - g_physicsWheelScale) * g_physicsFixedScale);
            ps[2] = (int32_t)((*(double *)(racer + 0x08) + g_physicsDegreesTenths) * g_physicsFixedScale);
            ps[3] = (int32_t)((Random_GetUnitFloat() * g_physicsRayHeight + *(double *)(racer + 0x10) - g_physicsWheelScale) * g_physicsFixedScale);
            ps[4] = (int32_t)((Random_GetUnitFloat() - g_physicsHalf) * g_physicsFixedScale);
            ps[5] = (int32_t)((Random_GetUnitFloat() + g_physicsOne) * g_physicsFixedScale);
            ps[6] = (int32_t)((Random_GetUnitFloat() - g_physicsHalf) * g_physicsFixedScale);
            ps[7] = 0x400;
            ps[8] = 0;
            ps[9] = 5;
            ps[10] = 0xc00;
            ps[11] = 0x66;
            rot_r = Random_GetUnitFloat() * g_physicsParticleVerticalScale;
            ps[12] = (int32_t)((rot_r + g_physicsParticleVerticalScale) * g_physicsFixedScale);
            size_r = Random_GetUnitFloat() * g_physicsThree;
            ps[13] = (int32_t)((size_r + g_physicsThree) * g_physicsFixedScale);
            ps[14] = (int32_t)g_raceSmokeFrames;
            ps[15] = 0;
            ps[16] = 0;
            ps[17] = 0;
            ps[18] = 0;
            ps[19] = 0;
            ps[20] = 0;
            ps[21] = 0;
            ps[22] = 0x32;
            Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        }
    }

    if (g_raceNetworkState[0] != 2) {
        racer = g_pGameRacerStates + racer_off;
        if (impact > 0) {
            *(int32_t *)(racer + 0x4844) = -impact;
        } else if (terrain_event > 0) {
            *(int32_t *)(racer + 0x4844) = terrain_event;
        }
    }
}
