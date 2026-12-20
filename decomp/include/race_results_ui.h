#ifndef IGNITION_RACE_RESULTS_UI_H
#define IGNITION_RACE_RESULTS_UI_H
#include "race.h"
#include <stddef.h>
typedef struct RaceResultsUiFrame {
    Point2D position;
    uint32_t retained_gap;
    int32_t half_height;
    volatile int32_t ranked_players[8];
    char swap_name[4];
    int32_t eighth_height;
    char text[48];
    int32_t score_work[9];
    char retry[40], quit[40];
} RaceResultsUiFrame;
typedef char ResultsUi220[(sizeof(RaceResultsUiFrame)==220)?1:-1];
typedef char ResultsUiRanks16[(offsetof(RaceResultsUiFrame,ranked_players)==16)?1:-1];
typedef char ResultsUiSwap48[(offsetof(RaceResultsUiFrame,swap_name)==48)?1:-1];
typedef char ResultsUiText56[(offsetof(RaceResultsUiFrame,text)==56)?1:-1];
typedef char ResultsUiScores104[(offsetof(RaceResultsUiFrame,score_work)==104)?1:-1];
typedef char ResultsUiRetry140[(offsetof(RaceResultsUiFrame,retry)==140)?1:-1];
typedef char ResultsUiQuit180[(offsetof(RaceResultsUiFrame,quit)==180)?1:-1];
typedef char ResultsUiNoExtendedC[(sizeof(long double)==8)?1:-1];
int32_t Race_UpdateResultsUi(void);
extern volatile int32_t g_resultsRankedPlayers[];
extern volatile int32_t g_resultsTotalPoints[];
extern volatile uint32_t g_resultsState601664;
#endif
