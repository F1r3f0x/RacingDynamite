/* Complete Windows vehicle-effects driver; original source filename unknown. */
#include "race_vehicle_effects.h"
#include "platform.h"
#include "race_object_state.h"
#include "race_vehicle_wreck.h"
#include "lisa_dynamic_object.h"
#include "audio.h"
#include "random.h"
#include "log.h"
#include "crt_float_to_integer.h"
#include "crt_fmod.h"
#include <math.h>

extern volatile int32_t g_raceTireSmokeEnabled;
extern int32_t g_raceSmokeFrames[18][4];
const double g_skidSlipFirstLow=0.392699081698725; /* VA 0047A058 */
const double g_skidSlipFirstHigh=2.748893571891075; /* VA 0047A060 */
const double g_skidSlipSecondLow=3.5342917352885252; /* VA 0047A068 */
const double g_skidSlipSecondHigh=5.890486225480876; /* VA 0047A070 */
const double g_skidSpeedThreshold=8.0; /* VA 0047A078 */
const double g_skidHalfPi=1.5707963267949; /* VA 0047A080 */
const double g_skidRandomSpan=0.4; /* VA 0047A088 */
const double g_skidRandomBase=0.2; /* VA 0047A090 */
const double g_skidPositionScale=1024.0; /* VA 0047A098 */
const double g_skidRandomVelocityScale=2048.0; /* VA 0047A0A0 */
const double g_skidAudioSpeedScale=100.0; /* VA 0047A0A8 */
const double g_skidParticleVerticalBase=50.0; /* VA 0047A0B0 */
const double g_skidParticleDrag=4.0; /* VA 0047A0B8 */
const double g_skidSegmentDistance=30.0; /* VA 0047A0C0 */
const double g_skidHeightOffset=20.0; /* VA 0047A0C8 */
const double g_skidUpdateRemainder=9.0; /* VA 0047A0D0 */
const double g_skidAudioUpdateScale=25.0; /* VA 0047A0D8 */
const double g_skidInitialRemainder=10.0; /* VA 0047A0E0 */

/* Physical numeric view through the last bounded audio-volume read.
 * Material indices 38/39 intentionally alias the first two frequency cells. */
#pragma data_seg(".RTEXT$V0")
int32_t g_skidMaterialAudioData[57]={
    38,92,92,38,42,38,-1,42,-1,0,
    38,92,92,38,42,38,-1,42,-1,0,
    38,92,92,38,42,38,-1,42,-1,0,
    16777472,1,16777216,65792,0,16777472,1,0,10000,12000,
    0,0,12000,0,0,10000,0,0,65536,32768,
    0,0,32768,0,0,65536,0
}; /* VA 004973C0, frequency +152, volume +192 */
#pragma data_seg()
char g_skidSecondMoveError[]="FEL VID LI_MOVEOBJECT SLADD OBJ 2\n"; /* VA 0049936C */
char g_skidFirstMoveError[]="FEL VID LI_MOVEOBJECT SLADD OBJ 1\n"; /* VA 00499390 */

#define SKID_RACER_STRIDE  0x484c
#define SKID_PLAYER_STRIDE 0x4c
#define SKID_IS_NAN_BITS(u0, u1) \
    ((((u1) & 0x7ff00000u) == 0x7ff00000u) && (((u1) & 0x000fffffu) != 0 || (u0) != 0))
#define SKID_IS_NAN(val) \
    ((cmp_a.d = (val)), SKID_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]))
#define SKID_GT(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (!SKID_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) && !SKID_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) && (cmp_a.d > cmp_b.d)))
#define SKID_LT_OR_UNORD(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (SKID_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) || SKID_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) || (cmp_a.d < cmp_b.d)))
#define SKID_EQ_OR_UNORD(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (SKID_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) || SKID_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) || (cmp_a.d == cmp_b.d)))

