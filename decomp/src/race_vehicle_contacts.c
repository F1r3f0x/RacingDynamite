/* Complete four-wheel contact and event consumer; original filename unknown. */
#include "race_vehicle_contacts.h"
#include "race_physics_tick.h"
#include "race_dynamics.h"
#include "race_road_reset.h"
#include "race_vehicle_object_update.h"
#include "race_vehicle_wreck.h"
#include "race_ghost_motion.h"
#include "menu_spatial_raycast.h"
#include "random.h"
#include "log.h"
#include "crt_float_to_integer.h"
#include <math.h>
extern int32_t g_CinematicCameraAngleState;
extern volatile int32_t g_IsSplitScreen;
extern volatile double g_RaceTimer;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_gameMode527F6C;
extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern uint8_t * volatile g_pVehicleCameraStates;
extern volatile int32_t g_physicsTransformSoundCooldown;
extern volatile uint8_t g_raceChangedCarMeshScratch[];
extern volatile SceneryParticle g_raceParticleScratch;
extern volatile double g_raceTime553090;
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile uint32_t g_resetShake527F40[2];
extern volatile uint32_t g_resetWord5285D0;
extern volatile int32_t g_variable553280;
extern int32_t g_leaderDebounceTimer4949A8;
extern double g_physicsModelGrip[12], g_physicsGroundGrip[30], g_physicsAiGrip[44];
extern int32_t g_raceAiModelRankIndex[11];
extern int32_t g_raceSmokeFrames[18][4];
const double g_contactsRayHeight=50.0;
const double g_contactsSupportMargin=20.0;
const double g_contactsQuarter=0.25;
const double g_contactsFixedScale=1024.0;
const double g_contactsParticleRange=4.0;
const double g_contactsParticleBias=2.0;
const double g_contactsThree=3.0;
const double g_contactsParticleSpinRange=100.0;
const double g_contactsMeshScaleX=1.2;
const double g_contactsMeshScaleY=0.2;
const double g_contactsMeshScaleZ=1.6;
const double g_contactsSmokePeriod=6.0;
const double g_contactsSmokePositionBias=25.0;
const double g_contactsSmokeHeight=10.0;
const double g_contactsHalf=0.5;
const double g_contactsOne=1.0;
const double g_contactsSmokeRotation=150.0;

/* @original Race_ResolveVehicleContacts (IGN_WIN.EXE @ 0x00426B40, original source unknown)
 * Pure C four-wheel contact sampling, lap tracking, grip averaging, and vehicle event handler.
 */
