#ifndef IGNITION_RACE_AI_SETUP_H
#define IGNITION_RACE_AI_SETUP_H
#include <stdint.h>
/* Observed numeric/name views; native style/model/alternate indices stay unchecked.
 * These declarations do not establish original allocation boundaries. */
extern int32_t g_raceAiPreferredModels[4][10];
extern int32_t g_raceAiRankAdjustments[4][11];
extern int32_t g_raceAiModelRankIndex[11];
extern char g_raceAiModelCodes[11][4];
extern const double g_raceAiTuningStyleStep;
extern const double g_raceAiTuningBase;
void Race_SetupAiOpponents(void);
#endif
