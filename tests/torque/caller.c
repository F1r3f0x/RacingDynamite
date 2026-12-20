#include "platform.h"
#include "race.h"
#include "race_vehicle_setup.h"
#include "race_gear_selection.h"
#include "track_placements.h"
#include "mem.h"

extern int32_t g_racePowertrainParameters[12][3][8];
static uint32_t placements[1 + 55 * 5], mesh[8];
static uint8_t players[11 * 76];

int main(void)
{
    int i, model, row;
    int32_t *parameters;
    if (!Mem_InitPools())
        return 41;
    g_raceMemoryPool = 0;
    g_pGamePlayers = players;
    players[10 * 76 + 4] = 1;
    g_NumRacers = 0;
    g_pCarsMSH = mesh;
    g_trackCarsPlacements = placements;
    placements[0] = 55;
    for (i = 0; i < 55; ++i)
        placements[2 + 5 * i] = (i / 5) * 10 + i % 5;

    /* Zero racers still builds all eleven models, including alternate curves. */
    Race_SetupVehicles();
    for (model = 0; model < 11; ++model) {
        for (row = 0; row < 3; ++row) {
            parameters = g_racePowertrainParameters[model == 10 ? 11 : model][row];
            if (g_raceTorqueCurves[model][row][0] != parameters[1])
                return 46;
            if (g_raceTorqueCurves[model][row][199] != parameters[7])
                return 47;
        }
    }
    /* A full-width last ordinate changes the interior before narrowing. */
    g_racePowertrainParameters[0][0][7] = 65539;
    Race_SetupVehicles();
    if (g_raceTorqueCurves[0][0][100] != 21023 || g_raceTorqueCurves[0][0][199] != 3)
        return 48;
    Mem_ShutdownPools();
    return 0;
}
