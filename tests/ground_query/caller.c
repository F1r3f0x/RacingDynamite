#include "race_ground_query.h"
#include <windows.h>

static LisaCamera camera;
static LisaSpatialObject object;
static void *visible[] = {&object};
static uint32_t racer[0x484c / 4];
static struct {
    int32_t vertices, polygons;
    RaceGroundVertex points[3];
    RaceGroundTriangleView face;
} mesh = {3, 1, {{-60, 0, -60}, {60, 0, -60}, {0, 0, 60}}, {7u << 16, {0, 1, 2}}};

int main(void)
{
    const volatile RaceRoadResetGroundView *hit;

    g_lisaCamera = &camera;
    g_lisaVisibleObjects = visible;
    camera.visible_object_count = 1;
    object.self = &object;
    object.mesh = (const LisaObjectMesh *)&mesh;
    object.option_b = 0xfffe;
    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = (uint8_t *)racer;
    racer[0x404 / 4 + 1] = racer[0x4a4 / 4 + 1] = 1;
    hit = Race_QueryGroundSurface(0, 0, 0, 1, 0);
    if (hit != &g_raceGroundQueryState.result || hit->words[0] != 7 ||
        hit->words[2] != 14400 || hit->words[14] != -2 ||
        racer[0x404 / 4] != (uintptr_t)&object || racer[0x4a4 / 4] != (uintptr_t)&mesh.face ||
        racer[0x404 / 4 + 1] || racer[0x4a4 / 4 + 1])
        ExitProcess(41);

    object.option_a = 301;
    if (Race_QueryGroundSurface(0, 0, 0, -1, 50) != hit || hit->words[0] != 301 || hit->words[15] != 301)
        ExitProcess(42);
    camera.visible_object_count = 0;
    if (Race_QueryGroundSurface(0, 0, 0, -1, 50) != hit || hit->words[0] != -1 || hit->words[15] != 301)
        ExitProcess(43);
    camera.visible_object_count = 1;
    if (Race_QueryGroundSurface(0, 0, 0, -1, 50)->words[0] != -1)
        ExitProcess(44);
    return 0;
}
