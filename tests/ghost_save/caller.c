#include "platform.h"
#include "race_viewport.h"
#include "race_state_reset.h"
#include "race_ghost_save.h"
#include "race_ghost_motion.h"
#include "mem.h"
#include <string.h>
#include <stdio.h>

extern int32_t g_CurrentTrackIndex;
extern char g_raceTrackDisplayName[12];
static uint8_t racers[2 * 0x484c], player[76];
static RaceCaptureRecord records[21600];
static RaceGhostSaveImage saved;

static void (*volatile s_keep_viewport)(double) = Race_RenderViewportFrame;

/* Exercise the real ghost-save callee and exit-state publication without
 * patching raw bytes inside pure-C Race_RenderViewportFrame. */
static void finish(void)
{
    if (!s_keep_viewport)
        ExitProcess(41);
    g_raceExitFlag = 0;
    Race_SaveGhostAndStandings();
    g_raceExitFlag = 2;
    if (g_raceExitFlag != 2)
        ExitProcess(44);
}

int main(void)
{
    FILE *file;
    g_pGameRacerStates = racers;
    g_gameMode = 0;
    g_CurrentTrackIndex = 3;
    g_resetTrack = 4;
    g_NumRacers = 2;
    *(int32_t *)(racers + 0x3a0) = 1;
    *(int32_t *)(racers + 0x484c + 0x3a0) = 8;
    g_gameSavedSettings.unknown_4bf673 = 6;
    finish();
    if (g_gameSavedSettings.unknown_4bf673 != 6 || g_resetSavedPositions[0] != 10 ||
        g_resetSavedPositions[1] != 7)
        return 45;
    if (g_gameSavedSettings.unknown_4bf6b3[1] != -2)
        return 47;

    if (!Mem_InitPools() || !CreateDirectoryA("GHOSTS", NULL))
        return 48;
    g_NumRacers = 1;
    g_gameMode = 2;
    g_ghostDisabledFlag = 0;
    g_pGamePlayers = player;
    player[0] = 9;
    strcpy((char *)player + 60, "ABC");
    strcpy(g_raceTrackDisplayName, "TEST");
    g_pRaceOrderingTrackRecords = (uint8_t *)records;
    g_raceOrderingTrackIndex = 21599;
    records[21598].roll = -123;
    records[21599].progress = 91;
    g_ghostBestTime = 200;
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
