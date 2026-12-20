#ifndef IGNITION_RACE_RESULTS_HELPERS_H
#define IGNITION_RACE_RESULTS_HELPERS_H
#include "race.h"
#include <stddef.h>
typedef struct ResultsPromptFrame {
    Point2D position;
    uint32_t retained_gap;
    volatile int32_t ranked_racers[8];
} ResultsPromptFrame;
typedef struct ResultsSpeedFrame {
    int32_t temporary, origin_x;
    Point2D position;
    uint32_t retained_gap;
    int32_t x0, y0, y1;
    char text[12];
} ResultsSpeedFrame;
typedef char ResultsPrompt44[(sizeof(ResultsPromptFrame)==44)?1:-1];
typedef char ResultsPromptRanks12[(offsetof(ResultsPromptFrame,ranked_racers)==12)?1:-1];
typedef char ResultsSpeed44[(sizeof(ResultsSpeedFrame)==44)?1:-1];
typedef char ResultsSpeedText32[(offsetof(ResultsSpeedFrame,text)==32)?1:-1];
typedef char ResultsFont1600[(sizeof(FontSlot)==1600 && offsetof(FontSlot,alignment)==4)?1:-1];
typedef char ResultsNoExtendedC[(sizeof(long double)==8)?1:-1];
void Race_DrawResultsPrompt(void);
void Race_DrawSpeedometer(int32_t player_index);
#endif
