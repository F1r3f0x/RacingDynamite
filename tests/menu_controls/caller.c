#include "menu.h"

static uint8_t keys[256], actions[256], item[28], editor[22], captured;
static uint32_t page[6];
static int32_t number;

int main(void)
{
    page[3] = 1;
    page[4] = (uint32_t)item;
    g_menuPageRuntime.current_page = (uint32_t)page;
    g_menuSettingsControl = keys;
    g_menuActiveKeys = (uint32_t)actions;
    g_menuVehicleState4c4e58 = 0;
    *(int32_t **)item = &number;
    *(int32_t *)(item + 4) = -3;
    *(int32_t *)(item + 8) = 9;
    item[26] = 1;
    keys[17] = 1;
    actions[17] = 5;
    g_viewDistance = 0;
    g_menuPageRuntime.exit_flag = 1;
    if (Menu_UpdateVehiclePreview() != -1 || keys[17])
        return 41;
    if (number != 9)
        return 47;
    actions[17] = 3;
    keys[17] = 1;
    Menu_ProcessControls();
    if (number != -3)
        return 42;
    *(uint8_t **)(item + 22) = editor;
    *(uint8_t **)(editor + 4) = &captured;
    g_menuVehicleState4c4e58 = 3;
    keys[83] = keys[255] = 1;
    Menu_ProcessControls();
    return captured == 83 && !keys[83] && keys[255] && !g_menuVehicleState4c4e58 ? 0 : 43;
}
