#include "race_player_hud.h"
#include "race_state_reset.h"
#include "race.h"
#include "menu.h"
#include "platform.h"
#include <string.h>

static uint8_t s_players[2 * 0x4c];
static uint8_t s_configs[2 * 0xc8];
static uint8_t s_racers[2 * 0x484c];
static uint8_t s_cameras[2 * 0x1d0];
static int32_t s_roads[16 * 6];
static int32_t s_segs[16 * 3];
static uint32_t s_cmds[8];
static uint32_t s_pkt[64];
static uint8_t s_shade[256];
static RaceNotification s_notices[4];
static int32_t s_speedo[8];
static int32_t s_coords[32];
static int32_t s_assets[160];
static int s_clip_calls;
static int s_draw_calls;
static void (*volatile s_keep_hud)(int32_t, uint32_t) = Race_DrawPlayerHud;

static int fail(int code) { (void)code; return 86; }

static int test_clip(int l, int t, int r, int b)
{
    (void)l; (void)t; (void)r; (void)b;
    ++s_clip_calls;
    return 1;
}

static int test_draw(GfxSpriteHandle *h, Point2D *pos, const GfxSpriteTransform *xf)
{
    (void)h; (void)pos; (void)xf;
    ++s_draw_calls;
    return 1;
}

int main(void)
{
    if (!s_keep_hud) return fail(1);

    memset(s_players, 0, sizeof(s_players));
    memset(s_configs, 0, sizeof(s_configs));
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_cameras, 0, sizeof(s_cameras));
    memset(s_roads, 0, sizeof(s_roads));
    memset(s_segs, 0, sizeof(s_segs));
    memset(s_cmds, 0, sizeof(s_cmds));
    memset(s_pkt, 0, sizeof(s_pkt));
    memset(s_notices, 0, sizeof(s_notices));
    memset(s_speedo, 0, sizeof(s_speedo));
    memset(s_coords, 0, sizeof(s_coords));
    memset(s_assets, 0, sizeof(s_assets));

    *(int32_t *)(s_players + 0x2c) = 0;
    *(int32_t *)(s_players + 0x30) = 0;
    *(int32_t *)(s_players + 0x34) = 320;
    *(int32_t *)(s_players + 0x38) = 200;

    g_pGamePlayers = s_players;
    g_pVehicleConfigs = s_configs;
    g_pGameRacerStates = s_racers;
    g_pVehicleCameraStates = s_cameras;
    g_pTrackRoadSequence = s_roads;
    g_TrackSegmentTable = s_segs;
    g_TrackSplineCount = 16;
    g_pRaceNotifications = s_notices;
    g_pShadeTable5DFE64 = s_shade;
    g_lisaDrawCommands = s_cmds;
    g_lisaRasterPacketStorage = (uint8_t *)s_pkt;
    g_SpeedoPosition = s_speedo;
    g_raceHudCoordinateTable = s_coords;
    g_raceHudAssetTable = s_assets;
    g_gameMode527F6C = 1;
    g_gameResolutionMode = 0;
    g_NumRacers = 1;
    g_RaceTimer = 0.0;
    g_RaceTimer_P2 = -1.0;
    g_ActiveFontColor = 0;
    g_racePaused = 0;
    g_spriteSetClip = test_clip;
    g_spriteDraw = test_draw;

    if (Lisa_InitRasterizerBridge(320, 200, 8) != 1) return fail(2);

    s_clip_calls = 0;
    s_draw_calls = 0;
    Race_DrawPlayerHud(0, 0);
    if (s_clip_calls != 1) return fail(3);
    if (s_draw_calls < 4) return fail(4);
    if (s_pkt[0] != 0xf || s_pkt[10] != 0xd7) return fail(5);
    if (s_pkt[12] != 0xf || s_pkt[22] != 0xd7) return fail(6);
    if (s_cmds[0] != (uint32_t)s_pkt || s_cmds[1] != (uint32_t)(s_pkt + 12) || s_cmds[2] != 0)
        return fail(7);
    if (g_spriteRenderLookup != s_shade) return fail(8);
    return 0;
}
