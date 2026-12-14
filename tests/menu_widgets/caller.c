#include "menu.h"
#include "geputget.h"
#include "platform.h"

static uint32_t page[6], item[7], visuals[24], value, received;
static GfxSpriteHandle sprites[3];

static GfxSpriteHandle *observe(const GfxSpriteDescriptor *request, GfxSpriteHandle *old)
{
    const uint32_t *words = request->words;
    if (old != &sprites[received] || received >= 2 || words[0] != 111 || words[3] != 333)
        ExitProcess(43);
    if (words[1] != (received ? 320 : 0) || words[2] != 200 || words[5] != 0xfffffffe ||
        words[6] || words[7])
        ExitProcess(44);
    if (words[4] != (received ? 0x2222 : 0x1111))
        ExitProcess(45);
    ++received;
    return received == 1 ? &sprites[2] : 0;
}

static int drawn;

static int draw(GfxSpriteHandle *handle, Point2D *p, const GfxSpriteTransform *transform)
{
    if (handle != &sprites[2] || transform || p->y != 80 * 256)
        ExitProcess(47);
    if (p->x != 192 * 256)
        ExitProcess(42);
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
    visuals[0] = 0x1111;
    visuals[12] = 0x2222;
    visuals[2] = visuals[14] = 0xffff0000;
    visuals[3] = visuals[15] = 0xfffe;
    g_menuPageRuntime.current_page = (uint32_t)page;
    g_menuPageRuntime.screen_width = 320;
    g_menuPageRuntime.screen_height = 200;
    g_menuPageRuntime.sprite_request.untouched_name = 111;
    g_menuPageRuntime.sprite_request.untouched_word3 = 333;
    g_menuVehicleSpriteTable[0][0] = (uint32_t)&sprites[0];
    g_menuVehicleSpriteTable[0][1] = (uint32_t)&sprites[1];
    g_spriteHandleOp = observe;
    if (!Menu_TransitionPage(0) || received != 2)
        ExitProcess(41);
    if (g_menuVehicleSpriteTable[0][0] != (uint32_t)&sprites[2] || g_menuVehicleSpriteTable[0][1])
        ExitProcess(46);
    g_spriteDraw = draw;
    g_menuPageRuntime.scale_mode = 1;
    g_menuPageRuntime.center_flag = 1;
    visuals[1] = visuals[13] = 320u | ((uint32_t)-240 << 16);
    visuals[3] = visuals[15] = 0;
    if (!Menu_DrawPageWidgets() || drawn != 2)
        ExitProcess(48);
    return 0;
}