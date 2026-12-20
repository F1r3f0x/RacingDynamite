#include <stdint.h>
#include "race_vehicle_wreck.h"
#include "race.h"
#include "race_object_state.h"

extern uint8_t *g_pGamePlayers;

static uint8_t s_racers[0x5000];
static uint8_t s_players[256];
static uint8_t s_descs[256];

int main(void)
{
    SceneryParticle p;
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < (int)sizeof(s_descs); ++i) s_descs[i] = 0;
    for (i = 0; i < (int)sizeof(p); ++i) ((uint8_t *)&p)[i] = 0;

    p.type = 7;
    p.vel_x = 0;
    p.vel_y = 50;
    p.vel_z = 100;

    g_ActiveVehicleIndex = 0;
    g_NumRacers = 1;
    g_pGamePlayers = s_players;
    g_pGameRacerStates = s_racers;
    g_pRaceCarDescriptors5DB02C = (LisaObjectDescriptor *)s_descs;
    g_pRaceWheelDescriptors552FBC = (LisaObjectDescriptor *)s_descs;
    g_pRaceShadowDescriptors552F20 = (LisaObjectDescriptor *)s_descs;
    g_pRaceModel7Descriptors552F70 = (LisaObjectDescriptor *)s_descs;

    Race_UpdateWreckParticleType7(&p, 0);
    if (p.vel_y != 51) return 86;
    return 0;
}
