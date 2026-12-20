/* Windows ghost-file completion and championship state; filename unknown. */
#include "race_ghost_save.h"
#include "race.h"
#include "race_ghost_motion.h"
#include "race_state_reset.h"
#include "race_teardown.h"
#include "platform.h"
#include "mem.h"
#include "file.h"
#include "log.h"
#include "crt_exit.h"
#include <stdio.h>
extern int32_t g_CurrentTrackIndex;
extern char g_raceTrackDisplayName5532A0[12];
extern char g_logStringFormat[];
const double g_ghostSaveSecondsPerCentisecond=0.01; /* VA00479A40 */
const double g_ghostSaveCentisecondsPerSecond=100.0; /* VA00479A48 */
char g_ghostSaveError[]="Error while saving ghostcar!\n"; /* VA004991B0 */
/* Nine authenticated DWORDs at492A24, a consumed physical view, not an
 * inferred allocation bound. Rank0 reads the preceding1.3 high DWORD;
 * ranks7/8 read the following3/7 cells. No new index guard is installed. */
RaceGhostStyleScores g_raceGhostStyleScores={{1.0,1.15,1.3,1.3},{10,7,5,3,2,1,3,7}};
char g_ghostSaveFilenameFormat[]="GHOSTS\\%s.GST"; /* VA00499164, shared loader/saver owner. */

/* @original Race_SaveGhostAndStandings (IGN_WIN.EXE @ 0x004222B0, original source unknown) */
void Race_SaveGhostAndStandings(void)
{
    char filename[52];
    RaceGhostSaveImage *image;
    int32_t pool, progress, count, rank, i;
    uint32_t offset, source, component;
    int16_t sample;
    uint8_t *racer;
    const volatile int32_t *racer_count = &g_NumRacers;

    if (g_gameMode527F6C == 2 && !g_variable5530B8 &&
        g_ghostBestTime525E44 * g_ghostSaveSecondsPerCentisecond >
            *(double *)(g_pGameRacerStates + 0x3a4)) {
        /* Fill only the pose, leaving each progress word in place. Index
         * zero deliberately reads the record before the buffer. */
        i = g_raceOrderingTrackIndex552F54;
        if (i < 21600) {
            offset = (uint32_t)i * sizeof(RaceCaptureRecord);
            do {
                for (component = 0; component < 12; component += 2) {
                    source = ((uint32_t)g_raceOrderingTrackIndex552F54 - 1u)
                        * sizeof(RaceCaptureRecord);
                    sample = *(volatile int16_t *)(g_pRaceOrderingTrackRecords563D7C + source + component);
                    *(volatile int16_t *)(g_pRaceOrderingTrackRecords563D7C + offset + component) = sample;
                }
                offset += sizeof(RaceCaptureRecord);
            } while ((int32_t)offset < 21600 * 14);
        }

        pool = Mem_CreatePool(NULL);
        image = Mem_Calloc(pool, sizeof(*image));
        image->car = (int16_t)*(int32_t *)g_pGamePlayers;
        image->track = (int16_t)g_CurrentTrackIndex;
        image->centiseconds = (int16_t)(__int64)(*(double *)(g_pGameRacerStates + 0x3a4)
            * g_ghostSaveCentisecondsPerSecond);
        sprintf(image->name, g_logStringFormat, g_pGamePlayers + 0x3c);
        /* Serialize all seven words, retaining the final calloc padding. */
        for (offset = 0; offset < sizeof(image->records); offset += 2) {
            sample = *(volatile int16_t *)(g_pRaceOrderingTrackRecords563D7C + offset);
            *(volatile int16_t *)((uint8_t *)image->records + offset) = sample;
        }
        sprintf(filename, g_ghostSaveFilenameFormat, g_raceTrackDisplayName5532A0);
        if (!File_Write(filename, image, sizeof(*image))) {
            Log_Printf(g_ghostSaveError);
            exit(1);
        }
        Mem_DestroyPool(pool);
    }

    if (!g_gameMode527F6C && (int32_t)g_resetTrack619310 > g_CurrentTrackIndex) {
        progress = (int32_t)((uint32_t)g_gameSavedSettings.unknown_4bf673 + 1u);
        g_gameSavedSettings.unknown_4bf673 = progress;
        if (progress > 6)
            g_gameSavedSettings.unknown_4bf673 = 6;

        count = *racer_count;
        if (count > 0) {
            racer = g_pGameRacerStates;
            for (i = 0; i < count; ++i, racer += 0x484c) {
                rank = *(int32_t *)(racer + 0x3a0);
                g_resetSavedPositions563D00[i] += (uint32_t)g_ghostSavePointWords[rank];
            }
            if (*racer_count > 0) {
                racer = g_pGameRacerStates;
                count = *racer_count;
                for (i = 0; i < count; ++i, racer += 0x484c) {
                    rank = *(int32_t *)(racer + 0x3a0);
                    g_gameSavedSettings.unknown_4bf6b3[i] = (int32_t)(6u - (uint32_t)rank);
                }
            }
        }
    }
    Race_SaveSettings();
}
