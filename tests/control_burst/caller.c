/* Enter through the pending-burst branch of the production transition parent. */
#include "main.h"
#include "platform.h"
extern int32_t g_soundDisabled;
#include "race_vehicle_transition_parent.h"
#include "race_vehicle_wreck.h"

extern int32_t g_raceSmokeFrames[18][4];
static uint8_t car[18508], camera[464], player[76];

int main(void)
{
    int i, next;
    const SceneryParticle *p;

    g_pGamePlayers = player;
    g_pGameRacerStates = car;
    g_pVehicleCameraStates = camera;
    g_ActiveVehicleIndex = g_leaderVehicle4949A4 = g_IsSplitScreen = 0;
    g_soundDisabled = 1;
    memset(g_SceneryParticles, 0, sizeof(g_SceneryParticles));
    memset((void *)&g_raceParticleScratch, 0x5a, 100);
    player[0] = 3;
    car[0x550] = 1;
    car[0x5c4] = 7;
    srand(13);
    for (i = 0; i < 50; ++i) rand();
    next = rand();
    srand(13);
    Race_UpdateVehicleTransitionParent();
    if (car[0x550] || car[0x5c4] || rand() != next || g_SceneryParticles[10].type) return 71;
    for (i = 0; i < 10; ++i) {
        p = &g_SceneryParticles[i];
        if (p->type != 1 || p->field_60 != 0x5a5a5a5a || p->field_24 != 4 ||
            p->rot_z != (int32_t)g_raceSmokeFrames[9]) return 72;
        if (p->field_58 != 50) return 73;
    }
    return 0;
}
