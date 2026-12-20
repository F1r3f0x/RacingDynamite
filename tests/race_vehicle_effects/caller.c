#include "race_vehicle_effects.h"
#include "race_object_state.h"
#include "race_vehicle_wreck.h"
#include "lisa_dynamic_object.h"
#include "audio.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_raceTireSmokeEnabled;

static uint8_t s_racers[2 * 0x484c];
static uint8_t s_players[2 * 0x4c];
static RaceWheelModelGeometry s_wheels[8];
static uint8_t s_descs[8 * 32];
static void (__cdecl *volatile s_keep_effects)(void) = Race_UpdateVehicleEffects;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    if (!s_keep_effects) return fail(1);

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_wheels, 0, sizeof(s_wheels));
    memset(s_descs, 0, sizeof(s_descs));

    s_wheels[0].unclassified_04 = 2;
    s_wheels[0].unclassified_08 = 4;

    g_ActiveVehicleIndex = 0;
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pRaceWheelModelGeometry = s_wheels;
    g_pSkidObjectDescriptors = (LisaObjectDescriptor *)s_descs;
    g_skidObjectCursor = 0;
    g_raceSkidMarksEnabled = 0;
    g_raceTireSmokeEnabled = 0;

    /* Pair 1 forced skid, valid material 0 -> activates active1 = 1 and saves corners. */
    *(int32_t *)(s_racers + 0x158) = 0;
    *(int32_t *)(s_racers + 0x2f8) = 1;
    *(double *)(s_racers + 0x48) = 100.0;
    *(double *)(s_racers + 0x50) = 200.0;
    *(double *)(s_racers + 0x08) = 5.0;
    *(int32_t *)(s_racers + 0x2c4) = 60;
    *(int32_t *)(s_racers + 0x2c8) = 200;

    /* Pair 2 inactive (slip=0) -> clears active2 = 0. */
    *(int32_t *)(s_racers + 0x29c) = 1;

    Race_UpdateVehicleEffects();
    if (*(int32_t *)(s_racers + 0x298) != 1) return fail(2);
    if (*(int32_t *)(s_racers + 0x29c) != 0) return fail(3);
    if (*(int32_t *)(s_racers + 0x2c4) != 100 || *(int32_t *)(s_racers + 0x2c8) != 200)
        return fail(4);
    return 0;
}
