/* Native caller for Race_DrawSpeedometer (speedometer dial & readout). */
#include <stdint.h>
#include <string.h>
#include "race_results_helpers.h"
#include "race.h"
#include "menu.h"
#include "renderer.h"

extern volatile int32_t g_racePaused;
extern uint8_t * volatile g_lisaRasterPacketStorage;

static int dummy_draw(int32_t handle, const int32_t *position, int32_t flags) {
    (void)handle; (void)position; (void)flags;
    return 0;
}

static uint8_t s_racers[18508];
static uint8_t s_players[76];
static uint8_t s_cams[464];
static uint8_t s_cfgs[200];
static int32_t s_hud[16];
static int32_t s_speedo[16];
static uint8_t s_cmd[64];
static uint8_t s_pkt[128];
static uint8_t s_shade[256];

int main(void)
{
    memset(s_racers, 0, sizeof(s_racers));
    memset(s_players, 0, sizeof(s_players));
    memset(s_cams, 0, sizeof(s_cams));
    memset(s_cfgs, 0, sizeof(s_cfgs));
    memset(s_hud, 0, sizeof(s_hud));
    memset(s_speedo, 0, sizeof(s_speedo));
    memset(s_cmd, 0, sizeof(s_cmd));
    memset(s_pkt, 0, sizeof(s_pkt));

    g_pGameRacerStates = s_racers;
    g_spriteDraw = (GfxSpriteDrawProc)dummy_draw;
    g_pGamePlayers = s_players;
    g_pVehicleCameraStates = s_cams;
    g_pVehicleConfigs = s_cfgs;
    g_raceHudCoordinateTable = s_hud;
    g_SpeedoPosition = s_speedo;
    g_lisaDrawCommands = (uint32_t *)s_cmd;
    g_lisaRasterPacketStorage = s_pkt;
    g_pShadeTable5DFE64 = s_shade;
    memset((void *)g_fonts, 0, sizeof(g_fonts));
    ((int32_t *)g_fonts)[2] = 1;
    g_racePaused = 1;
    g_ActiveFontColor = 0;
    *(int32_t *)(s_players + 0x2c) = 0;
    *(int32_t *)(s_players + 0x30) = 0;
    *(int32_t *)(s_players + 0x34) = 1;
    *(int32_t *)(s_players + 0x38) = 1;
    *(double *)(s_racers + 0x288) = 200.0; /* target 540 -> clamped to 270 */
    *(double *)(s_racers + 0x290) = 260.0;
    *(double *)(s_cams + 0x98) = 10.0;
    s_hud[9] = 100;
    s_hud[10] = 100;
    s_hud[11] = 0;
    s_hud[12] = 0;

    Race_DrawSpeedometer(0);
    if (*(double *)(s_racers + 0x290) != 270.0)
        return 86;
    if (((int32_t *)s_pkt)[0] != 0xf || ((int32_t *)s_pkt)[10] != 0xc4)
        return 87;

    return 0;
}
