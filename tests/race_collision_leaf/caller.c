#include <stdint.h>
#include "race_collision_leaf.h"

static uint8_t s_racer[0x484c];
static uint8_t s_config[200];
static uint8_t s_camera[0x90];
static LisaSpatialObject *s_cells[4];
static void *s_visible[4];
static uint8_t s_obj[0x40];
static uint8_t s_mesh[8 + 3 * 12 + 44];

static void put_i32(uint8_t *p, int32_t v)
{
    *(int32_t *)p = v;
}

static void put_i16(uint8_t *p, int16_t v)
{
    *(int16_t *)p = v;
}

static void put_u32(uint8_t *p, uint32_t v)
{
    *(uint32_t *)p = v;
}

static void put_f64(uint8_t *p, double v)
{
    *(double *)p = v;
}

int main(void)
{
    int i;
    const volatile RaceGroundCandidate *res;

    for (i = 0; i < (int)sizeof(s_racer); ++i) s_racer[i] = 0;
    for (i = 0; i < (int)sizeof(s_config); ++i) s_config[i] = 0;
    for (i = 0; i < (int)sizeof(s_camera); ++i) s_camera[i] = 0;
    for (i = 0; i < (int)sizeof(s_obj); ++i) s_obj[i] = 0;
    for (i = 0; i < (int)sizeof(s_mesh); ++i) s_mesh[i] = 0;
    for (i = 0; i < 4; ++i) { s_cells[i] = 0; s_visible[i] = 0; }

    put_f64(s_racer + 0x00, 0.0);
    put_f64(s_racer + 0x08, 200.0);
    put_f64(s_racer + 0x10, 0.0);
    put_i32(s_racer + 0x274, 0);

    put_f64(s_config + 0x58, 10.0);
    put_f64(s_config + 0x60, 20.0);

    put_i32(s_mesh + 0, 3);
    put_i32(s_mesh + 4, 1);
    put_i32(s_mesh + 8, 0);   put_i32(s_mesh + 12, 0); put_i32(s_mesh + 16, 0);
    put_i32(s_mesh + 20, 400); put_i32(s_mesh + 24, 0); put_i32(s_mesh + 28, 0);
    put_i32(s_mesh + 32, 0);   put_i32(s_mesh + 36, 0); put_i32(s_mesh + 40, 400);
    put_u32(s_mesh + 44 + 4, 0);
    put_u32(s_mesh + 44 + 8, 1);
    put_u32(s_mesh + 44 + 12, 2);

    put_u32(s_obj + 0x00, (uint32_t)s_obj);
    put_u32(s_obj + 0x04, (uint32_t)s_mesh);
    put_i32(s_obj + 0x0c, 50);
    put_i32(s_obj + 0x10, 5);
    put_i32(s_obj + 0x14, 50);
    put_i16(s_obj + 0x1e, 300);
    put_i16(s_obj + 0x20, 11);
    put_i16(s_obj + 0x24, -1); /* option_c = 0xffff: always visible */

    s_cells[1] = (LisaSpatialObject *)s_obj;
    s_cells[2] = (LisaSpatialObject *)s_obj;
    g_lisaGridCells = s_cells;
    g_lisaGridColumns = 4;
    for (i = 0; i < 2592; ++i) g_lisaVisibilityOffsets[i] = 0;
    g_lisaVisibilityRowTemplate[1] = 0;
    g_lisaVisibilityRowTemplate[2] = 0;
    g_lisaVisibilityRowTemplate[3] = 2;
    g_lisaVisibilityRowTemplate[4] = -2;
    g_lisaVisibilityRowTemplate[5] = -5000;
    g_lisaVisibilityRegion = 0;

    g_pGameRacerStates = s_racer;
    g_pVehicleConfigs = s_config;
    g_lisaCamera = (LisaCamera *)s_camera;
    g_lisaVisibleObjects = s_visible;

    res = Race_FindGroundTriangle(100, 10, 100, 0);
    {
        const volatile uint32_t *w = (const volatile uint32_t *)res;
        if (w[13] != (uint32_t)s_obj || w[0] != 300 || w[14] != 11) {
            return 86;
        }
    }
    if (*(double *)(s_camera + 0x08) != 700.0 || *(int32_t *)(s_camera + 0x88) != 20) {
        return 1;
    }
    return 0;
}
