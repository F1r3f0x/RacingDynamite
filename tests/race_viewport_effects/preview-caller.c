#include "menu.h"

extern volatile uint32_t g_menuCarModelActiveSlots[23];
extern volatile int32_t g_menuUnknown63a458, g_menuUnknown63a464, g_menuUnknown63a3dc;
extern volatile int32_t g_menuSelectedCarPreviewIndex;

int PreviewFixture(void)
{
    int i;
    uint32_t direction;
    for (i = 0; i < 23; ++i)
        g_menuCarModelActiveSlots[i] = 0x12345678u;
    g_menuUnknown63a458 = g_menuUnknown63a464 = g_menuUnknown63a3dc = g_menuSelectedCarPreviewIndex = 29;
    Menu_ResetCarPreviewState((void *)1);
    if (g_menuUnknown63a458 || g_menuUnknown63a464 || g_menuUnknown63a3dc != -1 || g_menuSelectedCarPreviewIndex)
        return 68;
    for (i = 0; i < 23; ++i)
        if (g_menuCarModelActiveSlots[i] != 0)
            return 69;

    g_menuCarModelActiveSlots[0] = g_menuCarModelActiveSlots[1] = 29;
    __asm std
    Menu_ResetCarPreviewState((void *)1);
    __asm {
        pushfd
        pop eax
        mov direction, eax
        cld
    }
    if (!(direction & 0x400) || g_menuCarModelActiveSlots[0] || g_menuCarModelActiveSlots[1] != 29)
        return 70;
    return 0;
}

int main(void)
{
    return PreviewFixture();
}