void Race_ResolveVehicleContacts(int32_t racer_index, int32_t contact_event)
{
    uint32_t racer_off = (uint32_t)racer_index * 0x484cu;
    uint8_t *racer = g_pGameRacerStates + racer_off;
    uint8_t *player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
    uint8_t *cam = g_pVehicleCameraStates + (uint32_t)racer_index * 0x1d0u;
    int32_t packets[4][16];
    double wheel_heights[4];
    double neg_height_sum = 0.0;
    const volatile int32_t *pkt = 0;
    int32_t w, i, same_sec, changed = 0;
    int32_t mat0, mat1, mat2, mat3;
    volatile int32_t *ps = (volatile int32_t *)&g_raceParticleScratch;

    for (w = 0; w < 4; ++w) {
        *(int32_t *)(racer + 0x160 + w * 4) = *(int32_t *)(racer + 0x150 + w * 4);
        *(int32_t *)(racer + 0x150 + w * 4) = -1;
    }

    for (w = 0; w < 4; ++w) {
        double heading, ch, sh, lx, lz, scale, wx, wz;
        int32_t ry;

        racer = g_pGameRacerStates + racer_off;
        heading = *(double *)(racer + 0xf8);
        ch = cos(heading);
        sh = sin(heading);
        lx = *(double *)(racer + 0x2fc + w * 8);
        lz = *(double *)(racer + 0x31c + w * 8);
        scale = *(double *)(racer + 0x5cc);
        wx = (lx * ch - lz * sh) * scale + *(double *)(racer + 0x00);
        wz = (lz * ch + lx * sh) * scale + *(double *)(racer + 0x10);
        ry = (int32_t)(*(double *)(racer + 0x08) + g_contactsRayHeight);

        pkt = (const volatile int32_t *)Menu_RaycastSpatialGrid((int32_t)wx, ry, (int32_t)wz);

        if (w == 0 && g_resetWord5285D0 == 1) {
            const volatile RaceRoadResetGroundView *special;
            racer = g_pGameRacerStates + racer_off;
            special = Race_QueryGroundSurface(
                (int32_t)*(double *)(racer + 0x00),
                (int32_t)*(double *)(racer + 0x08),
                (int32_t)*(double *)(racer + 0x10),
                -1, 0x32);
            if (special->words[0] == 0x12d) {
                contact_event = 1;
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
        }

        if (pkt[14] != 0x2710) {
            racer = g_pGameRacerStates + racer_off;
            *(int32_t *)(racer + 0x370) = pkt[14];
        }

        {
            double nx = (double)pkt[1];
            double ny = (double)pkt[2];
            double nz = (double)pkt[3];
            double dx1 = (double)(pkt[7] - pkt[4]);
            double dy1 = (double)(pkt[8] - pkt[5]);
            double dz1 = (double)(pkt[9] - pkt[6]);
            double px = wx - (double)pkt[4];
            double pz = wz - (double)pkt[6];
            wheel_heights[w] = (nz * (dz1 - pz) + nx * (dx1 - px) + dy1 * ny) / ny + (double)pkt[5];
        }

        for (i = 0; i < 16; ++i) {
            packets[w][i] = pkt[i];
        }

        racer = g_pGameRacerStates + racer_off;
        *(int32_t *)(racer + 0x150 + w * 4) = packets[w][0];
        *(int32_t *)(racer + 0x5d8 + w * 4) = packets[w][0];
        neg_height_sum -= wheel_heights[w];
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

    *(int32_t *)(racer + 0x5fc) = 0;
    mat0 = *(int32_t *)(racer + 0x150);
    mat1 = *(int32_t *)(racer + 0x154);
    mat2 = *(int32_t *)(racer + 0x158);
    mat3 = *(int32_t *)(racer + 0x15c);
    if (mat0 >= 0 && mat0 < 0x1e &&
        mat1 >= 0 && mat1 < 0x1e &&
        mat2 >= 0 && mat2 < 0x1e &&
        mat3 >= 0 && mat3 < 0x1e) {
        double avg_grip = (g_physicsGroundGrip[mat2] + g_physicsGroundGrip[mat3] +
                           g_physicsGroundGrip[mat1] + g_physicsGroundGrip[mat0]) * g_contactsQuarter;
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

    for (w = 0; w < 4; ++w) {
        for (i = 0; i < 16; ++i) {
            *(int32_t *)(g_pGameRacerStates + racer_off + 0x170 + (w * 16 + i) * 4) = packets[w][i];
        }
    }

    racer = g_pGameRacerStates + racer_off;
    *(double *)(racer + 0x128) = *(double *)(racer + 0x120);
    *(double *)(racer + 0x120) = neg_height_sum * g_contactsQuarter;

    if (contact_event == -1) {
        *(int32_t *)(racer + 0x354) = 1;
        ps[0] = 3;
        ps[1] = (int32_t)(*(double *)(racer + 0x48) * g_contactsFixedScale);
        ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_contactsFixedScale);
        ps[3] = (int32_t)(*(double *)(racer + 0x50) * g_contactsFixedScale);
        ps[4] = racer_index;
        ps[5] = 0;
        ps[6] = 0x50;
        ps[7] = 1;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
    } else if (contact_event == -2 || contact_event == -3) {
        if (contact_event == -2) {
            *(int32_t *)(racer + 0x358) = 1;
            ps[0] = 7;
        } else {
            *(int32_t *)(racer + 0x35c) = 1;
            ps[0] = 0x0a;
        }
        ps[1] = (int32_t)(*(double *)(racer + 0x48) * g_contactsFixedScale);
        ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_contactsFixedScale);
        ps[3] = (int32_t)(*(double *)(racer + 0x50) * g_contactsFixedScale);
        ps[4] = racer_index;
        ps[5] = 0;
        ps[6] = 0x50;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
    }

    racer = g_pGameRacerStates + racer_off;
    if (contact_event == 1 && *(int32_t *)(racer + 0x270) == 0 && *(int32_t *)(racer + 0x554) == 0) {
        *(int32_t *)(racer + 0x554) = 1;
        ps[0] = 5;
        ps[1] = (int32_t)(*(double *)(racer + 0x00) * g_contactsFixedScale);
        ps[2] = (int32_t)(*(double *)(racer + 0x08) * g_contactsFixedScale);
        ps[3] = (int32_t)(*(double *)(racer + 0x10) * g_contactsFixedScale);
        ps[4] = (int32_t)((Random_GetUnitFloat() * g_contactsParticleRange - g_contactsParticleBias) * g_contactsFixedScale);
        {
            volatile double up_r = Random_GetUnitFloat() * g_contactsThree;
            ps[5] = (int32_t)((up_r + g_contactsThree) * g_contactsFixedScale);
        }
        ps[6] = (int32_t)((Random_GetUnitFloat() * g_contactsParticleRange - g_contactsParticleBias) * g_contactsFixedScale);
        ps[7] = 0x400;
        ps[8] = (int32_t)0xfffffe34u;
        ps[9] = 0;
        ps[10] = 0;
        ps[11] = 0;
        ps[12] = (int32_t)((Random_GetUnitFloat() * g_contactsParticleSpinRange - g_contactsRayHeight) * g_contactsFixedScale);
        ps[13] = (int32_t)((Random_GetUnitFloat() * g_contactsParticleSpinRange - g_contactsRayHeight) * g_contactsFixedScale);
        ps[14] = (int32_t)((Random_GetUnitFloat() * g_contactsParticleSpinRange - g_contactsRayHeight) * g_contactsFixedScale);
        ps[15] = 0;
        ps[16] = 1;
        ps[17] = 0;
        ps[18] = 0;
        ps[19] = 0x1e;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
    }

    racer = g_pGameRacerStates + racer_off;
    if (contact_event == 2 &&
        *(int32_t *)(racer + 0x270) == 0 &&
        (*(double *)(racer + 0x08) - *(double *)(racer + 0x120)) < g_contactsRayHeight) {
        if (g_physicsTransformSoundCooldown == 0) {
            float sz = (float)(int32_t)*(double *)(racer + 0x10);
            float sx = (float)(int32_t)*(double *)(racer + 0x00);
            Race_PlaySpatialSound(1, 0, 8, 0, 0x10000, 0x55f0, 0, sx, sz);
            g_physicsTransformSoundCooldown = 0x0f;
            g_physicsTransformSoundCooldown -= 1;
        } else if (g_physicsTransformSoundCooldown > 0) {
            g_physicsTransformSoundCooldown -= 1;
        }
    } else if (g_physicsTransformSoundCooldown > 0) {
        g_physicsTransformSoundCooldown -= 1;
    }

    racer = g_pGameRacerStates + racer_off;
    if ((contact_event == 3 && *(int32_t *)(racer + 0x558) == 0) ||
        (*(int32_t *)(racer + 0x55c) == 0 && *(int32_t *)(racer + 0x560) == 1)) {
        int32_t car_id, vcount, pcount, word_count;
        const int32_t *src;
        int32_t *dst;
        uint32_t option_a;
        float sz, sx;

        *(int32_t *)(racer + 0x55c) = 1;
        player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
        if (!(*(int32_t *)(player + 4) == 2 && racer_index != 0)) {
            *(int32_t *)(racer + 0x560) = 1;
        }
        *(int32_t *)(racer + 0x558) = 1;

        car_id = *(int32_t *)player;
        src = (const int32_t *)g_ghostCarModels5DB000[car_id];
        vcount = src[0];
        pcount = src[1];
        word_count = vcount * 3 + pcount * 11 + 2;
        dst = (int32_t *)(g_raceChangedCarMeshScratch + (uint32_t)racer_index * 8000u);
        for (i = 0; i < word_count; ++i) {
            dst[i] = src[i];
        }
        for (i = 0; i < vcount; ++i) {
            dst[2 + i * 3 + 0] = (int32_t)((double)src[2 + i * 3 + 0] * g_contactsMeshScaleX);
            dst[2 + i * 3 + 1] = (int32_t)((double)src[2 + i * 3 + 1] * g_contactsMeshScaleY);
            dst[2 + i * 3 + 2] = (int32_t)((double)src[2 + i * 3 + 2] * g_contactsMeshScaleZ);
        }

        option_a = ((uint32_t)racer_index & 0xffff0000u) | ((uint32_t)(racer_index + 0x64) & 0xffffu);
        if (Lisa_SetDynamicObjectMesh(
                g_pRaceCarDescriptors5DB02C + racer_index,
                (const LisaObjectMesh *)dst,
                (void *)1,
                option_a,
                0,
                (uint32_t)-1,
                0) != 0) {
            Log_Printf(g_raceRoadResetMeshError);
        }
        racer = g_pGameRacerStates + racer_off;
        sz = (float)(int32_t)*(double *)(racer + 0x10);
        sx = (float)(int32_t)*(double *)(racer + 0x00);
        Race_PlaySpatialSound(0, 2, 6, 0, 0x9000, 0x55f0, 0, sx, sz);
    }

    racer = g_pGameRacerStates + racer_off;
    if (*(int32_t *)(racer + 0x558) > 0) {
        *(int32_t *)(racer + 0x558) += 1;
        if (*(int32_t *)(racer + 0x558) >= 0xc8 ||
            (*(int32_t *)(racer + 0x55c) == 1 && *(int32_t *)(racer + 0x560) == 0)) {
            int32_t car_id, wheel;
            uint32_t option_a;
            volatile int32_t *dst;
            float sz, sx;

            player = g_pGamePlayers + (uint32_t)racer_index * 0x4cu;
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
            sz = (float)(int32_t)*(double *)(racer + 0x10);
            sx = (float)(int32_t)*(double *)(racer + 0x00);
            Race_PlaySpatialSound(0, 2, 7, 0, 0x9000, 0x55f0, 0, sx, sz);
        }

        if ((int32_t)(Random_GetUnitFloat() * g_contactsSmokePeriod) == 0) {
            volatile double rot_r, size_r;
            racer = g_pGameRacerStates + racer_off;
            ps[0] = 1;
            ps[1] = (int32_t)((Random_GetUnitFloat() * g_contactsRayHeight + *(double *)(racer + 0x00) - g_contactsSmokePositionBias) * g_contactsFixedScale);
            ps[2] = (int32_t)((*(double *)(racer + 0x08) + g_contactsSmokeHeight) * g_contactsFixedScale);
            ps[3] = (int32_t)((Random_GetUnitFloat() * g_contactsRayHeight + *(double *)(racer + 0x10) - g_contactsSmokePositionBias) * g_contactsFixedScale);
            ps[4] = (int32_t)((Random_GetUnitFloat() - g_contactsHalf) * g_contactsFixedScale);
            ps[5] = (int32_t)((Random_GetUnitFloat() + g_contactsOne) * g_contactsFixedScale);
            ps[6] = (int32_t)((Random_GetUnitFloat() - g_contactsHalf) * g_contactsFixedScale);
            ps[7] = 0x400;
            ps[8] = 0;
            ps[9] = 5;
            ps[10] = 0xc00;
            ps[11] = 0x66;
            rot_r = Random_GetUnitFloat() * g_contactsSmokeRotation;
            ps[12] = (int32_t)((rot_r + g_contactsSmokeRotation) * g_contactsFixedScale);
            size_r = Random_GetUnitFloat() * g_contactsThree;
            ps[13] = (int32_t)((size_r + g_contactsThree) * g_contactsFixedScale);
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
}
