/* Complete accumulator-driven contact/integration coordinator; original filename unknown. */
#include "race_collision_coordinator.h"
#include "race.h"
#include "race_physics_tick.h"
#include "race_vehicle_contacts.h"
#include "race_collision_math.h"
#include "race_vertical_body.h"
#include "race_dynamics_leaves.h"
#include "race_elimination.h"
#include "race_dynamics.h"
#include "race_collision_capture.h"
#include "race_road_reset.h"
#include "race_gear_selection.h"
#include "race_ai_control.h"
#include "race_vehicle_control_sink.h"
#include "math3d.h"
#include "crt_float_to_integer.h"
#include <math.h>
extern volatile int32_t g_ActiveVehicleIndex;
extern int32_t g_NumRacers;
extern volatile double g_RaceTimer;
extern volatile double g_RaceTimer_P2;
extern int32_t * volatile g_TrackSegmentTable;
extern volatile int32_t g_gameMode;
extern LisaCamera * volatile g_lisaCamera;
extern volatile int32_t g_lisaVisibilityRegion;
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern void *g_pTrackRoadSequence;
extern uint8_t * volatile g_pVehicleCameraStates;
extern uint8_t * volatile g_pVehicleConfigs;
extern volatile int32_t g_raceNetworkState[3];
extern volatile uint32_t g_physicsStepToggle;
extern volatile uint32_t g_physicsStepRacerCursor;
extern volatile uint32_t g_physicsStepAccumulator[2];
extern volatile int32_t g_ghostDisabledFlag;
const double g_coordinatorStep=0.5;
const double g_coordinatorSpeedScale=0.004545454545454545;
const double g_coordinatorScaleBase=1.0;
const double g_coordinatorContactVolumeScale=8192.0;
const double g_coordinatorContactVolumeBase=4096.0;
const double g_coordinatorLowGripThreshold=0.4;
const double g_coordinatorAirborneMargin=30.0;
const double g_coordinatorPairRange=200.0;
const double g_coordinatorPairHeight=70.0;
const double g_coordinatorTransformRange=25.0;
const double g_coordinatorImpactThreshold=15.0;
const double g_coordinatorPairVolumeScale=400.0;
const double g_coordinatorVisibilityTimerLimit=120.0;
const double g_coordinatorCameraHeight=500.0;
const double g_coordinatorClearanceCacheDistance=150.0;
const double g_coordinatorSceneryImpactThreshold=5.0;
const double g_coordinatorSceneryVolumeScale=2500.0;
const double g_coordinatorPositionScale=21.76;
const double g_coordinatorSpeedDisplayScale=3.6;
const double g_coordinatorAiTimerLimit=170.0;
const double g_coordinatorGhostTimerSentinel=-1.0;

/* @original Race_StepPhysicsFrame (IGN_WIN.EXE @ 0x00422680, original source unknown)
 * Pure C accumulator-driven contact, integration, standings, AI, and ghost coordinator.
 */
