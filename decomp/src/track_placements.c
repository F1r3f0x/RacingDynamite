/* Windows placement and mesh loading and model registration. Original filename unknown. */
#include "menu.h"
#include "race_asset_paths.h"
#include "track_placements.h"
#include "race.h"
#include "mem.h"
#include "log.h"
#include <io.h>
#include <stdio.h>
#include <stdlib.h>

extern uint32_t * volatile g_trackCarsPlacements; /* VA 0x00552FC8. */
typedef char Track_PlacementPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Track_PlacementLongSize[(sizeof(long) == 4) ? 1 : -1];

/* Adjacent placement and mesh format tables at VAs 0x00498B78 and 0x00498B98. */
typedef struct RaceMeshFormats {
    char cars[12];
    char track[16];
} RaceMeshFormats;
typedef char RaceMeshFormatsLayout[(offsetof(RaceMeshFormats, track) == 12 &&
    sizeof(RaceMeshFormats) == 28) ? 1 : -1];
char g_racePlacementFormats[2][16] = { "CARS\\CARS.PLC", "LEVELS\\%s%s.PLC" };
RaceMeshFormats g_raceMeshFormats = { "%sCARS.MSH", "LEVELS\\%s%s.MSH" };

/* @original Race_LoadTrackPlacements (IGN_WIN.EXE @ 0x00419A90, original source unknown) */
void Race_LoadTrackPlacements(void)
{
    char path[52];
    int file;
    int32_t size;
    uint32_t *buffer;

    sprintf(path, g_racePlacementFormats[1], g_currentTrackDir, g_currentTrackBaseName);
    file = _open(path, 0x8000);
    if (file < 0) {
        Log_Printf("Error while trying to read %s\n", path);
        exit(1);
    }
    size = (int32_t)_filelength(file);
    buffer = (uint32_t *)Mem_Alloc(g_raceMemoryPool, (uint32_t)size);
    g_pActivePLC = buffer;
    g_raceMemoryBytesAllocated = (int32_t)((uint32_t)g_raceMemoryBytesAllocated + (uint32_t)size);
    if (buffer == 0) {
        Mem_FatalOutOfMemory();
        buffer = g_pActivePLC;
    }
    g_pActivePLC = buffer;
    (void)_read(file, buffer, (uint32_t)size);
    (void)_close(file);

    sprintf(path, g_racePlacementFormats[0]);
    file = _open(path, 0x8000);
    if (file < 0) {
        Log_Printf("Error while trying to read %s\n", path);
        exit(1);
    }
    size = (int32_t)_filelength(file);
    buffer = (uint32_t *)Mem_Alloc(g_raceMemoryPool, (uint32_t)size);
    g_trackCarsPlacements = buffer;
    g_raceMemoryBytesAllocated = (int32_t)((uint32_t)g_raceMemoryBytesAllocated + (uint32_t)size);
    if (buffer == 0) {
        Mem_FatalOutOfMemory();
        buffer = g_trackCarsPlacements;
    }
    g_trackCarsPlacements = buffer;
    (void)_read(file, buffer, (uint32_t)size);
    (void)_close(file);
}

/*
 * @original Race_LoadMeshFiles (IGN_WIN.EXE @ 0x00419BD0, original source unknown)
 * @fidelity EXACT
 */
void Race_LoadMeshFiles(void)
{
    char path[52];
    int file;
    int32_t size;
    uint32_t *buffer;

    sprintf(path, g_raceMeshFormats.track, g_currentTrackDir, g_currentTrackBaseName);
    file = _open(path, 0x8000);
    if (file < 0) {
        Log_Printf("Error while trying to read %s\n", path);
        exit(1);
    }
    size = (int32_t)_filelength(file);
    buffer = (uint32_t *)Mem_Alloc(g_raceMemoryPool, (uint32_t)size);
    g_pActiveMSH = buffer;
    g_raceMemoryBytesAllocated = (int32_t)((uint32_t)g_raceMemoryBytesAllocated + (uint32_t)size);
    if (buffer == NULL) {
        Mem_FatalOutOfMemory();
        buffer = g_pActiveMSH;
    }
    g_pActiveMSH = buffer;
    (void)_read(file, buffer, (uint32_t)size);
    (void)_close(file);

    sprintf(path, g_raceMeshFormats.cars, g_raceCarAssetDirectory);
    file = _open(path, 0x8000);
    if (file < 0) {
        Log_Printf("Error while trying to read %s\n", path);
        exit(1);
    }
    size = (int32_t)_filelength(file);
    buffer = (uint32_t *)Mem_Alloc(g_raceMemoryPool, (uint32_t)size);
    g_pCarsMSH = buffer;
    g_raceMemoryBytesAllocated = (int32_t)((uint32_t)g_raceMemoryBytesAllocated + (uint32_t)size);
    if (buffer == NULL) {
        Mem_FatalOutOfMemory();
        buffer = g_pCarsMSH;
    }
    g_pCarsMSH = buffer;
    (void)_read(file, buffer, (uint32_t)size);
    (void)_close(file);
}

/*
 * @original Race_InitTrackModelGroups (IGN_WIN.EXE @ 0x00420090, original source unknown)
 * @fidelity EXACT
 */
void Race_InitTrackModelGroups(void)
{
    enum { PLACEMENT_WORDS = 5, MODEL_GROUP = 250 };
    int32_t index;

    Menu_ClearItemGroups();
    for (index = 0; index < (int32_t)*g_pActivePLC; ++index) {
        /* PLC begins with a count. The model offset and type follow it
         * at words one and two for each five-word placement. */
        const uint32_t *cursor = (const uint32_t *)((uintptr_t)g_pActivePLC +
            (uint32_t)index * PLACEMENT_WORDS * sizeof(*cursor));
        if (cursor[2] == MODEL_GROUP) {
            const uint32_t *mesh = g_pActiveMSH;
            uint32_t word_offset = cursor[1];
            Menu_AddItemGroup((const int32_t *)((uintptr_t)mesh +
                word_offset * sizeof(*mesh)), 0);
        }
    }
}
