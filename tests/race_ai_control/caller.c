#include "race_ai_control.h"
#include "race.h"
#include "menu.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_menuDebugY;
extern uint8_t *g_pRacerStats;
extern void *g_pTrackRoadSequence;
extern void **g_pTrackSplinePointers;
extern void **g_pTrackSplinePointersB;
extern int32_t g_TrackSplineCount;
extern int32_t g_CurrentTrackIndex;
extern int32_t g_NumRacers;

static uint8_t s_racers[2 * 0x484c];
static uint8_t s_players[2 * 0x4c];
static uint8_t s_cams[2 * 0x1d0];
static uint8_t s_stats[2 * 0x7c];
static uint32_t s_roads[16 * 6];
static void *s_ptrs[16][2];
static void *s_ptrs_b[16][2];
static void *s_top[16];
static void *s_top_b[16];
static uint8_t s_nodes[16][0x60];
static void (*volatile s_keep_ai)(int8_t) = Race_UpdateAiController;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int i;
    if (!s_keep_ai) return fail(1);

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_cams, 0, sizeof(s_cams));
    memset(s_stats, 0, sizeof(s_stats));
    memset(s_roads, 0, sizeof(s_roads));
    memset(s_nodes, 0, sizeof(s_nodes));
    for (i = 0; i < 16; ++i) {
        *(int32_t *)(s_nodes[i] + 0x02) = i * 40;
        *(int32_t *)(s_nodes[i] + 0x0a) = -10;
        *(int32_t *)(s_nodes[i] + 0x0e) = i * 40;
        *(int32_t *)(s_nodes[i] + 0x16) = 10;
        *(int32_t *)(s_nodes[i] + 0x1a) = i * 40;
        *(int32_t *)(s_nodes[i] + 0x1e) = -15;
        *(int32_t *)(s_nodes[i] + 0x22) = i * 40;
        *(int32_t *)(s_nodes[i] + 0x26) = 15;
        s_ptrs[i][0] = s_nodes[i];
        s_ptrs[i][1] = 0;
        s_ptrs_b[i][0] = s_nodes[i];
        s_ptrs_b[i][1] = s_nodes[i];
        s_top[i] = s_ptrs[i];
        s_top_b[i] = s_ptrs_b[i];
    }

    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pVehicleCameraStates = s_cams;
    g_pRacerStats = s_stats;
    g_pTrackRoadSequence = s_roads;
    g_pTrackSplinePointers = s_top;
    g_pTrackSplinePointersB = s_top_b;
    g_TrackSplineCount = 16;
    g_CurrentTrackIndex = 0;
    g_NumRacers = 1;

    *(int32_t *)(s_racers + 0x364) = 2;
    *(double *)(s_racers + 0x00) = 80.0;
    *(double *)(s_racers + 0x10) = 0.0;
    *(double *)(s_racers + 0x118) = 10.0;
    *(double *)(s_stats + 0x18) = 0.5;
    *(double *)(s_stats + 0x38) = 0.5;
    *(double *)(s_stats + 0x40) = 0.5;

    g_menuDebugY = 7;
    Race_UpdateAiController(0);
    if (g_menuDebugY != 0) return fail(2);
    if (*(int32_t *)(s_stats + 0x68) != 2) return fail(3);
    return 0;
}
