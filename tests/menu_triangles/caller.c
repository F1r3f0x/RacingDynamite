#include "menu.h"
#include <malloc.h>
#include <windows.h>

static int32_t item_mesh[] = {
    0, 1,
    17, 0, 0, 0, 1, 2, 3, 4, 5, 6, 0x10001
};
static int32_t objects[] = {
    0, 5,
    17, 0, 0, 0, 0, 0, 8, 4, 0x4000, 0x4000, 0x10000,
    18, 0, 0, 0, 1, 2, 3, 4, 5, -1, 0x10000,
    21, 0, 0, 0, 1, 2, 3, 4, 5, 6, 0x10000,
    20, 0, 0, 0, 1, 2, 3, 4, 5, 6, 0x10000,
    17, 0, 0, 0, 1, 2, 3, 4, 5, 6, 0x10000
};
static MenuModelEntry model = {0, objects, 33};
static LisaSpatialObject *catalog[] = {(LisaSpatialObject *)&model, (LisaSpatialObject *)-1};

int main(void)
{
    MenuItemGroup *group;
    const int32_t **list;

    g_lisaFreeObjectSlots = catalog;
    Menu_AddItemGroup(item_mesh, 33);
    if (g_menuGroupCount != 1 || !g_menuGroups || !g_menuGroups[0])
        ExitProcess(41);
    group = g_menuGroups[0];
    if (group->count != 1 || group->current_index != 1 || group->prev_index ||
            *(int32_t *)group->layers != 0x10000 || ((int32_t *)group->coords)[0] ||
            ((int32_t *)group->coords)[1])
        ExitProcess(41);
    /* Leave room for CRT rounding. Both allocation controls add 128 bytes. */
    if (_msize(group->items) >= 128)
        ExitProcess(42);
    list = (const int32_t **)group->items[0];
    if (_msize(list) >= 128)
        ExitProcess(43);
    if (list[0] != objects + 2)
        ExitProcess(44);
    if (list[1] != objects + 24 || list[2])
        ExitProcess(45);
    Menu_ClearItemGroups();
    return g_menuGroups || g_menuGroupCount;
}
