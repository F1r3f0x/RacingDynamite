#include "platform.h"
#include "race_viewport.h"
#include "race_state_reset.h"
#include "race_ghost_save.h"
#include "race_ghost_motion.h"
#include "mem.h"
#include <string.h>
#include <stdio.h>

extern int32_t g_CurrentTrackIndex;
extern char g_raceTrackDisplayName5532A0[12];
static uint8_t racers[2 * 0x484c], player[76];
static RaceCaptureRecord records[21600];
static RaceGhostSaveImage saved;

/* Run the linked viewport's CALL and following exit-state publication.
 * Rebase the relative displacement and return before drawing the wave. */
static void finish(void)
{
    const uint8_t *site = (const uint8_t *)sub_00436990 + (0x437fb7 - 0x436990);
    uint8_t *span;
    DWORD old;
    if (site[0] != 0xe8 || site + 5 + *(int32_t *)(site + 1) != (const uint8_t *)sub_004222B0 ||
        site[5] != 0xc7 || site[6] != 5 || *(uint32_t *)(site + 7) != (uint32_t)&g_raceExitFlag563D88 ||
        *(int32_t *)(site + 11) != 2)
        ExitProcess(41);
    span = VirtualAlloc(NULL, 16, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!span)
        ExitProcess(42);
    memcpy(span, site, 15);
    *(uint32_t *)(span + 1) += (uint32_t)site - (uint32_t)span;
    span[15] = 0xc3;
    if (!VirtualProtect(span, 16, PAGE_EXECUTE_READ, &old))
        ExitProcess(43);
    FlushInstructionCache(GetCurrentProcess(), span, 16);
    g_raceExitFlag563D88 = 0;
    ((void (__cdecl *)(void))span)();
    if (g_raceExitFlag563D88 != 2)
        ExitProcess(44);
    VirtualFree(span, 0, MEM_RELEASE);
}

int main(void)
{
    FILE *file;
    g_pGameRacerStates = racers;
    g_gameMode527F6C = 0;
    g_CurrentTrackIndex = 3;
    g_resetTrack619310 = 4;
    g_NumRacers = 2;
    *(int32_t *)(racers + 0x3a0) = 1;
    *(int32_t *)(racers + 0x484c + 0x3a0) = 8;
    g_gameSavedSettings.unknown_4bf673 = 6;
    finish();
    if (g_gameSavedSettings.unknown_4bf673 != 6 || g_resetSavedPositions563D00[0] != 10 ||
        g_resetSavedPositions563D00[1] != 7)
        return 45;
    if (g_gameSavedSettings.unknown_4bf6b3[1] != -2)
        return 47;

    if (!Mem_InitPools() || !CreateDirectoryA("GHOSTS", NULL))
        return 48;
    g_NumRacers = 1;
    g_gameMode527F6C = 2;
    g_variable5530B8 = 0;
    g_pGamePlayers = player;
    player[0] = 9;
    strcpy((char *)player + 60, "ABC");
    strcpy(g_raceTrackDisplayName5532A0, "TEST");
    g_pRaceOrderingTrackRecords563D7C = (uint8_t *)records;
    g_raceOrderingTrackIndex552F54 = 21599;
    records[21598].roll = -123;
    records[21599].progress = 91;
    g_ghostBestTime525E44 = 200;
    *(double *)(racers + 0x3a4) = 1.25;
    finish();
    file = fopen("GHOSTS\\TEST.GST", "rb");
    if (!file || fread(&saved, 1, sizeof(saved), file) != sizeof(saved) || fgetc(file) != EOF)
        return 49;
    fclose(file);
    if (saved.car != 9 || saved.track != 3 || saved.centiseconds != 125 || strcmp(saved.name, "ABC") ||
        saved.records[21599].roll != -123 || saved.records[21599].progress != 91 || saved.unused_tail)
        return 50;
    return 0;
}
