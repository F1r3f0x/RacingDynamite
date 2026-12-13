/* Original Windows HUD asset loading; original source filename unknown. */
#include "race_hud_load.h"
#include "race.h"
#include "mem.h"
#include "geputget.h"
#include "log.h"
#include "crt_exit.h"
#include <io.h>
#include <fcntl.h>
#include <stdio.h>
#include <stddef.h>

#include "race_asset_paths.h"

/* Publish before accounting; reload only after a hypothetical returning fatal.
 * Republish the pointer before read exactly as the original allocation paths do.
 */
#define LOAD_BYTES(target) do { \
    size = (uint32_t)_filelength(file); \
    allocated = (uint8_t *)Mem_Alloc(g_variable55307C, size); \
    (target) = allocated; \
    RACE_LIVE_ALLOCATION_BYTES = (int32_t)((uint32_t)RACE_LIVE_ALLOCATION_BYTES + size); \
    if (allocated == NULL) { Mem_FatalOutOfMemory(); allocated = (uint8_t *)(target); } \
    (target) = allocated; \
    _read(file, allocated, size); \
    _close(file); \
} while (0)

/* @original sub_0041AC40 (IGN_WIN.EXE @ 0x0041AC40, original source unknown) */
void sub_0041AC40(void)
{
    char path[52];
    int file, handle;
    uint32_t size;
    uint8_t *allocated;
    sprintf(path, "%s\\IGNITION.FNT", g_raceFontAssetDirectory);
    file = _open(path, 0x8000);
    if (file < 0) { Log_Printf("Error while trying to read %s\n", path); exit(1); }
    LOAD_BYTES(g_pHudFontData525E58);
    sprintf(path, "%s\\yellow_s.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[17] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\pos_s.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[23] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\speed_s.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[26] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\yellow.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[18] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\pos.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[24] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\speed.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[27] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\yellow_h.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[19] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\pos_h.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[25] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
    sprintf(path, "%s\\speed_h.lft", g_raceFontAssetDirectory);
    handle = Font_Load(path, 0);
    g_raceHudAssetHandles[28] = (GfxSpriteHandle *)(uintptr_t)(uint32_t)handle;
    if (handle == -1) { Log_Printf("Cannot get a font handle\n"); exit(-1); }
}

typedef struct HudOverlayText {
    char trophy_error[38];
    unsigned char opaque_26[2];
    char trophy_path[10];
    unsigned char opaque_32[2];
    char wide_signs_error[40];
    char wide_signs_path[12];
    char standard_signs_error[40];
    char standard_signs_path[12];
    char small_signs_error[40];
    char small_signs_path[12];
    char wide_panel2_error[39];
    unsigned char opaque_f7[1];
    char wide_panel2_path[11];
    unsigned char opaque_103[1];
    char wide_panel1_error[39];
    unsigned char opaque_12b[1];
    char wide_panel1_path[11];
    unsigned char opaque_137[1];
    char standard_panel_error[41];
    unsigned char opaque_161[3];
    char standard_panel_path[13];
    unsigned char opaque_171[3];
    char small_panel_error[41];
    unsigned char opaque_19d[3];
    char small_panel_path[13];
} HudOverlayText;
HudOverlayText g_hudOverlayText = {
    "Error while trying to read POKAL.PIC\n",
    {0},
    "pokal.pic",
    {0},
    "Error while trying to read H_SIGNS.PIC\n",
    "h_signs.pic",
    "Error while trying to read N_SIGNS.PIC\n",
    "n_signs.pic",
    "Error while trying to read S_SIGNS.PIC\n",
    "s_signs.pic",
    "Error while trying to read H_PAN2.PIC\n",
    {0},
    "h_pan2.pic",
    {0},
    "Error while trying to read H_PAN1.PIC\n",
    {0},
    "h_pan1.pic",
    {0},
    "Error while trying to read N_PANGFX.PIC\n",
    {0},
    "n_pangfx.pic",
    {0},
    "Error while trying to read S_PANGFX.PIC\n",
    {0},
    "s_pangfx.pic"
};
enum {
    HUD_TEXT_TROPHY_ERROR = offsetof(HudOverlayText,trophy_error),
    HUD_TEXT_TROPHY_PATH = offsetof(HudOverlayText,trophy_path),
    HUD_TEXT_WIDE_SIGNS_ERROR = offsetof(HudOverlayText,wide_signs_error),
    HUD_TEXT_WIDE_SIGNS_PATH = offsetof(HudOverlayText,wide_signs_path),
    HUD_TEXT_STANDARD_SIGNS_ERROR = offsetof(HudOverlayText,standard_signs_error),
    HUD_TEXT_STANDARD_SIGNS_PATH = offsetof(HudOverlayText,standard_signs_path),
    HUD_TEXT_SMALL_SIGNS_ERROR = offsetof(HudOverlayText,small_signs_error),
    HUD_TEXT_SMALL_SIGNS_PATH = offsetof(HudOverlayText,small_signs_path),
    HUD_TEXT_WIDE_PANEL2_ERROR = offsetof(HudOverlayText,wide_panel2_error),
    HUD_TEXT_WIDE_PANEL2_PATH = offsetof(HudOverlayText,wide_panel2_path),
    HUD_TEXT_WIDE_PANEL1_ERROR = offsetof(HudOverlayText,wide_panel1_error),
    HUD_TEXT_WIDE_PANEL1_PATH = offsetof(HudOverlayText,wide_panel1_path),
    HUD_TEXT_STANDARD_PANEL_ERROR = offsetof(HudOverlayText,standard_panel_error),
    HUD_TEXT_STANDARD_PANEL_PATH = offsetof(HudOverlayText,standard_panel_path),
    HUD_TEXT_SMALL_PANEL_ERROR = offsetof(HudOverlayText,small_panel_error),
    HUD_TEXT_SMALL_PANEL_PATH = offsetof(HudOverlayText,small_panel_path)
};
typedef char HudOverlayTextSize[(sizeof(HudOverlayText)==429)?1:-1];
typedef char HudOverlayTextFields[(
    HUD_TEXT_TROPHY_ERROR==0 &&
    sizeof(((HudOverlayText *)0)->trophy_error)==38 &&
    HUD_TEXT_TROPHY_PATH==40 &&
    sizeof(((HudOverlayText *)0)->trophy_path)==10 &&
    HUD_TEXT_WIDE_SIGNS_ERROR==52 &&
    sizeof(((HudOverlayText *)0)->wide_signs_error)==40 &&
    HUD_TEXT_WIDE_SIGNS_PATH==92 &&
    sizeof(((HudOverlayText *)0)->wide_signs_path)==12 &&
    HUD_TEXT_STANDARD_SIGNS_ERROR==104 &&
    sizeof(((HudOverlayText *)0)->standard_signs_error)==40 &&
    HUD_TEXT_STANDARD_SIGNS_PATH==144 &&
    sizeof(((HudOverlayText *)0)->standard_signs_path)==12 &&
    HUD_TEXT_SMALL_SIGNS_ERROR==156 &&
    sizeof(((HudOverlayText *)0)->small_signs_error)==40 &&
    HUD_TEXT_SMALL_SIGNS_PATH==196 &&
    sizeof(((HudOverlayText *)0)->small_signs_path)==12 &&
    HUD_TEXT_WIDE_PANEL2_ERROR==208 &&
    sizeof(((HudOverlayText *)0)->wide_panel2_error)==39 &&
    HUD_TEXT_WIDE_PANEL2_PATH==248 &&
    sizeof(((HudOverlayText *)0)->wide_panel2_path)==11 &&
    HUD_TEXT_WIDE_PANEL1_ERROR==260 &&
    sizeof(((HudOverlayText *)0)->wide_panel1_error)==39 &&
    HUD_TEXT_WIDE_PANEL1_PATH==300 &&
    sizeof(((HudOverlayText *)0)->wide_panel1_path)==11 &&
    HUD_TEXT_STANDARD_PANEL_ERROR==312 &&
    sizeof(((HudOverlayText *)0)->standard_panel_error)==41 &&
    HUD_TEXT_STANDARD_PANEL_PATH==356 &&
    sizeof(((HudOverlayText *)0)->standard_panel_path)==13 &&
    HUD_TEXT_SMALL_PANEL_ERROR==372 &&
    sizeof(((HudOverlayText *)0)->small_panel_error)==41 &&
    HUD_TEXT_SMALL_PANEL_PATH==416 &&
    sizeof(((HudOverlayText *)0)->small_panel_path)==13
)?1:-1];

/* @original sub_0041AF70 (IGN_WIN.EXE @ 0x0041AF70, original source unknown) */
/* Complete native register/frame/publication schedule after whole-owner C
 * controls remain different; see windows_particle_ghost_hud_native.md. */
__declspec(naked)
void sub_0041AF70(void)
{
    typedef struct HudOverlayNativeFrame {
        unsigned int saved_edi, saved_esi;
        void *return_address;
    } HudOverlayNativeFrame;
    enum { HUD_WORD=sizeof(unsigned int) };
    typedef char HudOverlayFrame12[(sizeof(HudOverlayNativeFrame)==12)?1:-1];
    typedef char HudOverlaySaves[(offsetof(HudOverlayNativeFrame,return_address)==8 && HUD_WORD==4)?1:-1];
    __asm {
        push esi
        push edi
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_SMALL_PANEL_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_0
        push offset g_hudOverlayText + HUD_TEXT_SMALL_PANEL_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_0:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSourceA], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_0
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSourceA]
overlay_allocated_0:
        push edi
        mov dword ptr [g_raceHudAssetSourceA], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_STANDARD_PANEL_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_1
        push offset g_hudOverlayText + HUD_TEXT_STANDARD_PANEL_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_1:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSourceB], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_1
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSourceB]
overlay_allocated_1:
        push edi
        mov dword ptr [g_raceHudAssetSourceB], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_WIDE_PANEL1_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_2
        push offset g_hudOverlayText + HUD_TEXT_WIDE_PANEL1_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_2:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSourceWideA], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_2
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSourceWideA]
overlay_allocated_2:
        push edi
        mov dword ptr [g_raceHudAssetSourceWideA], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_WIDE_PANEL2_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_3
        push offset g_hudOverlayText + HUD_TEXT_WIDE_PANEL2_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_3:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSourceWideB], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_3
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSourceWideB]
overlay_allocated_3:
        push edi
        mov dword ptr [g_raceHudAssetSourceWideB], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_SMALL_SIGNS_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_4
        push offset g_hudOverlayText + HUD_TEXT_SMALL_SIGNS_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_4:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSecondarySource], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_4
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSecondarySource]
overlay_allocated_4:
        push edi
        mov dword ptr [g_raceHudAssetSecondarySource], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_STANDARD_SIGNS_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_5
        push offset g_hudOverlayText + HUD_TEXT_STANDARD_SIGNS_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_5:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSecondarySourceStandard], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_5
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSecondarySourceStandard]
overlay_allocated_5:
        push edi
        mov dword ptr [g_raceHudAssetSecondarySourceStandard], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_WIDE_SIGNS_PATH
        call _open
        add esp, 2*HUD_WORD
        mov esi, eax
        test esi, esi
        jge short overlay_open_ready_6
        push offset g_hudOverlayText + HUD_TEXT_WIDE_SIGNS_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_6:
        push esi
        call _filelength
        add esp, HUD_WORD
        mov edi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push edi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAssetSecondarySourceWide], eax
        add dword ptr [g_variable494980], edi
        test eax, eax
        jne short overlay_allocated_6
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAssetSecondarySourceWide]
overlay_allocated_6:
        push edi
        mov dword ptr [g_raceHudAssetSecondarySourceWide], eax
        push eax
        push esi
        call _read
        add esp, 3*HUD_WORD
        push esi
        call _close
        add esp, HUD_WORD
        push 0x8000
        push offset g_hudOverlayText + HUD_TEXT_TROPHY_PATH
        call _open
        add esp, 2*HUD_WORD
        mov edi, eax
        test edi, edi
        jge short overlay_open_ready_7
        push offset g_hudOverlayText + HUD_TEXT_TROPHY_ERROR
        call Log_Printf
        add esp, HUD_WORD
        push 1
        call exit
        add esp, HUD_WORD
overlay_open_ready_7:
        push edi
        call _filelength
        add esp, HUD_WORD
        mov esi, eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push esi
        push eax
        call Mem_Alloc
        add esp, 2*HUD_WORD
        mov dword ptr [g_raceHudAlternateSource], eax
        add dword ptr [g_variable494980], esi
        test eax, eax
        jne short overlay_allocated_7
        call Mem_FatalOutOfMemory
        mov eax, dword ptr [g_raceHudAlternateSource]
overlay_allocated_7:
        push esi
        mov dword ptr [g_raceHudAlternateSource], eax
        push eax
        push edi
        call _read
        add esp, 3*HUD_WORD
        push edi
        call _close
        add esp, HUD_WORD
        pop edi
        pop esi
        ret
    }
}
#undef LOAD_BYTES
