#include "platform.h"
#include "mem.h"
#include "race.h"
#include "renderer.h"
#include "log.h"
#include <stdlib.h>

static uint8_t lookup, shade;
static uint32_t placements[11] = {2, 0, 0xabcdef12, 0, 0, 0, 0, 0x12345678};
static void (*volatile second_stage)(void) = Race_LoadStage2;

/* The empty fixture directory forces the settings read to exit. Inspect
 * the real pool and shared state at that boundary, before CRT teardown. */
static void check_load(void)
{
    MemAllocationRecord *records;
    unsigned i;
    if (g_gameRaceLoadStage != 1 || g_raceMemoryPool != 1 ||
        g_spriteRenderLookup != &lookup || g_IsSplitScreen ||
        !g_pGameSurfaceBuffer || !g_pGamePlayers)
        ExitProcess(51);
    records = g_memPools[1]->pages[0]->blocks[0];
    if (records[0].size != 488000u || records[0].pointer != g_pGameSurfaceBuffer ||
        records[1].size != 836u || records[1].pointer != g_pGamePlayers)
        ExitProcess(52);
    for (i = 0; i < 836; ++i)
        if (g_pGamePlayers[i])
            ExitProcess(53);
    if ((uint32_t)g_raceMemoryBytesAllocated != 0x244u)
        ExitProcess(54);
    ExitProcess(0);
}

int main(void)
{
    MemAllocationRecord *records;
    unsigned source, destination;
    if (second_stage != Race_LoadStage2 || !Mem_InitPools())
        return 41;
    g_raceMemoryPool = Mem_CreatePool("Packed placements");
    g_pActivePLC = placements;
    g_raceMemoryBytesAllocated = 100;
    Race_InitTrackSegments();
    records = g_memPools[1]->pages[0]->blocks[0];
    if (records[0].size != 24 || records[0].pointer != g_TrackSegmentTable || g_raceMemoryBytesAllocated != 100)
        return 42;
    if (placements[2] != 0xf12 || placements[7] != 0x678 ||
        g_TrackSegmentTable[0] != 14 || g_TrackSegmentTable[1] != 0xcd ||
        g_TrackSegmentTable[2] != 0xab || g_TrackSegmentTable[3] != 5 ||
        g_TrackSegmentTable[4] != 0x34 || g_TrackSegmentTable[5] != 0x12)
        return 43;
    g_pShadeTable = &shade;
    Race_InitTransparencyTable();
    if (g_raceMemoryBytesAllocated != 0x20064)
        return 44;
    if (records[1].size != 0x20000 || g_pLisaTransparencyLUT != g_pRaceTextureRawBuffer ||
        (uintptr_t)g_pRaceTextureRawBuffer != (((uintptr_t)records[1].pointer + 65535u) & 0xffff0000u) ||
        g_pLisaShadeTable != &shade)
        return 45;
    for (source = 0; source < 256; ++source)
        for (destination = 0; destination < 256; ++destination)
            if (g_pLisaTransparencyLUT[source*256 + destination] != (source ? source : destination))
                return 46;
    if (!Mem_DestroyPool(1))
        return 47;

    g_gameMainState = g_gameMenuState = g_gameInRace = 0;
    g_gameRaceLoadStage = 1;
    g_IsSplitScreen = 19;
    g_raceMemoryBytesAllocated = -256;
    g_pGameColorLookup = &lookup;
    g_logEchoToStdout = 1;
    if (!Log_Init() || atexit(check_load))
        return 48;
    Game_StateDispatcher();
    ExitProcess(49);
    return 49;
}
