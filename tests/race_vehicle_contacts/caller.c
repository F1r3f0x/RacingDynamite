#include "race_vehicle_contacts.h"
#include "race.h"
#include "menu.h"
#include "menu_spatial_raycast.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_physicsTransformSoundCooldown;
extern volatile uint32_t g_resetWord5285D0;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_gameMode527F6C;
extern volatile int32_t g_IsSplitScreen;
extern volatile int32_t g_raceTrackStyle563CE8;

static uint8_t s_racers[0x484c];
static uint8_t s_players[0x4c];
static uint8_t s_cams[0x1d0];
static uint8_t s_grid_cell[64];
static void (*volatile s_keep_contacts)(int32_t, int32_t) = Race_ResolveVehicleContacts;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int i;
    int32_t *r_mat;
    double *r_d;

    if (!s_keep_contacts) return fail(1);

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_cams, 0, sizeof(s_cams));
    memset(s_grid_cell, 0, sizeof(s_grid_cell));

    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pVehicleCameraStates = s_cams;
    g_resetWord5285D0 = 0;
    g_TrackSplineCount = 40;
    g_gameMode527F6C = 0;
    g_IsSplitScreen = 0;
    g_raceTrackStyle563CE8 = 0;

    g_menuSpatialGridCellW = 100;
    g_menuSpatialGridCellH = 100;
    g_menuSpatialGridCols = 1;
    g_menuSpatialGridCells = (int32_t *)s_grid_cell;
    memset((void *)&g_menuSpatialRayResult, 0, sizeof(g_menuSpatialRayResult));
    g_menuSpatialRayResult.normal_y = 1;
    g_menuSpatialRayResult.option_b = 0;
    g_menuSpatialRayResult.option_a = 0;

    r_mat = (int32_t *)(s_racers + 0x150);
    for (i = 0; i < 4; ++i) r_mat[i] = 5;
    *(int32_t *)(s_racers + 0x364) = 12;
    *(int32_t *)(s_racers + 0x36c) = 3;
    *(int32_t *)(s_racers + 0x608) = 2;
    *(double *)(s_racers + 0x5cc) = 1.0;

    /* Call with contact_event == 0 and cooldown == 10: must decrement cooldown to 9,
     * shift old materials 5 into 0x160..0x16c, set new materials to -1, and bump 0x608. */
    g_physicsTransformSoundCooldown = 10;
    Race_ResolveVehicleContacts(0, 0);
    if (g_physicsTransformSoundCooldown != 9) return fail(2);
    for (i = 0; i < 4; ++i) {
        if (*(int32_t *)(s_racers + 0x160 + i * 4) != 5) return fail(3);
        if (*(int32_t *)(s_racers + 0x150 + i * 4) != -1) return fail(4);
    }
    if (*(int32_t *)(s_racers + 0x608) != 3) return fail(5);
    if (*(int32_t *)(s_racers + 0x364) != 12) return fail(6);

    /* Event 2 when racer is within 50.0 of ground height and cooldown == 0:
     * triggers sound and sets cooldown = 15 then decrements to 14 on same tick. */
    r_d = (double *)(s_racers + 0x08);
    *r_d = 10.0;
    g_physicsTransformSoundCooldown = 0;
    Race_ResolveVehicleContacts(0, 2);
    if (g_physicsTransformSoundCooldown != 14) return fail(7);

    return 0;
}
