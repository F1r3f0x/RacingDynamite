#include "menu.h"
#include "geputget.h"
#include "platform.h"

static uint32_t saved[6], page[6], item[7], visuals[24], value;
static uint8_t buffer[64000];
static GfxSpriteHandle handles[2];
static int drawn, configured;

static int configure(unsigned char *pixels, int stride, int width, int height, unsigned int option)
{
    ++configured;
    return 1;
}

static int draw(GfxSpriteHandle *handle, Point2D *p, const GfxSpriteTransform *transform)
{
    if (handle != handles || transform || p->x != (drawn ? 11 : 5) * 256 || p->y != 0)
        ExitProcess(43);
    ++drawn;
    return 1;
}

int main(void)
{
    page[3] = 1;
    page[4] = (uint32_t)item;
    item[0] = (uint32_t)&value;
    item[3] = (uint32_t)visuals;
    item[6] = 0x10000;
    visuals[0] = visuals[12] = 1;
    visuals[1] = 5;
    visuals[13] = 11;
    g_menuPageRuntime.current_page = (uint32_t)page;
    g_menuPageRuntime.saved_current_page = (uint32_t)saved;
    g_menuVehicleSpriteTable[0][0] = (uint32_t)&handles[0];
    g_menuVehicleSpriteTable[0][1] = (uint32_t)&handles[1];
    g_menuPageBackgroundBuffer = buffer;
    g_menuFrameBuffer = buffer;
    g_menuAudioEnabled = 0;
    g_spriteDraw = draw;
    g_spriteConfigure = configure;
    Menu_DrawPageBackground();
    if (configured != 2)
        ExitProcess(44);
    if (drawn != 2)
        ExitProcess(41);
    return 0;
}