#include "race_road_reset.h"
#include "race_road_sequence.h"
#include "race_ground_query.h"
#include "race_object_state.h"
#include "race_vehicle_object_update.h"
#include "race.h"
#include "menu.h"
#include "platform.h"
#include <string.h>

static uint8_t s_racers[2 * 0x484c];
static uint8_t s_players[2 * 0x4c];
static uint8_t s_configs[2 * 0xc8];
static uint8_t s_cameras[2 * 0x1d0];
static LisaCamera s_lisa_cam;
static uint8_t s_road[128];
static uint8_t s_plc[128];
static int32_t s_msh[64];
static int32_t s_seg[64];
static int32_t s_place[64];
static void *s_visible[8];
static LisaSpatialObject *s_grid_cells[8];
static LisaObjectDescriptor s_body[2], s_wheels[8], s_shadow[2], s_model7[2];
static uint8_t s_names[32];
static LisaSpatialObject s_dummy_obj;
static RaceWheelModelGeometry s_wheel_geom[11 * 4];

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int32_t *poly;
    int i;

    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_configs, 0, sizeof(s_configs));
    memset(s_cameras, 0, sizeof(s_cameras));
    memset(&s_lisa_cam, 0, sizeof(s_lisa_cam));
    memset(s_road, 0, sizeof(s_road));
    memset(s_plc, 0, sizeof(s_plc));
    memset(s_msh, 0, sizeof(s_msh));
    memset(s_seg, 0, sizeof(s_seg));
    memset(s_place, 0, sizeof(s_place));
    memset(s_visible, 0, sizeof(s_visible));
    memset(s_grid_cells, 0, sizeof(s_grid_cells));
    memset(s_body, 0, sizeof(s_body));
    memset(s_wheels, 0, sizeof(s_wheels));
    memset(s_shadow, 0, sizeof(s_shadow));
    memset(s_model7, 0, sizeof(s_model7));
    memset(s_names, 0, sizeof(s_names));
    memset(&s_dummy_obj, 0, sizeof(s_dummy_obj));
    memset(s_wheel_geom, 0, sizeof(s_wheel_geom));
    for (i = 0; i < 4; ++i) s_wheels[i].object = &s_dummy_obj;

    /* Minimal road sequence with entry[2].section = 0, angle = 2.0 */
    *(int32_t *)(s_road + 0x30) = 0;
    *(double *)(s_road + 0x34) = 2.0;
    /* PLC entry 0: mesh_idx=0, off=(100,200,300) */
    *(int32_t *)(s_plc + 0x04) = 0;
    *(int32_t *)(s_plc + 0x0c) = 100;
    *(int32_t *)(s_plc + 0x10) = 200;
    *(int32_t *)(s_plc + 0x14) = 300;
    /* MSH: 3 verts, 1 poly; off_y - y = {190, 180, 170}, avg = 180, +0xfa = 430 */
    s_msh[0] = 3;
    s_msh[1] = 1;
    s_msh[2] = 0; s_msh[3] = 10; s_msh[4] = 0;
    s_msh[5] = 30; s_msh[6] = 20; s_msh[7] = 0;
    s_msh[8] = 0; s_msh[9] = 30; s_msh[10] = 30;
    poly = &s_msh[11];
    poly[0] = 0x10000;
    poly[1] = 0; poly[2] = 1; poly[3] = 2;

    s_seg[0] = 7;
    s_place[0] = 3;

    g_ActiveVehicleIndex = 0;
    g_TrackSplineCount = 10;
    g_pGameRacerStates = s_racers;
    g_pGamePlayers = s_players;
    g_pVehicleConfigs = s_configs;
    g_pVehicleCameraStates = s_cameras;
    g_lisaCamera = &s_lisa_cam;
    g_lisaVisibleObjects = s_visible;
    g_lisaGridCells = s_grid_cells;
    g_lisaGridColumns = 1;
    g_lisaVisibilityRowTemplate[3] = -5000;
    g_lisaVisibilityOffsets[0] = 0;
    g_lisaVisibilityOffsets[1] = 0;
    g_pTrackRoadSequence = s_road;
    g_pActivePLC = (uint32_t *)s_plc;
    g_pActiveMSH = (uint32_t *)s_msh;
    g_TrackSegmentTable = s_seg;
    g_roadPlacementLookup553784 = (volatile RaceRoadPlacementIndex *)s_place;
    g_pRaceCarDescriptors5DB02C = s_body;
    g_pRaceWheelDescriptors552FBC = s_wheels;
    g_pRaceShadowDescriptors552F20 = s_shadow;
    g_pRaceModel7Descriptors552F70 = s_model7;
    g_pCarNameHandles553788 = s_names;
    g_pRaceWheelModelGeometry563DA4 = s_wheel_geom;
    g_raceObjectUpdateSuppression54F930 = 1;

    /* Valid sentinel result so Race_QueryGroundSurface skips undefined memory without crashing */
    memset(&g_raceGroundQueryState, 0, sizeof(g_raceGroundQueryState));
    g_raceGroundQueryState.candidate_address_window[0] = -1;
    g_raceGroundQueryState.candidate_address_window[2] = 100;

    Race_ResetVehicleToRoad();

    if (g_lisaVisibilityRegion != 7) return fail(5);
    if (*(int32_t *)(s_racers + 0x364) != 3) return fail(6);
    if (*(int32_t *)(s_racers + 0x270) != 1) return fail(8);
    if (*(double *)(s_racers + 0x08) != 430.0) return fail(11);
    if (s_lisa_cam.visible_object_count != 0) return fail(12);

    return 0;
}
