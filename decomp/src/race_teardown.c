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

/* @original sub_004225D0 (IGN_WIN.EXE @ 0x004225D0, original source unknown) */
/* The shuffle keeps the first count across the RNG call, reloads the second
 * count for FILD and reloads it again between the two swap stores. */
__declspec(naked)
void sub_004225D0(void)
{
    enum {
        settings_size = sizeof(g_gameSavedSettings),
        screen_offset = offsetof(MenuPersistentSettings, unknown_4bf687),
        resolution_offset = offsetof(MenuPersistentSettings, unknown_4bf68b),
        order_offset = offsetof(MenuPersistentSettings, unknown_4bf6b3)
    };

    __asm {
        sub esp, 4
        mov eax, g_gameMode527F6C
        test eax, eax
        nop
        push esi
        push edi
        jz write_settings
        mov esi, g_NumRacers
        cmp esi, 1
        jle write_settings
        mov eax, g_raceNetworkState
        cmp eax, 2
        jne write_settings
        xor edi, edi
        test esi, esi
        jle write_settings
shuffle:
        inc edi
        call Random_GetUnitFloat
        mov [esp+8], esi
        fild dword ptr [esp+8]
        fmulp st(1), st
        call _ftol
        mov esi, eax
        call Random_GetUnitFloat
        fild dword ptr g_NumRacers
        fmulp st(1), st
        call _ftol
        mov ecx, dword ptr g_gameSavedSettings[esi*4+order_offset]
        mov edx, dword ptr g_gameSavedSettings[eax*4+order_offset]
        mov dword ptr g_gameSavedSettings[esi*4+order_offset], edx
        mov esi, g_NumRacers
        mov dword ptr g_gameSavedSettings[eax*4+order_offset], ecx
        cmp esi, edi
        jg shuffle
write_settings:
        mov eax, g_raceScreenSizeShadow563C6C
        mov ecx, g_gameResolutionMode
        push settings_size
        mov dword ptr [g_gameSavedSettings+screen_offset], eax
        push offset g_gameSavedSettings
        mov dword ptr [g_gameSavedSettings+resolution_offset], ecx
        push offset g_menuSettingsText
        call File_Write
        add esp, 12
        pop edi
        pop esi
        add esp, 4
        ret
    }
}

/* @original sub_00420870 (IGN_WIN.EXE @ 0x00420870, original source unknown) */
void sub_00420870(void)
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
    sub_004225D0();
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
