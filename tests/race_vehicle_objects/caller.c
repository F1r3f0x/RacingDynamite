#include <stdint.h>
#include "platform.h"
#include "race.h"
#include "race_object_state.h"
#include "race_vehicle_object_update.h"

static uint8_t s_racers[0x484c];
static uint8_t s_players[76];
static uint8_t s_body[32], s_wheels[128], s_shadow[32], s_model7[32], s_names[32];
static uint8_t s_wheel_geom[256];
static LisaSpatialObject s_dummy_obj;

int main(void)
{
    int i;
    for (i = 0; i < (int)sizeof(s_racers); ++i) s_racers[i] = 0;
    for (i = 0; i < (int)sizeof(s_players); ++i) s_players[i] = 0;
    for (i = 0; i < 32; ++i) { s_body[i] = 0; s_shadow[i] = 0; s_model7[i] = 0; s_names[i] = 0; }
    for (i = 0; i < 128; ++i) s_wheels[i] = 0;
    for (i = 0; i < (int)sizeof(s_wheel_geom); ++i) s_wheel_geom[i] = 0;
    for (i = 0; i < 4; ++i) ((LisaObjectDescriptor *)s_wheels)[i].object = &s_dummy_obj;

    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pRaceCarDescriptors5DB02C = (LisaObjectDescriptor *)s_body;
    g_pRaceWheelDescriptors552FBC = (LisaObjectDescriptor *)s_wheels;
    g_pRaceShadowDescriptors552F20 = (LisaObjectDescriptor *)s_shadow;
    g_pRaceModel7Descriptors552F70 = (LisaObjectDescriptor *)s_model7;
    g_pCarNameHandles553788 = s_names;
    g_pRaceWheelModelGeometry563DA4 = (void *)s_wheel_geom;
    g_raceObjectUpdateSuppression54F930 = 1;

    *(double *)(s_racers + 0x00) = -100.0;
    *(double *)(s_racers + 0x08) = 50.0;
    *(double *)(s_racers + 0x10) = 200.0;
    *(double *)(s_racers + 0x120) = 20.0;

    Race_UpdateVehicleObjects(0);
    if (((LisaObjectDescriptor *)s_shadow)->position_x != 28000) {
        return 86;
    }
    return 0;
}