#define SKID_ACTIVE_RACER() (g_pGameRacerStates + g_ActiveVehicleIndex * SKID_RACER_STRIDE)
#define SKID_ACTIVE_MODEL() (*(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * SKID_PLAYER_STRIDE))
#define SKID_WHEEL_GEOM(model) (g_pRaceWheelModelGeometry[(model) * 4])

#define EMIT_SKID_PARTICLE(pos_x_off, pos_z_off, angle_expr) \
    do { \
        double p_angle = (angle_expr); \
        int32_t p_model = SKID_ACTIVE_MODEL(); \
        double p_w = (double)SKID_WHEEL_GEOM(p_model).unclassified_08; \
        double p_ox = cos(p_angle) * p_w; \
        double p_oz = sin(p_angle) * p_w; \
        double p_scale = Random_GetUnitFloat() * g_skidRandomSpan + g_skidRandomBase; \
        uint8_t *p_r = SKID_ACTIVE_RACER(); \
        volatile int32_t *p_s = (volatile int32_t *)&g_raceParticleScratch; \
        p_s[0] = 1; \
        p_s[1] = (int32_t)((*(double *)(p_r + (pos_x_off)) + p_ox) * g_skidPositionScale); \
        p_s[2] = (int32_t)(*(double *)(p_r + 0x08) * g_skidPositionScale); \
        p_s[3] = (int32_t)((*(double *)(p_r + (pos_z_off)) + p_oz) * g_skidPositionScale); \
        p_s[4] = (int32_t)(Random_GetUnitFloat() * g_skidRandomVelocityScale); \
        p_s[5] = 0x400; \
        p_s[6] = (int32_t)(Random_GetUnitFloat() * g_skidRandomVelocityScale); \
        p_s[7] = 0x200; \
        p_s[8] = 0; \
        p_s[9] = 4; \
        p_s[10] = 0; \
        p_s[11] = (int32_t)(p_scale * g_skidPositionScale); \
        p_s[12] = (int32_t)((Random_GetUnitFloat() * g_skidAudioSpeedScale + g_skidParticleVerticalBase) * g_skidPositionScale); \
        { \
            volatile double p_drag = Random_GetUnitFloat() * g_skidParticleDrag; \
            p_s[13] = (int32_t)((p_drag + g_skidParticleDrag) * g_skidPositionScale); \
        } \
        p_s[14] = (int32_t)g_raceSmokeFrames; \
        p_s[15] = 0; \
        p_s[16] = 0; \
        p_s[17] = 0; \
        p_s[18] = 0; \
        p_s[19] = 0; \
        p_s[20] = 0; \
        p_s[21] = 0; \
        p_s[22] = (int32_t)(g_skidSpeedThreshold / p_scale); \
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch); \
    } while (0)

