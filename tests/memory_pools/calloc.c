#include "race.h"
#include "mem.h"
#include "platform.h"

static uint32_t placement[10] = {2, 0, 0xabcdef12, 0, 0, 0, 0, 0x12345678};

int main(void)
{
    MemAllocationRecord *first;
    Mem_InitPools();
    g_raceMemoryPool = Mem_CreatePool("Track");
    if (g_raceMemoryPool != 1)
        ExitProcess(44);
    g_pActivePLC = placement;
    Race_InitTrackSegments();
    if (!g_memPools[1]->pages[0] || g_memPools[0]->pages[0])
        ExitProcess(41);
    first = g_memPools[1]->pages[0]->blocks[0];
    if (!first || first->size != 24 || first->pointer != g_TrackSegmentTable)
        ExitProcess(42);
    if (placement[2] != 0xf12 || placement[7] != 0x678 ||
        g_TrackSegmentTable[0] != 14 || g_TrackSegmentTable[1] != 0xcd ||
        g_TrackSegmentTable[2] != 0xab || g_TrackSegmentTable[3] != 5 ||
        g_TrackSegmentTable[4] != 0x34 || g_TrackSegmentTable[5] != 0x12)
        ExitProcess(43);
    return 0;
}
