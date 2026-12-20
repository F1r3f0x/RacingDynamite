#include <windows.h>
#include "mem.h"
#include "race.h"

extern int32_t g_CurrentTrackIndex;
static LisaSpatialObject objects[900];
static LisaSpatialObject *slots[901];

int main(void)
{
    int i;
    Mem_InitPools();
    g_raceMemoryPool = Mem_CreatePool("Track");
    g_CurrentTrackIndex = 2;
    g_raceMemoryBytesAllocated = -100;
    g_skidObjectCursor = 53;
    for (i = 0; i < 900; ++i)
        slots[i] = &objects[i];
    slots[900] = (LisaSpatialObject *)0xffffffffu;
    g_lisaNextFreeObjectSlot = slots;
    g_skidGeometryRecords[0].mesh.vertex_count = 1;
    g_skidGeometryRecords[0].mesh.vertices[0].x = 3;
    g_skidGeometryRecords[0].mesh.vertices[0].z = -4;

    Race_InitSceneryObjects();
    if (g_lisaNextFreeObjectSlot != slots + 900 || g_raceMemoryBytesAllocated != 28700 ||
        g_skidObjectCursor != 0)
        ExitProcess(41);
    for (i = 0; i < 700; ++i) {
        if (g_pSkidObjectDescriptors[i].object != &objects[i] ||
            objects[i].mesh != &g_skidGeometryRecords[0].mesh ||
            objects[i].radius != 5 || objects[i].self != &objects[i])
            ExitProcess(42);
    }
    for (i = 0; i < 200; ++i) {
        if (g_pSceneryObjectDescriptors[i].object != &objects[700 + i] ||
            objects[700 + i].mesh != &g_sceneryGeometryRecords[i].mesh ||
            objects[700 + i].radius != 0xfc18)
            ExitProcess(43);
    }
    Mem_ShutdownPools();
    return 0;
}
