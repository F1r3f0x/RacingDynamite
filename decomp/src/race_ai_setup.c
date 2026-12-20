/* Complete original AI model/name/tuning setup; filename unproven. */
#include "race_ai_setup.h"
#include "track_spline_load.h"
#include "platform.h"
#include "race.h"
#include "input_joystick_controls.h"
#include <stdio.h>
extern char g_logStringFormat[];
int32_t g_raceAiPreferredModels[4][10]={
    {1,3,5,0,2,6,9,4,7,8},
    {6,1,4,8,7,3,9,0,5,2},
    {9,6,1,3,5,4,7,0,8,2},
    {9,6,1,3,5,4,7,0,8,2}
};
int32_t g_raceAiRankAdjustments[4][11]={
    {0,-8,-3,-6,-9,-6,-4,-7,-13,-7,-16},
    {0,-1,3,1,-3,-2,5,-3,-5,0,-5},
    {0,6,8,7,7,6,8,5,2,7,0},
    {0,9,10,9,10,8,12,7,7,10,4}
};
int32_t g_raceAiModelRankIndex[11]={8,3,10,5,4,6,2,7,9,1,0};
#pragma data_seg(".RTEXT$U1")
char g_raceAiModelCodes[11][4]={"COO","BAN","VAC","ENF","RED","BUS","MON","BUG","SMO","VEG","IGN"};
#pragma data_seg()
const double g_raceAiTuningStyleStep=0.19; /* VA00479830 */
const double g_raceAiTuningBase=0.4; /* VA00479838 */
typedef char RaceAiCode4[(sizeof(g_raceAiModelCodes[0])==4)?1:-1];

/* @original Race_SetupAiOpponents (IGN_WIN.EXE @ 0x004196A0, original source unknown)
 * Behavioral review in tracking/behavior/0x196a0.json.
 */
void Race_SetupAiOpponents(void)
{
    int32_t occupied[8], count = 0;
    int32_t primary = 0, alternate = 5;
    int32_t i, j, model, style, rank, type;
    volatile int32_t *player, *adjustment;
    const int32_t *preferences;

    /* Only types 0 and 2 reserve models. AI assignments never join this list. */
    for (i = 0; i < g_NumRacers; ++i) {
        player = (volatile int32_t *)(g_pGamePlayers + i * 0x4c);
        type = player[1];
        if (type == 0 || type == 2)
            occupied[count++] = player[0];
    }

    for (i = 0; i < g_NumRacers; ++i) {
        player = (volatile int32_t *)(g_pGamePlayers + i * 0x4c);
        if (player[1] != 1)
            continue;
        preferences = g_raceAiPreferredModels[g_raceTrackStyle563CE8];
        model = preferences[primary++];
        for (j = 0; j < count; ++j) {
            if (occupied[j] == model) {
                model = preferences[alternate++];
                j = -1; /* Check each replacement against every reservation. */
            }
        }
        player[0] = model;
    }

    for (i = 0; i < g_NumRacers; ++i) {
        player = (volatile int32_t *)(g_pGamePlayers + i * 0x4c);
        if (player[1] == 1)
            sprintf((char *)player + 0x3c, g_logStringFormat, g_raceAiModelCodes[player[0]]);
    }

    for (i = 0; i < g_NumRacers; ++i) {
        player = (volatile int32_t *)(g_pGamePlayers + i * 0x4c);
        adjustment = (volatile int32_t *)(g_pGameRacerStates + i * 0x484c + 0x524);
        if (player[1] != 1) {
            *adjustment = 0;
            continue;
        }
        model = player[0];
        style = g_raceTrackStyle563CE8;
        rank = g_raceAiModelRankIndex[model];
        *adjustment = g_raceAiRankAdjustments[style][rank];
        player = (volatile int32_t *)(g_pGamePlayers + i * 0x4c);
        style = g_raceTrackStyle563CE8;
        g_trackSplineModelTuning[player[0]].values[5].value =
            style * g_raceAiTuningStyleStep + g_raceAiTuningBase;
    }
}
