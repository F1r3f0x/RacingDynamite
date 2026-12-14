#include "race.h"
#include "menu.h"
#include "platform.h"

static LisaCamera camera;
static uint32_t commands[2], packet[16];
static uint8_t lookup[65536];

static int configure(unsigned char *buf, int stride, int width, int height, unsigned option)
{
    if (buf != g_gameSurfaceBuffer563DB0 || width != 320 || height != 200 || stride != 320 || option != 8)
        ExitProcess(54);
    return 1;
}

int main(void)
{
    g_NumRacers = 0;
    g_ScreenSizeSetting = g_IsSplitScreen = 0;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_lisaCamera = &camera;
    g_lisaDrawCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packet;
    g_pActiveTAB = lookup;
    g_gameResolutionMode = -1;
    g_spriteConfigure = configure;
    Race_ConfigureScreenResolution();
    if (g_menuRasterContext.right != 319 || g_menuRasterContext.bottom != 199 ||
        g_CameraViewportWidth != 320 || g_CameraViewportHeight != 200)
        return 55;
    if (camera.projection_scale_x != 253 || camera.projection_scale_y != 207 ||
        camera.depth_bias != 24 || camera.screen_center_y != 100)
        return 51;
    if (camera.screen_center_x != 160)
        return 52;
    return 0;
}
