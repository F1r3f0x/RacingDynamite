#include "race_road_sequence.h"
#include "race.h"
#include "menu.h"
#include "mem.h"
#include <string.h>

extern volatile RaceRoadPlacementIndex * volatile g_roadPlacementLookup553784;
extern volatile int32_t g_roadCandidateCount553074;

static int32_t s_plc[1 + 4 * 5];
static int32_t s_msh[4 * 24];
static int32_t (*volatile s_keep_road)(void) = Race_BuildRoadSequence;

static int fail(int code) { (void)code; return 86; }

static void init_node(int idx, int type, int x, int y, int z)
{
    int base = idx * 24;
    s_plc[1 + idx * 5 + 0] = base;
    s_plc[1 + idx * 5 + 1] = type;
    s_plc[1 + idx * 5 + 2] = x;
    s_plc[1 + idx * 5 + 3] = y;
    s_plc[1 + idx * 5 + 4] = z;

    s_msh[base + 0] = 3;
    s_msh[base + 1] = 1;
    s_msh[base + 2] = 0;  s_msh[base + 3] = 0; s_msh[base + 4] = 0;
    s_msh[base + 5] = 6;  s_msh[base + 6] = 0; s_msh[base + 7] = 0;
    s_msh[base + 8] = 0;  s_msh[base + 9] = 0; s_msh[base + 10] = 6;
    s_msh[base + 11] = (1 << 16);
    s_msh[base + 12] = 0;
    s_msh[base + 13] = 1;
    s_msh[base + 14] = 2;
}

int main(void)
{
    if (!s_keep_road) return fail(1);
    if (!Mem_InitPools()) return fail(2);

    memset(s_plc, 0, sizeof(s_plc));
    memset(s_msh, 0, sizeof(s_msh));
    s_plc[0] = 4;
    init_node(0, 0, 0, 0, 0);
    init_node(1, 1, 100, 0, 0);
    init_node(2, 2, 100, 0, 100);
    init_node(3, 2, 0, 0, 100);

    g_pActivePLC = s_plc;
    g_pActiveMSH = s_msh;
    g_roadCandidateCount553074 = 0;
    g_TrackSplineCount = 0;

    if (Race_BuildRoadSequence() != 0) return fail(3);
    if (g_roadCandidateCount553074 != 4) return fail(4);
    if (g_TrackSplineCount != 3) return fail(5);
    return 0;
}
