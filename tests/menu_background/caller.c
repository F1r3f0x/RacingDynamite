#include "menu.h"
#include "platform.h"
#include <string.h>

static unsigned char pixels[64008];
static MenuItem page, other;
static int32_t widget[7];

int main(void)
{
    int i;
    memset(pixels, 0xa5, sizeof(pixels));
    page.sub_data = widget;
    for (i = 0; i < 25; ++i)
        g_menuItemPointers[i] = &other;
    g_menuPageRuntime.saved_current_page = (uint32_t)&page;
    g_menuAudioEnabled = 0;
    g_menuPageBackgroundBuffer = pixels + 4;
    g_menuTimer850.value = 1.0;
    g_menuTimer598.value = 1079.0;
    g_menuPageRedrawRequired = 1;
    Menu_DrawPageFrame();
    if (g_menuPageRedrawRequired)
        ExitProcess(42);
    for (i = 0; i < 64008; ++i) {
        if (i < 4 || i >= 64004) {
            if (pixels[i] != 0xa5)
                ExitProcess(43);
        } else if (pixels[i] != 0) {
            ExitProcess(i == 64000 ? 47 : 44);
        }
    }
    return 0;
}
