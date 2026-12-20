#include "menu.h"
#include "menu_runtime.h"
#include "joystick.h"
#include "platform.h"
#include <string.h>

extern volatile int32_t g_menuAudioEnabled;
extern volatile int32_t g_menuNetworkPageFrames;
extern volatile int32_t g_menuUnknown4be58c;
extern volatile int32_t g_menuUnknown4bf554;
extern volatile int32_t g_menuUnknown4be728;
extern volatile int32_t g_menuUnknown4be6d8;
extern volatile MenuStoredDouble g_menuTimer850;
extern volatile MenuStoredDouble g_menuTimer598;
extern volatile uint8_t g_menuResourceKeys[256];
extern const volatile uint8_t g_menuResourceKeyRestore[256];

static uint8_t s_dummy_page[64];
static uint8_t s_dummy_item[64];
static uint8_t s_dummy_visual[64];
static MenuItem s_items[25];
static void (*volatile s_keep_frame)(void) = Menu_DrawPageFrame;

static int fail(int code) { (void)code; return 86; }

int main(void)
{
    int i;
    if (!s_keep_frame) return fail(1);

    memset(s_dummy_page, 0, sizeof(s_dummy_page));
    memset(s_dummy_item, 0, sizeof(s_dummy_item));
    memset(s_dummy_visual, 0, sizeof(s_dummy_visual));
    memset(s_items, 0, sizeof(s_items));
    for (i = 0; i < 25; ++i)
        g_menuItemPointers[i] = &s_items[i];

    /* Link page[0]->items[0]->visuals = NULL so shade blit is skipped. */
    *(void **)(s_dummy_page + 0x10) = s_dummy_item;
    *(void **)(s_dummy_item + 0x0c) = NULL;

    g_menuPageRuntime.saved_current_page = (uint32_t)s_dummy_page;
    g_menuPageRuntime.saved_editor_mode = 0;
    g_menuPageRuntime.page_changed = 0;
    g_menuTimer850.value = 100.0;
    g_menuTimer598.value = 0.0;
    g_menuAudioEnabled = 0;
    g_cdTrackCount = 0;
    g_menuUnknown4be58c = 0;
    g_menuUnknown4bf554 = 0;
    g_menuUnknown4be728 = 0;
    g_menuUnknown4be6d8 = 0;
    g_menuNetworkPageFrames = 5;
    g_menuUnknown4be710[0] = 0;
    g_menuPersistentSettings.player1_custom_name[0] = 0;
    g_menuPersistentSettings.driver_names[0][0] = 0;
    g_menuPersistentSettings.unknown_4bf6a3 = 1;
    g_menuPersistentSettings.unknown_4bf6a7 = 0;
    g_menuResourceKeys[14] = 99;

    Menu_DrawPageFrame();
    if (g_menuResourceKeys[14] != 250) return fail(2);
    if (g_menuPersistentSettings.player1_custom_name[0] != ' ') return fail(3);
    if (g_menuPersistentSettings.driver_names[0][0] != ' ') return fail(4);
    if (g_joystickDevices[0].enabled != 1 || g_joystickDevices[1].enabled != 0) return fail(5);
    if (g_menuUnknown4be710[0] != 2 || g_menuNetworkPageFrames != 0) return fail(6);

    g_menuPageRuntime.saved_editor_mode = 1;
    Menu_DrawPageFrame();
    if (g_menuResourceKeys[14] != 0) return fail(7);
    return 0;
}
