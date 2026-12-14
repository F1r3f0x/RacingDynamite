#include "menu.h"

extern void (*g_menuResourceCallbacks[5])(void *, uint8_t);

static uint32_t page[6];
static uint16_t item[14];
static int16_t route[32];
static uint8_t control[3] = {0x38, 0xEF, 0x65};

int main(void)
{
    const uint32_t count = 0x87654321u, mode = 0xBADF00Du, difficulty = 0x76543210u;

    page[4] = (uint32_t)item;
    page[5] = 1;
    item[13] = 1;
    route[0] = 1;
    route[1] = -4;
    g_menuPageRuntime.current_page = (uint32_t)page;
    g_menuPageRuntime.routes = (uint32_t)route;
    g_menuPageRuntime.route_count = 1;
    g_menuPageRuntime.callbacks = (uint32_t)g_menuResourceCallbacks;
    g_menuSettingsControl = control;
    g_menuSettingPlayerCount = count;
    g_menuSettingPlayerMode = mode;
    g_menuSettingDifficulty = difficulty;
    g_menuPersistentSettings.menu_lap_count = 9;

    g_menuResourceCallbacks[3]((void *)1, 0xFA);
    if (control[1] != 0xEF || g_menuPersistentSettings.menu_lap_count != 9)
        return 41;
    if (Menu_TransitionPage(1) != 0 || g_menuPersistentSettings.menu_lap_count != 3 ||
        g_menuSettingPlayerCount != count || g_menuSettingPlayerMode != mode ||
        g_menuSettingDifficulty != difficulty)
        return 43;
    if (control[1] != 1)
        return 42;
    if (control[0] != 0x38 || control[2] != 0x65)
        return 44;

    g_menuSettingsControl = (uint8_t *)&g_menuSettingDifficulty;
    Menu_TransitionPage(1);
    return g_menuSettingDifficulty == 0x76540110u ? 0 : 45;
}