void Race_StepPhysicsFrame(double elapsed_units)
{
    double accum = *(volatile double *)g_physicsStepAccumulator + elapsed_units;
    *(volatile double *)g_physicsStepAccumulator = accum;
    if (!(accum > g_coordinatorStep)) {
        return;
    }

    do {
        int32_t i, j;

        /* Pass 1: per-racer scale, physics/contact tick, sound, integration, and transform. */
        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            uint8_t *player = g_pGamePlayers + (uint32_t)i * 0x4cu;
            uint8_t *cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            int32_t player_kind;
            int32_t is_remote;
            double gravity_scale;

            *(double *)(racer + 0x5cc) = *(double *)(racer + 0x118) * g_coordinatorSpeedScale + g_coordinatorScaleBase;
            if (*(int32_t *)(racer + 0x354) != 0 ||
                *(int32_t *)(racer + 0x358) != 0 ||
                *(int32_t *)(racer + 0x35c) != 0 ||
                *(int32_t *)(racer + 0x350) != 0) {
                continue;
            }

            player_kind = *(int32_t *)(player + 4);
            is_remote = ((player_kind == 2 && i != 0) ||
                         (player_kind == 1 && g_raceNetworkState[0] == 4));
            if (is_remote) {
                Race_ResolveVehicleContacts(i, *(int32_t *)(racer + 0x4844));
            } else {
                Race_UpdateVehiclePhysics(i);
            }

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            if (*(int32_t *)(racer + 0x278) > 0) {
                if (*(int32_t *)(racer + 0x278) == 1) {
                    int32_t vol = (int32_t)(fabs(*(double *)(racer + 0x20) * g_coordinatorContactVolumeScale) +
                                            g_coordinatorContactVolumeBase);
                    float sz, sx;
                    if (vol > 0x10000) {
                        vol = 0x10000;
                    }
                    sz = (float)(int32_t)*(double *)(racer + 0x10);
                    sx = (float)(int32_t)*(double *)(racer + 0x00);
                    Race_PlaySpatialSound(0, 2, 9, 0, vol, 0x55f0, 0, sx, sz);
                }
                racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                *(int32_t *)(racer + 0x278) += 1;
                if (*(int32_t *)(racer + 0x278) > 4) {
                    *(int32_t *)(racer + 0x278) = 0;
                }
            }

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            *(double *)(cam + 0xb4) = *(double *)(racer + 0x110);
            *(double *)(cam + 0xbc) = *(double *)(racer + 0x108);
            gravity_scale = (*(double *)(racer + 0x148) > g_coordinatorLowGripThreshold) ? 1.0 : 4.0;

            player = g_pGamePlayers + (uint32_t)i * 0x4cu;
            player_kind = *(int32_t *)(player + 4);
            is_remote = ((player_kind == 2 && i != 0) ||
                         (player_kind == 1 && g_raceNetworkState[0] == 4));
            if (is_remote) {
                if (*(int32_t *)(racer + 0x528) == 0) {
                    Race_UpdateCameraTracking(i);
                    Race_HandleVehicleLanding(i);
                }
            } else {
                Race_IntegrateVehicleDynamics((RaceCollisionMathState *)cam, *(int32_t *)(racer + 0x270), gravity_scale);
                Race_IntegrateVerticalBody(i);
                if (g_raceNetworkState[0] != 2) {
                    Race_ClampBodyAcceleration(i);
                }
            }

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            if (*(double *)(racer + 0x120) + g_coordinatorAirborneMargin < *(double *)(racer + 0x08)) {
                *(int32_t *)(racer + 0x270) = 1;
            }

            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            Race_TransformFourPoints((RaceDynamicsCameraView *)cam, *(double *)(racer + 0x5cc));
        }

        Race_RecalculateStandings();
        if (g_gameMode == 3) {
            Race_UpdateElimination();
        }
        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            *(int32_t *)(racer + 0x4848) = 0;
        }

        /* Pass 2: unordered racer pair collision checks, wreck triggers, and impact sound. */
        for (i = 0; i < g_NumRacers - 1; ++i) {
            for (j = i + 1; j < g_NumRacers; ++j) {
                uint8_t *r1 = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                uint8_t *r2 = g_pGameRacerStates + (uint32_t)j * 0x484cu;
                uint8_t *c1, *c2;
                double dx, dz, dy;

                dx = fabs(*(double *)(r1 + 0x00) - *(double *)(r2 + 0x00));
                if (!(dx < g_coordinatorPairRange)) {
                    continue;
                }
                dz = fabs(*(double *)(r1 + 0x10) - *(double *)(r2 + 0x10));
                if (!(dz < g_coordinatorPairRange)) {
                    continue;
                }
                if (*(int32_t *)(r1 + 0x354) != 0 || *(int32_t *)(r1 + 0x358) != 0 ||
                    *(int32_t *)(r1 + 0x35c) != 0 || *(int32_t *)(r2 + 0x354) != 0 ||
                    *(int32_t *)(r2 + 0x358) != 0 || *(int32_t *)(r2 + 0x35c) != 0 ||
                    *(int32_t *)(r1 + 0x350) != 0 || *(int32_t *)(r2 + 0x350) != 0 ||
                    *(int32_t *)(r1 + 0x558) != 0 || *(int32_t *)(r2 + 0x558) != 0) {
                    continue;
                }
                dy = fabs(*(double *)(r1 + 0x08) - *(double *)(r2 + 0x08));
                if (!(dy < g_coordinatorPairHeight)) {
                    continue;
                }

                if (fabs(*(double *)(r1 + 0x00) - *(double *)(r2 + 0x00)) < g_coordinatorTransformRange &&
                    dz < g_coordinatorTransformRange) {
                    int32_t victim;
                    uint8_t *vr, *vp;
                    if (*(double *)(r1 + 0x20) < *(double *)(r2 + 0x20)) {
                        victim = i;
                        vr = r1;
                        vp = g_pGamePlayers + (uint32_t)i * 0x4cu;
                    } else {
                        victim = j;
                        vr = r2;
                        vp = g_pGamePlayers + (uint32_t)j * 0x4cu;
                    }
                    *(int32_t *)(vr + 0x558) = 1;
                    *(int32_t *)(vr + 0x55c) = 1;
                    if (!(*(int32_t *)(vp + 4) == 2 && victim != 0)) {
                        *(int32_t *)(vr + 0x560) = 1;
                    }
                    Race_ResetVehicleMesh(victim);
                }

                c1 = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
                c2 = g_pVehicleCameraStates + (uint32_t)j * 0x1d0u;
                if (Race_FindVehiclePairContacts((RaceCollisionMathState *)c1, (RaceCollisionMathState *)c2) == 1) {
                    double avg_impact;
                    int32_t vol;
                    float sz, sx;

                    c1 = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
                    c2 = g_pVehicleCameraStates + (uint32_t)j * 0x1d0u;
                    avg_impact = (*(double *)(c1 + 0x1b8) + *(double *)(c2 + 0x1b8)) * g_coordinatorStep;
                    if (avg_impact >= g_coordinatorImpactThreshold) {
                        Race_CaptureImpactParticles(i, j);
                    }
                    c1 = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
                    c2 = g_pVehicleCameraStates + (uint32_t)j * 0x1d0u;
                    vol = (int32_t)fabs((*(double *)(c1 + 0x1b8) + *(double *)(c2 + 0x1b8)) *
                                        g_coordinatorPairVolumeScale);
                    if (vol > 0x10000) {
                        vol = 0x10000;
                    }
                    r1 = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                    sz = (float)(int32_t)*(double *)(r1 + 0x10);
                    sx = (float)(int32_t)*(double *)(r1 + 0x00);
                    Race_PlaySpatialSound(0, 2, 3, 0, vol, 0x55f0, 0, sx, sz);
                }
            }
        }

        /* Pass 3: flagged scenery contacts, visibility lookup, cached clearance segments. */
        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            uint8_t *player = g_pGamePlayers + (uint32_t)i * 0x4cu;
            uint8_t *cfg = g_pVehicleConfigs + (uint32_t)i * 0xc8u;
            uint8_t *cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            int32_t seg_count = 0;

            if (*(int32_t *)(racer + 0x57c) != 1) {
                continue;
            }

            if (*(int32_t *)(racer + 0x354) == 0 &&
                *(int32_t *)(racer + 0x358) == 0 &&
                *(int32_t *)(racer + 0x35c) == 0 &&
                *(int32_t *)(racer + 0x350) == 0 &&
                !(*(int32_t *)(player + 4) == 2 && i != 0) &&
                !(*(int32_t *)(player + 4) == 1 && g_raceNetworkState[0] == 4)) {
                int32_t spline = *(int32_t *)(racer + 0x364);
                const uint8_t *seq = (const uint8_t *)g_pTrackRoadSequence;
                int32_t section;
                uint8_t *lisa_cam;

                if (spline >= 0) {
                    section = *(const int32_t *)(seq + spline * 24);
                } else {
                    section = *(const int32_t *)(seq + (-spline) * 24 + 0x0c);
                }
                if (g_RaceTimer < g_coordinatorVisibilityTimerLimit) {
                    g_lisaVisibilityRegion = g_TrackSegmentTable[section * 3];
                } else {
                    g_lisaVisibilityRegion = 0;
                }

                lisa_cam = (uint8_t *)g_lisaCamera;
                *(int32_t *)(lisa_cam + 0x38) = 0;
                *(double *)(lisa_cam + 0x00) = *(double *)(racer + 0x00);
                *(double *)(lisa_cam + 0x08) = *(double *)(racer + 0x08) + g_coordinatorCameraHeight;
                *(double *)(lisa_cam + 0x10) = *(double *)(racer + 0x10);
                *(double *)(lisa_cam + 0x18) = 850.0;
                *(double *)(lisa_cam + 0x20) = 0.0;
                *(double *)(lisa_cam + 0x28) = 0.0;
                *(int32_t *)(lisa_cam + 0x7c) = 0;
                *(uint32_t *)(lisa_cam + 0x80) = *(const uint32_t *)(cfg + 0x58);
                *(uint32_t *)(lisa_cam + 0x84) = *(const uint32_t *)(cfg + 0x5c);
                *(int32_t *)(lisa_cam + 0x88) = (int32_t)*(const double *)(cfg + 0x60);

                Lisa_CollectOrthographicVisibleObjects();

                racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                if (!(fabs(*(double *)(racer + 0x00) - *(double *)(racer + 0x4834)) < g_coordinatorClearanceCacheDistance &&
                      fabs(*(double *)(racer + 0x10) - *(double *)(racer + 0x483c)) < g_coordinatorClearanceCacheDistance)) {
                    seg_count = Race_CollectClearanceEdges(
                        (volatile double *)(racer + 0x9b0),
                        (int32_t)*(double *)(racer + 0x00),
                        (int32_t)*(double *)(racer + 0x08),
                        (int32_t)*(double *)(racer + 0x10),
                        *(int32_t *)(racer + 0x274));
                    racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                    *(int32_t *)(racer + 0x4830) = seg_count;
                    *(double *)(racer + 0x4834) = *(double *)(racer + 0x00);
                    *(double *)(racer + 0x483c) = *(double *)(racer + 0x10);
                } else {
                    seg_count = *(int32_t *)(racer + 0x4830);
                }
            }

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            if (*(int32_t *)(racer + 0x35c) == 0) {
                cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
                Race_FindSegmentQuadContacts((RaceCollisionMathState *)cam,
                             (const RaceCollisionMathSegment *)(racer + 0x9b0),
                             seg_count);
            }

            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            if (*(double *)(cam + 0x1b8) >= g_coordinatorSceneryImpactThreshold) {
                int32_t vol = (int32_t)((*(double *)(cam + 0x1b8) - g_coordinatorSceneryImpactThreshold) *
                                        g_coordinatorSceneryVolumeScale);
                float sz, sx;
                if (vol > 0x10000) {
                    vol = 0x10000;
                }
                racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                sz = (float)(int32_t)*(double *)(racer + 0x10);
                sx = (float)(int32_t)*(double *)(racer + 0x00);
                Race_PlaySpatialSound(0, 2, 3, 0, vol, 0x55f0, 0, sx, sz);
            }

            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            *(double *)(cam + 0x1b8) = 0.0;
            *(int32_t *)(racer + 0x57c) = 0;
        }

        /* Pass 4: angle normalization, camera-to-world publish, motion angles, and AI/control. */
        for (i = 0; i < g_NumRacers; ++i) {
            uint8_t *racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            uint8_t *player = g_pGamePlayers + (uint32_t)i * 0x4cu;
            uint8_t *cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            double heading, ch, sh, rear_off, front_off;
            double nx_r, nz_r, nx_f, nz_f;

            if (*(int32_t *)(racer + 0x354) != 0 ||
                *(int32_t *)(racer + 0x358) != 0 ||
                *(int32_t *)(racer + 0x35c) != 0 ||
                *(int32_t *)(racer + 0x350) != 0) {
                continue;
            }

            *(double *)(racer + 0xf8) = Math_NormalizeAngleRadians(*(double *)(cam + 0x28));

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            *(double *)(racer + 0x30) = *(double *)(racer + 0x18);
            *(double *)(racer + 0x40) = *(double *)(racer + 0x28);
            *(double *)(racer + 0x18) = *(double *)(cam + 0x68) * g_coordinatorPositionScale - *(double *)(racer + 0x00);
            *(double *)(racer + 0x28) = *(double *)(cam + 0x70) * g_coordinatorPositionScale - *(double *)(racer + 0x10);
            *(double *)(racer + 0x00) = *(double *)(cam + 0x68) * g_coordinatorPositionScale;
            *(double *)(racer + 0x10) = *(double *)(cam + 0x70) * g_coordinatorPositionScale;

            rear_off = (double)*(int32_t *)(racer + 0x5b0);
            front_off = (double)*(int32_t *)(racer + 0x5ac);
            heading = *(double *)(racer + 0xf8);
            ch = cos(heading);
            sh = sin(heading);
            nx_r = *(double *)(racer + 0x00) - rear_off * ch;
            nz_r = *(double *)(racer + 0x10) - rear_off * sh;
            nx_f = *(double *)(racer + 0x00) + front_off * ch;
            nz_f = *(double *)(racer + 0x10) + front_off * sh;
            *(double *)(racer + 0x58) = nx_r - *(double *)(racer + 0x48);
            *(double *)(racer + 0x60) = nz_r - *(double *)(racer + 0x50);
            *(double *)(racer + 0x78) = nx_f - *(double *)(racer + 0x68);
            *(double *)(racer + 0x80) = nz_f - *(double *)(racer + 0x70);
            *(double *)(racer + 0x48) = nx_r;
            *(double *)(racer + 0x50) = nz_r;
            *(double *)(racer + 0x68) = nx_f;
            *(double *)(racer + 0x70) = nz_f;

            if (*(int32_t *)(racer + 0x2f8) > 0) {
                *(int32_t *)(racer + 0x2f8) -= 1;
            }

            if (*(double *)(racer + 0x28) == 0.0 && *(double *)(racer + 0x18) == 0.0) {
                *(double *)(racer + 0x100) = 0.0;
            } else {
                *(double *)(racer + 0x100) = atan2(*(double *)(racer + 0x28), *(double *)(racer + 0x18));
            }

            cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
            *(double *)(racer + 0x118) = fabs(*(double *)(cam + 0x98) * g_coordinatorSpeedDisplayScale);

            if (*(double *)(racer + 0x60) == 0.0 && *(double *)(racer + 0x58) == 0.0) {
                *(double *)(racer + 0x88) = 0.0;
            } else {
                *(double *)(racer + 0x88) = atan2(*(double *)(racer + 0x60), *(double *)(racer + 0x58));
            }

            if (g_raceNetworkState[0] == 2 ||
                (g_raceNetworkState[0] == 3 && *(int32_t *)(player + 4) == 1) ||
                i == 0) {
                *(double *)(racer + 0x90) = Math_WrapRange(
                    *(double *)(racer + 0x88) - *(double *)(racer + 0xf8), 6.2831853071796);
            }

            racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
            if (*(double *)(racer + 0x80) == 0.0 && *(double *)(racer + 0x78) == 0.0) {
                *(double *)(racer + 0x98) = 0.0;
            } else {
                *(double *)(racer + 0x98) = atan2(*(double *)(racer + 0x80), *(double *)(racer + 0x78));
            }

            if (g_raceNetworkState[0] == 2 ||
                (g_raceNetworkState[0] == 3 && *(int32_t *)(player + 4) == 1) ||
                i == 0) {
                cam = g_pVehicleCameraStates + (uint32_t)i * 0x1d0u;
                *(double *)(racer + 0xa0) = Math_WrapRange(
                    *(double *)(racer + 0x98) - (*(double *)(cam + 0xac) + *(double *)(racer + 0xf8)),
                    6.2831853071796);
            }

            if (g_physicsStepToggle == 1) {
                player = g_pGamePlayers + (uint32_t)i * 0x4cu;
                racer = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                if (*(int32_t *)(player + 4) == 1 || *(int32_t *)(racer + 0x604) == 1) {
                    g_ActiveVehicleIndex = i;
                    if (g_raceNetworkState[0] == 2 || g_raceNetworkState[0] == 3) {
                        if ((*(int32_t *)(player + 0x0c) == 1 && *(int32_t *)(racer + 0x27c) != 0) ||
                            *(int32_t *)(racer + 0x604) == 1) {
                            Race_SelectAutomaticGear(i);
                        }
                        if (g_physicsStepRacerCursor == (uint32_t)i &&
                            (g_RaceTimer_P2 < 0.0 || g_RaceTimer_P2 > g_coordinatorAiTimerLimit)) {
                            Race_UpdateAiController((int8_t)i);
                        } else {
                            Race_ApplyVehicleControlSink(0x1f02, 0, 0, 0);
                        }
                    }
                }
            }
        }

        if (g_physicsStepToggle == 0) {
            g_physicsStepRacerCursor += 1;
            if ((int32_t)g_physicsStepRacerCursor >= g_NumRacers) {
                g_physicsStepRacerCursor = 0;
            }
        }

        if (g_gameMode == 2 &&
            !(g_RaceTimer_P2 != g_coordinatorGhostTimerSentinel) &&
            g_ghostDisabledFlag == 0) {
            Race_CaptureGhostFrame();
        }

        accum = *(volatile double *)g_physicsStepAccumulator - g_coordinatorStep;
        g_physicsStepToggle ^= 1;
        *(volatile double *)g_physicsStepAccumulator = accum;
    } while (accum > g_coordinatorStep);
}
