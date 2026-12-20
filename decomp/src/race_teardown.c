/* Original Windows race teardown and settings persistence; filename unknown. */
#include "race_teardown.h"
#include "race.h"
#include "platform.h"
#include "menu.h"
#include "surface.h"
#include "audio.h"
#include "lisa3d.h"
#include "geputget.h"
#include "file.h"
#include "crt_float_to_integer.h"
#include "mem.h"
#include "random.h"
#include <stddef.h>
#include <string.h>

#include "menu_settings_text.h"
extern volatile int32_t g_raceScreenSizeShadow563C6C;
extern volatile int32_t g_variable55307C;
extern volatile int32_t g_raceNetworkState[3];

typedef char Teardown_SurfaceExtent[(sizeof(g_gameSurfaceBuffer563DB0) == 480000) ? 1 : -1];
typedef char Teardown_SettingsExtent[(sizeof(g_gameSavedSettings) == 0x597) ? 1 : -1];
typedef char Teardown_ScreenSizeOffset[(offsetof(MenuPersistentSettings, unknown_4bf687) == 0x107) ? 1 : -1];
typedef char Teardown_ResolutionOffset[(offsetof(MenuPersistentSettings, unknown_4bf68b) == 0x10b) ? 1 : -1];
typedef char Teardown_OrderOffset[(offsetof(MenuPersistentSettings, unknown_4bf6b3) == 0x133) ? 1 : -1];

/* @original Race_SaveSettings (IGN_WIN.EXE @ 0x004225D0, original source unknown)
 * Behavioral review: tracking/behavior/0x225d0.json
 * Preserve cached/fresh shuffle counts and capture both settings before stores.
 */
void Race_SaveSettings(void)
{
    int32_t count, turn, first, second;
    volatile int32_t screen, resolution;
    const volatile int32_t *racer_count = &g_NumRacers;
    uint32_t a, b;
    float random_value;
    volatile uint32_t *order = (volatile uint32_t *)((uint8_t *)&g_gameSavedSettings +
        offsetof(MenuPersistentSettings, unknown_4bf6b3));

    if (g_gameMode527F6C != 0) {
        count = *racer_count;
        if (count > 1 && g_raceNetworkState[0] == 2) {
            turn = 0;
            do {
                turn = (int32_t)((uint32_t)turn + 1u);
                random_value = Random_GetUnitFloat();
                first = (int32_t)(__int64)(random_value * count);
                random_value = Random_GetUnitFloat();
                count = *racer_count;
                second = (int32_t)(__int64)(random_value * count);
                a = *(volatile uint32_t *)((uint32_t)order + (uint32_t)first * 4u);
                b = *(volatile uint32_t *)((uint32_t)order + (uint32_t)second * 4u);
                *(volatile uint32_t *)((uint32_t)order + (uint32_t)first * 4u) = b;
                count = *racer_count;
                *(volatile uint32_t *)((uint32_t)order + (uint32_t)second * 4u) = a;
            } while (count > turn);
        }
    }
    /* Capture both inputs before either persistence field is published. */
    screen = g_raceScreenSizeShadow563C6C;
    resolution = g_gameResolutionMode;
    *(volatile int32_t *)((uint8_t *)&g_gameSavedSettings +
        offsetof(MenuPersistentSettings, unknown_4bf687)) = screen;
    *(volatile int32_t *)((uint8_t *)&g_gameSavedSettings +
        offsetof(MenuPersistentSettings, unknown_4bf68b)) = resolution;
    (void)File_Write(g_menuSettingsText.filename, (const void *)&g_gameSavedSettings,
        sizeof(g_gameSavedSettings));
}

/* @original Race_Teardown (IGN_WIN.EXE @ 0x00420870, original source unknown) */
void Race_Teardown(void)
{
    Gfx_SetPaletteNative(g_gamePaletteBuffer553470);
    memset(g_gameSurfaceBuffer563DB0, 0, sizeof(g_gameSurfaceBuffer563DB0));
    Race_PresentScreenThunk();
    Audio_StopCD();
    Menu_FreeSpatialGrid();
    Race_ReleaseHudAssets();
    Menu_FreeTrackSplineData();
    Lisa_FreeEngineMemory();
    Audio_ShutdownSoundSystem();
    Race_SaveSettings();
    Mem_Free(0, g_variable525E94);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[17]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[23]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[26]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[18]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[24]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[27]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[19]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[25]);
    Font_Unload((int)(uintptr_t)g_raceHudAssetHandles[28]);
    Menu_ClearItemGroupsAlt();
    File_Write(g_menuSettingsFilename, (const void *)&g_gameSavedSettings, 0x597u);
    memset(g_gameSurfaceBuffer563DB0, 0, sizeof(g_gameSurfaceBuffer563DB0));
    Race_PresentScreenThunk();
    Mem_DestroyPool(g_variable55307C);
}
