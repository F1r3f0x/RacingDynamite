#include "menu.h"

static int drawn;

static int capture(GfxSpriteHandle *handle, Point2D *position, const GfxSpriteTransform *transform)
{
    static const int expected[] = {-6, 8, 0};
    if (drawn >= 3 || transform || position->x != expected[drawn] * 256 ||
        position->y != (drawn == 2 ? 48 : 16) * 256)
        ExitProcess(41);
    if ((uintptr_t)handle != (drawn == 0 ? 101 : 102))
        ExitProcess(42);
    if (!drawn) {
        g_fonts[0].widths[33] = 12;
        g_fonts[0].alignment = 0;
        g_fonts[0].glyph_present[33] = 0;
    }
    ++drawn;
    return -1;
}

int main(void)
{
    g_SystemFonts[0] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].is_proportional = 1;
    g_fonts[0].alignment = 1;
    g_fonts[0].height = 20;
    g_fonts[0].extra_spacing = 2;
    g_fonts[0].glyph_present[33] = g_fonts[0].glyph_present[34] = 1;
    g_fonts[0].glyph_handles[33] = (GfxSpriteHandle *)101;
    g_fonts[0].glyph_handles[34] = (GfxSpriteHandle *)102;
    g_fonts[0].widths[33] = 4;
    g_fonts[0].widths[34] = 5;
    g_spriteDraw = capture;
    g_menuDeltaTime = 0.5;
    g_menuNotificationTimeouts[1] = 0.25;
    g_menuNotificationTimeouts[3] = 1.5;
    strcpy(g_menuNotificationTexts[1], "AB");
    strcpy(g_menuNotificationTexts[3], "AB");
    Menu_DrawNotifications();
    if (drawn != 3 || g_menuNotificationTimeouts[1] != 0.0 || g_menuNotificationTimeouts[3] != 1.0)
        ExitProcess(43);
    return 0;
}
