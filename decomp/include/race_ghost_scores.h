#ifndef IGNITION_RACE_GHOST_SCORES_H
#define IGNITION_RACE_GHOST_SCORES_H
#include <stdint.h>
#include <stddef.h>
/* Original initialized64-byte span. Rank0 is style3's high DWORD. */
#pragma pack(push,4)
typedef struct RaceGhostStyleScores {
    double grip[4];
    int32_t points[8];
} RaceGhostStyleScores;
#pragma pack(pop)
extern RaceGhostStyleScores g_raceGhostStyleScores;
enum { RACE_GHOST_SCORE_WORD_OFFSET=offsetof(RaceGhostStyleScores,points)-4 };
#define g_ghostSavePointWords ((int32_t *)(void *)((uint8_t *)&g_raceGhostStyleScores+RACE_GHOST_SCORE_WORD_OFFSET))
typedef char RaceGhostStyleScores64[(sizeof(RaceGhostStyleScores)==64)?1:-1];
typedef char RaceGhostStyleScoresOverlap28[(offsetof(RaceGhostStyleScores,points)==32 && RACE_GHOST_SCORE_WORD_OFFSET==28)?1:-1];
#endif
