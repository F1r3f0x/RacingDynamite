#include <stdint.h>
#include "platform.h"
#include "race.h"
#include "race_object_state.h"

extern void Race_UpdateWreckParticle(SceneryParticle *particle, int32_t slot);

static uint8_t s_racers[0x484c];
static SceneryParticle s_particle;

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_particle); ++i) ((uint8_t *)&s_particle)[i] = 0;

    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = s_racers;
    g_NumRacers = 0;
    s_particle.pos_x = 1;
    s_particle.pos_y = 2;
    s_particle.pos_z = 3;
    s_particle.vel_x = 0;
    s_particle.vel_y = 5;
    s_particle.vel_z = 100;

    Race_UpdateWreckParticle(&s_particle, 0);
    if (s_particle.vel_y != 6 || *(int32_t *)(s_racers + 0x538) != 0x40590000) {
        return 86;
    }
    return 0;
}
