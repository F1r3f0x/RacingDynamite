#include "menu.h"

static uint8_t from[768], to[768], output[769];

static int restore(void)
{
    return 1;
}

/* Stop at the actual output callback, before later menu and display work. */
static int palette(const unsigned char *rgb)
{
    int i;
    if (rgb != output || output[768] != 0xaa)
        ExitProcess(40);
    for (i = 0; i < 768; ++i) {
        int change = (int)to[i] - from[i];
        if (rgb[i] != (uint8_t)(from[i] + change / 2))
            ExitProcess(41);
    }
    ExitProcess(0);
    return 0;
}

int main(void)
{
    int i;
    for (i = 0; i < 768; ++i) {
        from[i] = (uint8_t)i;
        to[i] = (uint8_t)(255 - i);
    }
    output[768] = 0xaa;
    g_surfaceRestore = restore;
    g_surfaceSetPalette = palette;
    g_nativeLastFrameTime = 0;
    g_menuLastTime = 2.0; /* Negative delta enters rendering immediately. */
    g_menuSubState = 0;
    g_menuTimer850.value = 42.5; /* (42.5 - 28.8) * 9.375 truncates to 128. */
    g_menuPaletteBufferPrimary = from;
    g_menuCdpStream.palette = to;
    g_menuPaletteBufferSecondary = output;
    Menu_Tick();
    return 42;
}
