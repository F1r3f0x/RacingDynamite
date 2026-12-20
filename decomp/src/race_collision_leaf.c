/* Complete collision triangle leaf; original source filename unknown. */
#include "race_collision_leaf.h"
#include "crt_float_to_integer.h"
const double g_raceCollisionLeafCameraHeight = 500.0;

#define CL_ABS32(v) ((int32_t)(((uint32_t)(v) ^ (uint32_t)((int32_t)(v) >> 31)) - (uint32_t)((int32_t)(v) >> 31)))

/* @original Race_FindGroundTriangle (IGN_WIN.EXE @ 0x00428730, original source unknown) */
const volatile RaceGroundCandidate *__cdecl Race_FindGroundTriangle(int32_t x, int32_t y, int32_t z, int32_t racer_index)
{
    volatile uint8_t *racer = (volatile uint8_t *)g_pGameRacerStates + (uint32_t)racer_index * 0x484cu;
    volatile uint8_t *config = (volatile uint8_t *)g_pVehicleConfigs + (uint32_t)racer_index * 200u;
    volatile uint8_t *cam = (volatile uint8_t *)g_lisaCamera;
    volatile uint32_t *state = (volatile uint32_t *)&g_raceCollisionLeafState;
    int32_t radius = (*(const volatile int32_t *)(racer + 0x274) >= 1) ? 900 : 600;
    int32_t any_hit = 0;
    int32_t near_height = 0;
    volatile int32_t *visible_count;
    void * volatile *visible_cursor;
    int32_t object_index;

    *(volatile uint32_t *)(cam + 0x38) = 0;
    *(volatile uint32_t *)(cam + 0x04) = *(const volatile uint32_t *)(racer + 0x04);
    *(volatile uint32_t *)(cam + 0x00) = *(const volatile uint32_t *)(racer + 0x00);
    *(volatile double *)(cam + 0x08) = *(const volatile double *)(racer + 0x08) + g_raceCollisionLeafCameraHeight;
    *(volatile uint32_t *)(cam + 0x14) = *(const volatile uint32_t *)(racer + 0x14);
    *(volatile uint32_t *)(cam + 0x10) = *(const volatile uint32_t *)(racer + 0x10);
    *(volatile uint32_t *)(cam + 0x18) = 0;
    *(volatile uint32_t *)(cam + 0x1c) = 0x408a9000u;
    *(volatile uint32_t *)(cam + 0x20) = 0;
    *(volatile uint32_t *)(cam + 0x24) = 0;
    *(volatile uint32_t *)(cam + 0x28) = 0;
    *(volatile uint32_t *)(cam + 0x2c) = 0;
    *(volatile uint32_t *)(cam + 0x7c) = 0;
    *(volatile uint32_t *)(cam + 0x80) = *(const volatile uint32_t *)(config + 0x58);
    *(volatile uint32_t *)(cam + 0x84) = *(const volatile uint32_t *)(config + 0x5c);
    *(volatile int32_t *)(cam + 0x88) = (int32_t)(*(const volatile double *)(config + 0x60));
    Lisa_CollectOrthographicVisibleObjects();

    visible_count = (volatile int32_t *)(cam + 0x60);
    visible_cursor = (void * volatile *)g_lisaVisibleObjects;
    for (object_index = 0; object_index < *visible_count; ++object_index, ++visible_cursor) {
        volatile uint8_t *obj = (volatile uint8_t *)(*visible_cursor);
        int16_t kind = *(const volatile int16_t *)(obj + 0x1e);
        int32_t ox, oy, oz;
        volatile uint8_t *mesh;
        volatile uint8_t *tri;
        int32_t tri_count, tri_index;

        if (kind < 300 || kind >= 350)
            continue;

        ox = *(const volatile int32_t *)(obj + 0x0c);
        oy = *(const volatile int32_t *)(obj + 0x10);
        oz = *(const volatile int32_t *)(obj + 0x14);
        mesh = (volatile uint8_t *)(*(const volatile uint32_t *)(obj + 0x04));
        tri = mesh + (uint32_t)(*(const volatile int32_t *)mesh) * 12u + 8u;

        x = (int32_t)((uint32_t)x - (uint32_t)ox);
        y = (int32_t)((uint32_t)y - (uint32_t)oy);
        z = (int32_t)((uint32_t)z - (uint32_t)oz);

        if (CL_ABS32(y) < 190)
            near_height = 1;

        if (CL_ABS32(x) < radius && CL_ABS32(z) < radius && near_height == 1) {
            tri_count = *(const volatile int32_t *)(mesh + 4);
            for (tri_index = 0; tri_index < tri_count; ++tri_index, tri += 44) {
                uint32_t i0 = *(const volatile uint32_t *)(tri + 4);
                uint32_t i1 = *(const volatile uint32_t *)(tri + 8);
                uint32_t i2 = *(const volatile uint32_t *)(tri + 12);
                int32_t parity = 0;
                int32_t e, prev;

                state[16] = *(const volatile uint32_t *)(mesh + i0 * 12u + 8u);
                state[17] = *(const volatile uint32_t *)(mesh + i1 * 12u + 8u);
                state[18] = *(const volatile uint32_t *)(mesh + i2 * 12u + 8u);
                state[196] = *(const volatile uint32_t *)(mesh + i0 * 12u + 16u);
                state[197] = *(const volatile uint32_t *)(mesh + i1 * 12u + 16u);
                state[198] = *(const volatile uint32_t *)(mesh + i2 * 12u + 16u);
                state[26] = *(const volatile uint32_t *)(mesh + i0 * 12u + 12u);
                state[27] = *(const volatile uint32_t *)(mesh + i1 * 12u + 12u);
                state[28] = *(const volatile uint32_t *)(mesh + i2 * 12u + 12u);

                prev = 2;
                for (e = 0; e < 3; prev = e, ++e) {
                    int32_t ze = (int32_t)state[196 + e];
                    int32_t zp = (int32_t)state[196 + prev];
                    if ((ze <= z && zp > z) || (zp <= z && ze > z)) {
                        int32_t xe = (int32_t)state[16 + e];
                        int32_t xp = (int32_t)state[16 + prev];
                        int32_t num = (int32_t)((uint32_t)(xp - xe) * (uint32_t)(z - ze));
                        int32_t den = (int32_t)((uint32_t)zp - (uint32_t)ze);
                        if ((int32_t)((uint32_t)xe + (uint32_t)(num / den)) > x)
                            parity = (parity == 0) ? 1 : 0;
                    }
                }

                if (parity != 0) {
                    any_hit = 1;
                    state[0] = (uint32_t)(int32_t)(*(const volatile int16_t *)(obj + 0x1e));
                    state[1] = (uint32_t)ox;
                    state[2] = (uint32_t)oy;
                    state[3] = (uint32_t)oz;
                    state[4] = state[16];
                    state[5] = state[26];
                    state[6] = state[196];
                    state[7] = state[17];
                    state[8] = state[27];
                    state[9] = state[197];
                    state[10] = state[18];
                    state[11] = state[28];
                    state[12] = state[198];
                    state[13] = *(const volatile uint32_t *)obj;
                    state[14] = (uint32_t)(int32_t)(*(const volatile int16_t *)(obj + 0x20));
                    state[15] = (uint32_t)(int32_t)(*(const volatile int16_t *)(obj + 0x1e));
                    break;
                }
            }
        }

        x = (int32_t)((uint32_t)x + (uint32_t)ox);
        y = (int32_t)((uint32_t)y + (uint32_t)oy);
        z = (int32_t)((uint32_t)z + (uint32_t)oz);
    }

    if (any_hit == 0)
        state[0] = 0xffffffffu;

    return (const volatile RaceGroundCandidate *)state;
}
#undef CL_ABS32
