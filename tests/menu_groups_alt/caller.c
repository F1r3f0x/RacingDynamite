#include "menu.h"
#include "race.h"
#include "race_teardown.h"
#include "surface.h"
#include "audio.h"
#include "mem.h"
#include <stdlib.h>

static int palette_calls, copy_calls, handle_calls;

static int set_palette(const unsigned char *palette)
{
    ++palette_calls;
    return palette != 0;
}

static int copy_pixels(const unsigned char *pixels, int stride, int x, int y,
                       int width, int height, GfxSurfaceRecord *surface, int dx, int dy)
{
    ++copy_calls;
    return pixels != 0;
}

static int present(GfxSurfaceRecord *surface)
{
    return 1;
}

static GfxSpriteHandle *handle_op(const GfxSpriteDescriptor *desc, GfxSpriteHandle *handle)
{
    ++handle_calls;
    return handle;
}

int main(void)
{
    MenuItemGroup *group;
    void **items;
    int pool;

    g_surfaceSetPalette = set_palette;
    g_surfaceCopyPixels = copy_pixels;
    g_surfacePresent = present;
    g_spriteHandleOp = handle_op;
    g_soundInitialized = -1;
    Mem_InitPools();
    pool = Mem_CreatePool("teardown fixture");
    if (pool != 1)
        return 40;
    g_raceMemoryPool = pool;

    g_menuGroups = (MenuItemGroup **)malloc(sizeof(*g_menuGroups));
    group = (MenuItemGroup *)malloc(sizeof(*group));
    items = (void **)malloc(2 * sizeof(*items));
    if (!g_menuGroups || !group || !items)
        return 41;
    items[0] = malloc(8);
    items[1] = malloc(12);
    group->count = 2;
    group->coords = malloc(16);
    group->layers = malloc(8);
    group->items = items;
    if (!items[0] || !items[1] || !group->coords || !group->layers)
        return 41;
    g_menuGroups[0] = group;
    g_menuGroupCount = 1;

    /* The real production caller writes settings only in this private test cwd. */
    Race_Teardown();
    if (g_menuGroups || g_menuGroupCount != 0)
        return 42;
    if (palette_calls != 1 || copy_calls != 2 || handle_calls == 0 || g_memPools[pool] != 0)
        return 43;
    free(items); /* The game intentionally leaves this pointer array allocated. */
    Mem_DestroyPool(0);
    return 0;
}
