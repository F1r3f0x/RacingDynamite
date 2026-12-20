#include "race_dynamics.h"
#include "race_ghost_motion.h"
#include "race_object_state.h"
#include "platform.h"
#include "audio.h"
#include "race.h"

static int32_t model[] = {2, 0, 12, -14, 6, -7, 17, -8};
static uint8_t players[2][76], racers[2][0x484c];
static LisaObjectDescriptor descriptors[2];
static LisaSpatialObject object;

int main(void)
{
    volatile int32_t *mesh = (volatile int32_t *)(g_raceChangedCarMeshScratch + 8000);
    g_soundDisabled = 1;
    g_leaderVehicle4949A4 = 0;
    g_pGamePlayers = players[0];
    players[1][0] = 3;
    g_ghostCarModels5DB000[3] = (const volatile LisaObjectMesh *)model;
    g_pGameRacerStates = racers[0];
    *(double *)racers[1] = 10000.5;
    g_pRaceCarDescriptors5DB02C = descriptors;
    descriptors[1].object = &object;
    Race_ResetVehicleMesh(1);
    if (object.option_a != 101) return 83;
    if (object.mesh != (const LisaObjectMesh *)mesh || object.auxiliary != (void *)1) return 84;
    if (mesh[0] != 2 || mesh[1] || mesh[2] != 14 || mesh[3] != -2 || mesh[4] != 9 ||
        mesh[5] != -8 || mesh[6] != 3 || mesh[7] != -12) return 85;
    if (g_raceSpatialSoundRequest.sample_index != 6 || g_raceSpatialSoundRequest.frequency != 22000) return 86;
    return 0;
}