#define SAVE_SKID_CORNERS(px_off, pz_off, c0x_off, c1x_off, c2x_off, c3x_off, y_off, c0z_off, c1z_off, c2z_off, c3z_off, lx_off, lz_off) \
    do { \
        uint8_t *sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (y_off)) = (int32_t)(sin(*(double *)(sc_r + 0x110)) * g_skidHeightOffset + *(double *)(sc_r + 0x08)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c0x_off)) = (int32_t)((double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * mc + (double)p1x) + (int32_t)*(double *)(sc_r + (px_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c0z_off)) = (int32_t)((double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * ms + (double)p1z) + (int32_t)*(double *)(sc_r + (pz_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c1x_off)) = (int32_t)((double)p1x - (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * mc) + (int32_t)*(double *)(sc_r + (px_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c1z_off)) = (int32_t)((double)p1z - (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * ms) + (int32_t)*(double *)(sc_r + (pz_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c2x_off)) = (int32_t)((double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * mc + (double)p2x) + (int32_t)*(double *)(sc_r + (px_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c2z_off)) = (int32_t)((double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * ms + (double)p2z) + (int32_t)*(double *)(sc_r + (pz_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c3x_off)) = (int32_t)((double)p2x - (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * mc) + (int32_t)*(double *)(sc_r + (px_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (c3z_off)) = (int32_t)((double)p2z - (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04 * ms) + (int32_t)*(double *)(sc_r + (pz_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (lx_off)) = (int32_t)*(double *)(sc_r + (px_off)); \
        sc_r = SKID_ACTIVE_RACER(); \
        *(int32_t *)(sc_r + (lz_off)) = (int32_t)*(double *)(sc_r + (pz_off)); \
    } while (0)

#define PUBLISH_SKID_QUAD(px_off, pz_off, c0x_off, c1x_off, c2x_off, c3x_off, y_off, c0z_off, c1z_off, c2z_off, c3z_off, err_msg) \
    do { \
        int32_t cur_idx = g_skidObjectCursor; \
        RaceSkidGeneratedMesh *mesh = (RaceSkidGeneratedMesh *)&g_skidGeometryRecords[cur_idx]; \
        double hw; \
        int32_t rel_y = (int32_t)(sin(*(double *)(racer + 0x110)) * g_skidHeightOffset + *(double *)(racer + 0x08)) - *(int32_t *)(racer + (y_off)); \
        int32_t base_xi, base_zi; \
        volatile LisaObjectDescriptor *desc; \
        double ma = atan2(dz, dx) + g_skidHalfPi; \
        mc = cos(ma); \
        ms = sin(ma); \
        mesh->vertex_count = 8; \
        mesh->polygon_count = 4; \
        hw = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04; \
        mesh->vertices[0].x = (int32_t)(hw * mc + (double)p1x); \
        mesh->vertices[0].y = 0; \
        mesh->vertices[0].z = (int32_t)(hw * ms + (double)p1z); \
        hw = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04; \
        mesh->vertices[1].x = (int32_t)((double)p1x - hw * mc); \
        mesh->vertices[1].y = 0; \
        mesh->vertices[1].z = (int32_t)((double)p1z - hw * ms); \
        base_xi = (int32_t)*(double *)(racer + (px_off)); \
        mesh->vertices[2].x = *(int32_t *)(racer + (c0x_off)) - base_xi; \
        mesh->vertices[2].y = rel_y; \
        base_zi = (int32_t)*(double *)(racer + (pz_off)); \
        mesh->vertices[2].z = *(int32_t *)(racer + (c0z_off)) - base_zi; \
        base_xi = (int32_t)*(double *)(racer + (px_off)); \
        mesh->vertices[3].x = *(int32_t *)(racer + (c1x_off)) - base_xi; \
        mesh->vertices[3].y = rel_y; \
        base_zi = (int32_t)*(double *)(racer + (pz_off)); \
        mesh->vertices[3].z = *(int32_t *)(racer + (c1z_off)) - base_zi; \
        hw = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04; \
        mesh->vertices[4].x = (int32_t)(hw * mc + (double)p2x); \
        mesh->vertices[4].y = 0; \
        mesh->vertices[4].z = (int32_t)(hw * ms + (double)p2z); \
        hw = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_04; \
        mesh->vertices[5].x = (int32_t)((double)p2x - hw * mc); \
        mesh->vertices[5].y = 0; \
        mesh->vertices[5].z = (int32_t)((double)p2z - hw * ms); \
        base_xi = (int32_t)*(double *)(racer + (px_off)); \
        mesh->vertices[6].x = *(int32_t *)(racer + (c2x_off)) - base_xi; \
        mesh->vertices[6].y = rel_y; \
        base_zi = (int32_t)*(double *)(racer + (pz_off)); \
        mesh->vertices[6].z = *(int32_t *)(racer + (c2z_off)) - base_zi; \
        base_xi = (int32_t)*(double *)(racer + (px_off)); \
        mesh->vertices[7].x = *(int32_t *)(racer + (c3x_off)) - base_xi; \
        mesh->vertices[7].y = rel_y; \
        base_zi = (int32_t)*(double *)(racer + (pz_off)); \
        mesh->vertices[7].z = *(int32_t *)(racer + (c3z_off)) - base_zi; \
        mesh->triangles[0].style = 20; \
        mesh->triangles[0].a = 0; \
        mesh->triangles[0].b = 1; \
        mesh->triangles[0].c = 2; \
        mesh->triangles[0].material = skid_mat; \
        mesh->triangles[1].style = 20; \
        mesh->triangles[1].a = 2; \
        mesh->triangles[1].b = 1; \
        mesh->triangles[1].c = 3; \
        mesh->triangles[1].material = skid_mat; \
        mesh->triangles[2].style = 20; \
        mesh->triangles[2].a = 4; \
        mesh->triangles[2].b = 5; \
        mesh->triangles[2].c = 6; \
        mesh->triangles[2].material = skid_mat; \
        mesh->triangles[3].style = 20; \
        mesh->triangles[3].a = 6; \
        mesh->triangles[3].b = 5; \
        mesh->triangles[3].c = 7; \
        mesh->triangles[3].material = skid_mat; \
        Lisa_SetDynamicObjectMesh(&g_pSkidObjectDescriptors[g_skidObjectCursor], \
            (const volatile LisaObjectMesh *)mesh, 0, 200, 0, 20, 0); \
        { \
            uint8_t *dr = SKID_ACTIVE_RACER(); \
            int32_t dx_i = (int32_t)*(double *)(dr + (px_off)); \
            ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[1] = dx_i; \
        } \
        { \
            uint8_t *dr = SKID_ACTIVE_RACER(); \
            double dy_sin = sin(*(double *)(dr + 0x110)) * g_skidHeightOffset; \
            int32_t dy_base = (int32_t)*(double *)(dr + 0x08); \
            ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[2] = (int32_t)(dy_sin + (double)dy_base); \
        } \
        { \
            uint8_t *dr = SKID_ACTIVE_RACER(); \
            int32_t dz_i = (int32_t)*(double *)(dr + (pz_off)); \
            ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[3] = dz_i; \
        } \
        ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[4] = 0; \
        ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[5] = 0; \
        ((volatile int32_t *)&g_pSkidObjectDescriptors[g_skidObjectCursor])[6] = 0; \
        desc = &g_pSkidObjectDescriptors[g_skidObjectCursor]; \
        if (((volatile int32_t *)desc)[7] != 0) { \
            if (Lisa_UpdateObjectSpatialGrid(desc) != 0) { \
                Log_Printf(err_msg); \
            } \
        } else { \
            Lisa_MoveDynamicObject(desc); \
        } \
        cur_idx = g_skidObjectCursor + 1; \
        g_skidObjectCursor = cur_idx; \
        if (cur_idx >= 700) { \
            g_skidObjectCursor = 0; \
        } \
    } while (0)

/* @original Race_UpdateVehicleEffects (IGN_WIN.EXE @ 0x0042BC80, original source unknown)
 * Pure C behavioral port; preserves the 7 ordered g_skidMaterialAudioData
 * operand reads required by race_surface_voice_layout.py, both independent
 * wheel-pair paths, fmod(9.0) vs fmod(10.0) (9->4) voice logic and corner history. */
void __cdecl Race_UpdateVehicleEffects(void)
{
    volatile union {
        double d;
        uint32_t u[2];
    } cmp_a, cmp_b;
    uint8_t *racer;
    int32_t mat;
    int32_t skid_mat;
    double slip;
    int slip_ok;

    /* First wheel pair (material +0x158/+0x15c, slip +0x90, pos +0x48/+0x50). */
    racer = SKID_ACTIVE_RACER();
    mat = *(int32_t *)(racer + 0x158);
    if (mat >= 0 && mat < 40) {
        skid_mat = g_skidMaterialAudioData[mat];
    } else {
        skid_mat = -1;
    }

    slip = *(double *)(racer + 0x90);
    slip_ok = (SKID_GT(slip, g_skidSlipFirstLow) && SKID_LT_OR_UNORD(slip, g_skidSlipFirstHigh)) ||
              (SKID_GT(slip, g_skidSlipSecondLow) && SKID_LT_OR_UNORD(slip, g_skidSlipSecondHigh));

    if (((slip_ok && SKID_GT(*(double *)(racer + 0x118), g_skidSpeedThreshold)) ||
         *(int32_t *)(racer + 0x2f8) != 0) &&
        *(int32_t *)(racer + 0x270) == 0 &&
        skid_mat != -1) {
        if (*(int32_t *)(racer + 0x298) == 1) {
            if (mat != 5 && *(int32_t *)(racer + 0x15c) != 5 &&
                mat != 15 && *(int32_t *)(racer + 0x15c) != 15 &&
                mat != 25 && *(int32_t *)(racer + 0x15c) != 25 &&
                g_raceTireSmokeEnabled == 1) {
                EMIT_SKID_PARTICLE(0x48, 0x50, *(double *)(racer + 0xf8) + g_skidHalfPi);
                EMIT_SKID_PARTICLE(0x48, 0x50, *(double *)(SKID_ACTIVE_RACER() + 0xf8) - g_skidHalfPi);
            }

            {
                double dx, dz, dist;
                racer = SKID_ACTIVE_RACER();
                dx = *(double *)(racer + 0x48) - (double)*(int32_t *)(racer + 0x2c4);
                dz = *(double *)(racer + 0x50) - (double)*(int32_t *)(racer + 0x2c8);
                dist = sqrt(dx * dx + dz * dz);
                if (SKID_GT(dist, g_skidSegmentDistance) && g_raceSkidMarksEnabled == 1) {
                    double yaw_p = *(double *)(racer + 0xf8) + g_skidHalfPi;
                    double w = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_08;
                    int32_t p1x = (int32_t)(w * cos(yaw_p));
                    int32_t p1z = (int32_t)(w * sin(yaw_p));
                    int32_t p2x = (int32_t)(-(w * cos(yaw_p)));
                    int32_t p2z = (int32_t)(-(w * sin(yaw_p)));
                    double mc, ms;

                    PUBLISH_SKID_QUAD(0x48, 0x50, 0x2a0, 0x2a4, 0x2a8, 0x2ac, 0x2b0,
                                      0x2b4, 0x2b8, 0x2bc, 0x2c0, g_skidFirstMoveError);
                    SAVE_SKID_CORNERS(0x48, 0x50, 0x2a0, 0x2a4, 0x2a8, 0x2ac, 0x2b0,
                                      0x2b4, 0x2b8, 0x2bc, 0x2c0, 0x2c4, 0x2c8);
                }
            }

            {
                int32_t cur_sample;
                double prev_rem;
                racer = SKID_ACTIVE_RACER();
                cur_sample = (int32_t)fmod((double)*(int32_t *)(racer + 0x158), g_skidUpdateRemainder);
                prev_rem = fmod((double)*(int32_t *)(racer + 0x168), g_skidUpdateRemainder);
                if (SKID_EQ_OR_UNORD((double)cur_sample, prev_rem)) {
                    SoundVoice *voice = Audio_ResolveVoiceHandle(*(int32_t *)(racer + 0x99c));
                    if (voice != 0) {
                        volatile const int32_t *freq_tbl = (volatile const int32_t *)((const uint8_t *)g_skidMaterialAudioData + 152);
                        int32_t base_freq = freq_tbl[cur_sample];
                        uint8_t *vr = SKID_ACTIVE_RACER();
                        *(int32_t *)((uint8_t *)voice + 0x10) =
                            (int32_t)((double)base_freq + *(double *)(vr + 0x118) * g_skidAudioUpdateScale);
                    }
                } else {
                    SoundVoice *voice = Audio_ResolveVoiceHandle(*(int32_t *)(racer + 0x99c));
                    if (voice != 0) {
                        *(int32_t *)((uint8_t *)voice + 0x10) = 0;
                    }
                    {
                        uint8_t *sr = SKID_ACTIVE_RACER();
                        volatile const int32_t *freq_tbl = (volatile const int32_t *)((const uint8_t *)g_skidMaterialAudioData + 152);
                        volatile const int32_t *vol_tbl = (volatile const int32_t *)((const uint8_t *)g_skidMaterialAudioData + 192);
                        float rz = (float)(int32_t)*(double *)(sr + 0x50);
                        float rx = (float)(int32_t)*(double *)(sr + 0x48);
                        int32_t freq = (int32_t)((double)freq_tbl[cur_sample] + *(double *)(sr + 0x118) * g_skidAudioSpeedScale);
                        int32_t vol = vol_tbl[cur_sample];
                        *(int32_t *)(sr + 0x99c) =
                            Race_PlaySpatialSound(0, 1, cur_sample, -1, vol, freq, 0, rx, rz);
                    }
                }
            }
        } else {
            double yaw_p = *(double *)(racer + 0xf8) + g_skidHalfPi;
            double w = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_08;
            int32_t p1x = (int32_t)(w * cos(yaw_p));
            int32_t p1z = (int32_t)(w * sin(yaw_p));
            int32_t p2x = (int32_t)(-(w * cos(yaw_p)));
            int32_t p2z = (int32_t)(-(w * sin(yaw_p)));
            double dx = *(double *)(racer + 0x48) - (double)*(int32_t *)(racer + 0x2c4);
            double dz = *(double *)(racer + 0x50) - (double)*(int32_t *)(racer + 0x2c8);
            double ma = atan2(dz, dx) + g_skidHalfPi;
            double mc = cos(ma);
            double ms = sin(ma);
            int32_t sample;

            *(int32_t *)(racer + 0x298) = 1;
            SAVE_SKID_CORNERS(0x48, 0x50, 0x2a0, 0x2a4, 0x2a8, 0x2ac, 0x2b0,
                              0x2b4, 0x2b8, 0x2bc, 0x2c0, 0x2c4, 0x2c8);
            {
                uint8_t *sr = SKID_ACTIVE_RACER();
                sample = (int32_t)fmod((double)*(int32_t *)(sr + 0x158), g_skidInitialRemainder);
                if (sample == 9) {
                    sample = 4;
                }
                {
                    volatile const int32_t *freq_tbl = (volatile const int32_t *)((const uint8_t *)g_skidMaterialAudioData + 152);
                    volatile const int32_t *vol_tbl = (volatile const int32_t *)((const uint8_t *)g_skidMaterialAudioData + 192);
                    float rz = (float)(int32_t)*(double *)(sr + 0x50);
                    float rx = (float)(int32_t)*(double *)(sr + 0x48);
                    int32_t freq = (int32_t)((double)freq_tbl[sample] + *(double *)(sr + 0x118) * g_skidAudioSpeedScale);
                    int32_t vol = vol_tbl[sample];
                    *(int32_t *)(sr + 0x99c) =
                        Race_PlaySpatialSound(0, 1, sample, -1, vol, freq, 0, rx, rz);
                }
            }
        }
    } else {
        if (*(int32_t *)(racer + 0x298) == 1) {
            SoundVoice *voice = Audio_ResolveVoiceHandle(*(int32_t *)(racer + 0x99c));
            if (voice != 0) {
                *(int32_t *)((uint8_t *)voice + 0x10) = 0;
            }
        }
        *(int32_t *)(SKID_ACTIVE_RACER() + 0x298) = 0;
    }

    /* Second wheel pair (material +0x150/+0x154, slip +0xa0, pos +0x68/+0x70). */
    racer = SKID_ACTIVE_RACER();
    mat = *(int32_t *)(racer + 0x150);
    if (mat >= 0 && mat < 40) {
        skid_mat = g_skidMaterialAudioData[mat];
    } else {
        skid_mat = -1;
    }

    slip = *(double *)(racer + 0xa0);
    slip_ok = (SKID_GT(slip, g_skidSlipFirstLow) && SKID_LT_OR_UNORD(slip, g_skidSlipFirstHigh)) ||
              (SKID_GT(slip, g_skidSlipSecondLow) && SKID_LT_OR_UNORD(slip, g_skidSlipSecondHigh));

    if (slip_ok &&
        SKID_GT(*(double *)(racer + 0x118), g_skidInitialRemainder) &&
        *(int32_t *)(racer + 0x270) == 0 &&
        skid_mat != -1) {
        if (*(int32_t *)(racer + 0x29c) == 1) {
            if (mat != 5 && *(int32_t *)(racer + 0x154) != 5 &&
                mat != 15 && *(int32_t *)(racer + 0x154) != 15 &&
                mat != 25 && *(int32_t *)(racer + 0x154) != 25 &&
                g_raceTireSmokeEnabled == 1) {
                EMIT_SKID_PARTICLE(0x68, 0x70, *(double *)(racer + 0xf8) + g_skidHalfPi);
                EMIT_SKID_PARTICLE(0x68, 0x70, *(double *)(SKID_ACTIVE_RACER() + 0xf8) - g_skidHalfPi);
            }

            {
                double dx, dz, dist;
                racer = SKID_ACTIVE_RACER();
                dx = *(double *)(racer + 0x68) - (double)*(int32_t *)(racer + 0x2f0);
                dz = *(double *)(racer + 0x70) - (double)*(int32_t *)(racer + 0x2f4);
                dist = sqrt(dx * dx + dz * dz);
                if (SKID_GT(dist, g_skidSegmentDistance) && g_raceSkidMarksEnabled == 1) {
                    double yaw_p = *(double *)(racer + 0xf8) + g_skidHalfPi;
                    double w = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_08;
                    int32_t p1x = (int32_t)(w * cos(yaw_p));
                    int32_t p1z = (int32_t)(w * sin(yaw_p));
                    int32_t p2x = (int32_t)(-(w * cos(yaw_p)));
                    int32_t p2z = (int32_t)(-(w * sin(yaw_p)));
                    double mc, ms;

                    PUBLISH_SKID_QUAD(0x68, 0x70, 0x2cc, 0x2d0, 0x2d4, 0x2d8, 0x2dc,
                                      0x2e0, 0x2e4, 0x2e8, 0x2ec, g_skidSecondMoveError);
                    SAVE_SKID_CORNERS(0x68, 0x70, 0x2cc, 0x2d0, 0x2d4, 0x2d8, 0x2dc,
                                      0x2e0, 0x2e4, 0x2e8, 0x2ec, 0x2f0, 0x2f4);
                }
            }
        } else {
            double yaw_p = *(double *)(racer + 0xf8) + g_skidHalfPi;
            double w = (double)SKID_WHEEL_GEOM(SKID_ACTIVE_MODEL()).unclassified_08;
            int32_t p1x = (int32_t)(w * cos(yaw_p));
            int32_t p1z = (int32_t)(w * sin(yaw_p));
            int32_t p2x = (int32_t)(-(w * cos(yaw_p)));
            int32_t p2z = (int32_t)(-(w * sin(yaw_p)));
            double dx = *(double *)(racer + 0x68) - (double)*(int32_t *)(racer + 0x2f0);
            double dz = *(double *)(racer + 0x70) - (double)*(int32_t *)(racer + 0x2f4);
            double ma = atan2(dz, dx) + g_skidHalfPi;
            double mc = cos(ma);
            double ms = sin(ma);

            *(int32_t *)(racer + 0x29c) = 1;
            SAVE_SKID_CORNERS(0x68, 0x70, 0x2cc, 0x2d0, 0x2d4, 0x2d8, 0x2dc,
                              0x2e0, 0x2e4, 0x2e8, 0x2ec, 0x2f0, 0x2f4);
        }
    } else {
        *(int32_t *)(racer + 0x29c) = 0;
    }
}
