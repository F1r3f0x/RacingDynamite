#ifndef IGNITION_RACE_GHOST_SAVE_H
#define IGNITION_RACE_GHOST_SAVE_H
#include "race_collision_capture.h"
#include "race_ghost_scores.h"
#include "game_saved_settings.h"
#pragma pack(push,1)
typedef struct RaceGhostSaveImage {
    int16_t car, track, centiseconds;
    char name[4];
    RaceCaptureRecord records[21600];
    uint16_t unused_tail;
} RaceGhostSaveImage;
#pragma pack(pop)
typedef char RaceGhostSaveImageBytes[(sizeof(RaceGhostSaveImage)==0x49d4c)?1:-1];
typedef char RaceGhostSaveRecords10[(offsetof(RaceGhostSaveImage,records)==10)?1:-1];
typedef char RaceGhostSaveTail[(offsetof(RaceGhostSaveImage,unused_tail)==0x49d4a)?1:-1];
typedef char RaceGhostSaveRecord14[(sizeof(RaceCaptureRecord)==14)?1:-1];
typedef char RaceGhostSaveProgressOffset[(offsetof(MenuPersistentSettings,unknown_4bf673)==0xf3)?1:-1];
typedef char RaceGhostSavePlacesOffset[(offsetof(MenuPersistentSettings,unknown_4bf6b3)==0x133)?1:-1];
void Race_SaveGhostAndStandings(void);
#endif
