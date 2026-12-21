#include <stdint.h>
#include <stdio.h>
#include <direct.h>
#include "track_spline_load.h"
#include "race.h"
#include "game_saved_settings.h"

extern int32_t g_TrackSplineCount;
extern uint8_t *g_pGamePlayers;

static uint8_t s_players[256];
static uint8_t s_racers[0x5000];
static int32_t s_plc[16];
static int32_t s_msh[64];
static uint8_t s_roads[64];

int main(void)
{
    int i;
    FILE *fp;
    uint8_t rec[504];

    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < 16; ++i) s_plc[i] = 0;
    for (i = 0; i < 64; ++i) s_msh[i] = 0;
    for (i = 0; i < (int)sizeof(s_roads); ++i) s_roads[i] = 0;
    for (i = 0; i < (int)sizeof(rec); ++i) rec[i] = 0;

    rec[0] = 7;
    *(int16_t *)(rec + 1) = 0;
    *(int16_t *)(rec + 23) = 1;
    rec[109] = 0;

    _mkdir("LEVELS");
    fp = fopen("LEVELS\\TRK01.TRI", "wb");
    if (!fp) return 10;
    fwrite(rec, 1, sizeof(rec), fp);
    fclose(fp);

    s_plc[0] = 1;
    s_msh[0] = 2;
    s_msh[1] = 1;
    s_msh[2] = 0; s_msh[3] = 0; s_msh[4] = 0;
    s_msh[5] = 100; s_msh[6] = 20; s_msh[7] = 50;
    *(int32_t *)(s_roads + 0) = 0;
    *(int32_t *)(s_roads + 12) = -1;

    g_currentTrackDir[0] = 'T'; g_currentTrackDir[1] = 'R'; g_currentTrackDir[2] = 'K'; g_currentTrackDir[3] = 0;
    g_currentTrackBaseName[0] = '0'; g_currentTrackBaseName[1] = '1'; g_currentTrackBaseName[2] = 0;

    g_NumRacers = 2;
    g_TrackSplineCount = 1;
    g_gameSavedSettings.difficulty_tier = 0;
    g_pGamePlayers = s_players;
    g_pGameRacerStates = s_racers;
    g_pActivePLC = s_plc;
    g_pActiveMSH = (uint32_t *)s_msh;
    g_pTrackRoadSequence = s_roads;

    Race_LoadTrackSplines();
    if (g_trackSplineOrder[3] != 6) return 86;
    return 0;
}
