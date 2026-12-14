#include "menu.h"
#include "race.h"
#include <windows.h>
#include <stdlib.h>

/* The first placement is ignored. The second points two words into the mesh. */
static uint32_t placements[] = {2, 0, 249, 0, 0, 0, 2, 250, 0, 0, 0};
static uint32_t mesh[] = {
    0, 0, 0, 2,
    17, 0, 0, 0, 0x4012, 7, 0, 0, 0, 0, 0x10401,
    18, 0, 0, 0, 0x4023, 9, 0, 0, 0, 0, 0x10402
};
static int32_t model[] = {
    0, 1,
    17, 0, 0, 0, 0x4000, 0, 0x4001, 0, 0x4000, 5, 0x10000
};
static MenuModelEntry entry = {0, model, 0};
static LisaSpatialObject *catalog[] = {(LisaSpatialObject *)&entry, (LisaSpatialObject *)-1};

int main(void)
{
    MenuItemGroup *group;
    void **items;
    const int32_t **first;

    g_lisaFreeObjectSlots = catalog;
    g_pActivePLC = placements;
    g_pActiveMSH = mesh;
    Race_InitTrackModelGroups();
    if (g_menuGroupCount != 1 || !g_menuGroups || !g_menuGroups[0])
        ExitProcess(41);
    group = g_menuGroups[0];
    if (group->count != 2 || *(int32_t *)group->coords != 0x4000 ||
            *(int32_t *)group->layers != 0x10000)
        ExitProcess(42);
    items = group->items;
    first = (const int32_t **)items[0];
    if (first[0] != model + 2 || first[1] || *(const int32_t **)items[1])
        ExitProcess(44);

    placements[0] = 0;
    Race_InitTrackModelGroups();
    if (g_menuGroupCount != 0 || g_menuGroups)
        ExitProcess(43);
    /* Only the harness releases the leaked array. */
    free(items);
    return 0;
}
