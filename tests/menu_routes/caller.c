#include "menu.h"
#include "platform.h"

static uint32_t page[6];
static uint8_t items[56];
static int16_t route[32];
static int called;

static void on_route(void *item, int event)
{
    if (item || event != 6 || g_menuPageRuntime.saved_editor_mode != 0x8234 ||
        g_menuPageRuntime.saved_selection != 1 || g_menuPageRuntime.saved_previous_selection != 71)
        ExitProcess(44);
    called++;
}

static void (*callbacks[])(void *, int) = {on_route};

int main(void)
{
    int i;
    page[4] = (uint32_t)items;
    page[5] = 1;
    g_menuPageRuntime.root_page = page;
    g_menuVehiclePrevSelection = 71;
    for (i = 0; i < 16; ++i) {
        g_menuPageRuntime.page_history[i] = 10 + i;
        g_menuSelectionHistory.items[i] = 100 + i;
    }
    if (!Menu_InitVehiclePreview() || g_menuPageRuntime.page_changed != 1 ||
        g_menuActiveKeys != (uint32_t)g_menuDefaultKeys)
        ExitProcess(42);
    if (g_menuPageRuntime.saved_current_page != (uint32_t)page ||
        g_menuPageRuntime.saved_previous_page != (uint32_t)page ||
        g_menuPageRuntime.saved_depth || g_menuPageRuntime.saved_selection != 1)
        ExitProcess(43);
    for (i = 0; i < 16; ++i) {
        if (g_menuPageRuntime.saved_page_history[i] != (i ? (uint32_t)(10 + i) : (uint32_t)page) ||
            g_menuPageRuntime.saved_selection_history[i] != (i ? (uint32_t)(100 + i) : 1))
            ExitProcess(41);
    }

    route[0] = 2;
    route[1] = -1;
    g_menuPageRuntime.routes = (uint32_t)route;
    g_menuPageRuntime.route_count = 1;
    g_menuPageRuntime.callbacks = (uint32_t)callbacks;
    g_menuVehiclePreviewMode = 0x8234;
    if (!Menu_TransitionPage(0) || called != 1)
        ExitProcess(45);
    if (Menu_TransitionPage(-1) || !g_menuPageRuntime.exit_flag)
        ExitProcess(46);
    return 0;
}