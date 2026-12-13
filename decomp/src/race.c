#include "race.h"
#include "surface.h"
#include "menu.h"
#include "lisa3d.h"
#include "platform.h"
#include "resources.h"
#include "geputget.h"
#include "renderer.h"
#include "mem.h"
#include "log.h"
#include "color.h"
#include "file.h"
#include "audio.h"
#include "random.h"
#include "crt_float_to_integer.h"
#include "crt_fmod.h"
#include "crt_inverse_trig_entry.h"
#include <math.h>
#include <float.h>
#include <io.h>
#include <stddef.h>
#include <stdlib.h>

/* Original x87 conversion ABI: ST(0) input, EDX:EAX signed-64 result.
 * Only the low result word is consumed here. See windows_race_vc42_x87.md. */
extern __int64 __cdecl _ftol(void);

extern int32_t g_CurrentTrackIndex; /* VA 0x00552FC4; menu-owned */
extern volatile int32_t g_variable5DAFF8; /* VA 0x005DAFF8; game_state-owned */

extern RaceNotification * volatile g_pRaceNotifications; /* VA 0x00552F24 */
extern uint8_t * volatile g_pTrackCOL; /* VA 0x0054F900 */
extern uint8_t * volatile g_pActiveTAB; /* VA 0x00563BE4 */
extern volatile int32_t g_gameMode527F6C; /* VA 0x00527F6C */
extern volatile double g_raceTime553090; /* VA 0x00553090 */
extern volatile int32_t g_raceHudFontLayoutIndex527F2C; /* VA 0x00527F2C; shared PE zero region */
extern volatile int32_t g_ScreenSizeSetting; /* VA 0x00527F28 */
extern volatile int32_t g_IsSplitScreen; /* VA 0x0055306C */
extern int32_t g_ActiveFontColor; /* VA 0x0054F9D4; shared PE zero region */
extern const int32_t * volatile g_SpeedoPosition; /* VA 0x00553770 */
extern uint8_t * volatile g_raceHudAssetSourceA; /* VA 0x00563C08 */
extern uint8_t * volatile g_raceHudAssetSourceB; /* VA 0x00563C00 */
extern uint8_t * volatile g_raceHudAssetSourceWideA; /* VA 0x00601660 */
extern uint8_t * volatile g_raceHudAssetSourceWideB; /* VA 0x00601670 */
extern uint8_t * volatile g_raceHudAssetSecondarySource; /* VA 0x0054F990 */
extern uint8_t * volatile g_raceHudAssetSecondarySourceStandard; /* VA 0x0054F910 */
extern uint8_t * volatile g_raceHudAssetSecondarySourceWide; /* VA 0x0054F950 */
extern uint8_t * volatile g_raceHudAssetSourceBaseA; /* VA 0x00563BDC */
extern uint8_t * volatile g_raceHudAssetSourceBaseB; /* VA 0x00563BD8 */
extern const int32_t * volatile g_raceHudAssetTable; /* VA 0x00563D8C */
extern const int32_t * volatile g_raceHudCoordinateTable; /* VA 0x00553780 */
extern volatile int32_t g_raceHudAssetPitch; /* VA 0x005285CC */
extern volatile int32_t g_raceHudAssetTilePitch; /* VA 0x00563BF8 */
extern uint8_t * volatile g_raceHudAssetSecondaryBase; /* VA 0x00563D50 */
extern GfxSpriteHandle * volatile g_raceHudAssetHandles[49]; /* VA 0x005285E0 */
extern uint8_t * volatile g_raceHudAlternateSource; /* VA 0x0060166C */
extern GfxSpriteHandle * volatile g_raceHudResultHandles[6]; /* VA 0x005286F4 */
extern GfxSpriteHandle * volatile g_raceHudSystemGridHandles[12]; /* VA 0x0052870C */
extern GfxSpriteHandle * volatile g_raceHudSmallGridHandles[10]; /* VA 0x0052873C */
extern GfxSpriteHandle * volatile g_raceHudAssetGridHandles[12]; /* VA 0x00528764 */
extern GfxSpriteHandle * volatile g_raceHudPanelHandle; /* VA 0x00528794 */
extern GfxSpriteHandle * volatile g_raceHudSecondaryPanelHandles[3]; /* VA 0x00528798 */
extern GfxSpriteHandle * volatile g_raceHudAlternateHandles[4][3]; /* VA 0x005287B8 */
extern GfxSpriteHandle * volatile g_raceHudTallHandle; /* VA 0x005287EC */
extern GfxSpriteHandle * volatile g_raceHudWideTallHandle; /* VA 0x005287F0 */
extern GfxSpriteHandle * volatile g_raceHudMarkerHandle; /* VA 0x005287F4 */
extern int32_t g_raceHudLayoutSelectorTable[24]; /* VA 0x00563C80; written by scene initialization */
/* The Windows sprite descriptor directly precedes the three HUD layouts. */
extern int32_t g_sysGfxSpriteTableData[4];
extern int32_t g_raceHudPositionCompact[8];
extern int32_t g_raceHudPositionStandard[8];
extern int32_t g_raceHudPositionWide[8];
/* Coordinate records selected by the authenticated HUD asset refresh. */
extern int32_t g_raceHudAssetCoordinateCompact[28];
extern int32_t g_raceHudAssetCoordinateStandard[28];
extern int32_t g_raceHudAssetCoordinateWide[28]; /* VA00497D08; canonical initialized span in race_player_hud.c. */


/* Three contiguous HUD rectangle tables at VA 0x004974F8. */
extern int32_t g_raceHudAssetTableCompact[144];
extern int32_t g_raceHudAssetTableStandard[144];
extern int32_t g_raceHudAssetTableWide[144];

extern char g_raceFormattedTime4CD888[16]; /* VA 0x004CD888 */
extern uint8_t g_raceFadedPalette4CD8A8[768]; /* VA 0x004CD8A8 */
int32_t g_leaderVehicle4949A4 = 0; /* VA 0x004949A4 */
int32_t g_leaderDebounceTimer4949A8 = 0; /* VA 0x004949A8 */
extern volatile int32_t g_ActiveVehicleIndex; /* VA 0x005285C0 */
extern volatile double g_raceOrderingElapsedTime5285D8; /* VA 0x005285D8 */
extern volatile int32_t g_raceOrderingModeFlag553068; /* VA 0x00553068 */
extern volatile int32_t g_raceOrderingTrackIndex552F54; /* VA 0x00552F54 */
extern uint8_t * volatile g_pRaceOrderingTrackRecords563D7C; /* VA 0x00563D7C */
extern volatile int32_t g_raceOrderingResult6035E0; /* VA 0x006035E0 */
extern volatile int32_t g_raceOrderingResetState5530E0; /* VA 0x005530E0 */
extern uint8_t * volatile g_pVehicleCameraStates; /* VA 0x00563D54 */
extern volatile double g_RaceTimer_P2; /* VA 0x00552E48 */
double g_carSpeedThresholds492418[12] = {
    20.0, 40.0, 40.0, 40.0, 40.0, 130.0, 40.0, 40.0, 130.0, 40.0, 40.0, 40.0
}; /* VA 0x00492418 */
double g_carSpeedScales492478[12] = {
    90.0, 90.0, 90.0, 80.0, 80.0, 205.0, 90.0, 80.0, 205.0, 80.0, 80.0, 90.0
}; /* VA 0x00492478 */
int32_t g_carCameraDivisors4924D8[12] = {
    14, 6, 16, 11, 9, 7, 10, 8, 9, 5, 5, 1
}; /* VA 0x004924D8 */
extern uint8_t * volatile g_pShadeTable5DFE64; /* VA 0x005DFE64 */
extern uint8_t * volatile g_pGameSurfaceBuffer563D40; /* VA 0x00563D40 */
extern volatile int32_t g_variable55307C; /* VA 0x0055307C */
extern volatile int32_t g_ConfirmationPromptType; /* VA 0x00601674 */
extern volatile int32_t g_racePauseElapsedMilliseconds; /* VA 0x00525E48 */
#pragma data_seg(".RTEXT$D")
char g_restartConfirmStrings[6][30] = {
    "RESTART? (Y/N)",
    "NEUSTART? (J/N)",
    "RIAVVIA? (S/N)",
    "iREINICIAR? (S/N)",
    "STARTA OM? (J/N)",
    "REDEMARRER? (O/N)"
}; /* VA 0x00495300 */
#pragma data_seg()
#pragma data_seg(".RTEXT$C")
char g_quitConfirmStrings[6][30] = {
    "QUIT? (Y/N)",
    "BEENDEN? (J/N)",
    "ESCI? (S/N)",
    "iSALIR? (S/N)",
    "AVSLUTA? (J/N)",
    "QUITTER? (O/N)"
}; /* VA 0x00495248 */
#pragma data_seg()

/* Private native frame and existing scalar widths;no backing storage. */
typedef struct RaceHudLayoutFrame {
    uint32_t saved_ebx, return_address;
} RaceHudLayoutFrame;
enum { RACE_HUD_WORD = sizeof(int32_t) };
typedef char Race_HudLayoutNativeViews[(sizeof(RaceHudLayoutFrame)==8 &&
    RACE_HUD_WORD==4 && sizeof(g_gameResolutionMode)==4 &&
    sizeof(g_ScreenSizeSetting)==4 && sizeof(g_IsSplitScreen)==4 &&
    sizeof(g_raceHudFontLayoutIndex527F2C)==4 && sizeof(g_SpeedoPosition)==4 &&
    sizeof(g_ActiveFontColor)==4 && sizeof(g_raceHudLayoutSelectorTable)==96 &&
    sizeof(g_raceHudPositionCompact)==32 && sizeof(g_raceHudPositionStandard)==32 &&
    sizeof(g_raceHudPositionWide)==32) ? 1 : -1];

/* @original Race_SelectHudLayout (IGN_WIN.EXE @ 0x0041F3A0, unknown original source)
 * Preserve three input reads before font6,selector read before font7,and color
 * publication before the last pointer case. C register/flag/fault scheduling
 * variants remain different. See windows_race_cpu_matching.md.
 * @fidelity ADAPTED
 * @deviation DEV-010
 */
__declspec(naked)
void Race_SelectHudLayout(void)
{
    __asm {
        push ebx
        mov edx, dword ptr [g_gameResolutionMode]
        mov eax, dword ptr [g_ScreenSizeSetting]
        mov ebx, dword ptr [g_IsSplitScreen]
        lea ecx, [eax+edx*RACE_HUD_WORD]
        test edx, edx
        mov dword ptr [g_raceHudFontLayoutIndex527F2C], 6
        lea eax, [ebx+ecx*2]
        mov ecx, dword ptr [g_raceHudLayoutSelectorTable+eax*RACE_HUD_WORD]
        je short hud_native_mode_done
        mov dword ptr [g_raceHudFontLayoutIndex527F2C], 7
hud_native_mode_done:
        test ecx, ecx
        jne short hud_native_standard
        mov dword ptr [g_SpeedoPosition], offset g_raceHudPositionCompact
hud_native_standard:
        cmp ecx, 1
        jne short hud_native_color
        mov dword ptr [g_SpeedoPosition], offset g_raceHudPositionStandard
hud_native_color:
        mov dword ptr [g_ActiveFontColor], ecx
        cmp ecx, 2
        jne short hud_native_return
        mov dword ptr [g_SpeedoPosition], offset g_raceHudPositionWide
hud_native_return:
        pop ebx
        ret
    }
}

/*
 * @original Race_RebuildHudAssets (IGN_WIN.EXE @ 0x0041F410, unknown original source)
 * @fidelity EXACT
 */
void Race_RebuildHudAssets(void) {
    const int32_t *table;
    const int32_t *height_table;
    uint8_t *base_a;
    uint8_t *wide_base;
    uint8_t *secondary_base;
    int32_t pitch;
    SpriteDesc descriptor;
    GfxSpriteHandle *result;
    uint32_t pixel_address;
    int32_t i;
    int32_t row;
    int32_t column;

    if (g_ActiveFontColor == 0) {
        base_a = g_raceHudAssetSourceA;
        secondary_base = g_raceHudAssetSecondarySource;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = base_a;
        g_raceHudAssetTable = g_raceHudAssetTableCompact;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateCompact;
        g_raceHudAssetPitch = 123;
        g_raceHudAssetTilePitch = 56;
        g_raceHudAssetSecondaryBase = secondary_base;
    }
    if (g_ActiveFontColor == 1) {
        base_a = g_raceHudAssetSourceB;
        secondary_base = g_raceHudAssetSecondarySourceStandard;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = base_a;
        g_raceHudAssetTable = g_raceHudAssetTableStandard;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateStandard;
        g_raceHudAssetPitch = 227;
        g_raceHudAssetTilePitch = 112;
        g_raceHudAssetSecondaryBase = secondary_base;
    }
    if (g_ActiveFontColor == 2) {
        base_a = g_raceHudAssetSourceWideA;
        wide_base = g_raceHudAssetSourceWideB;
        secondary_base = g_raceHudAssetSecondarySourceWide;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = wide_base;
        g_raceHudAssetSecondaryBase = secondary_base;
        g_raceHudAssetPitch = 256;
        g_raceHudAssetTable = g_raceHudAssetTableWide;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateWide;
        g_raceHudAssetTilePitch = 256;
    }

    table = g_raceHudAssetTable;
    descriptor.width = table[2];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[3];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[1] * (uint32_t)pitch +
        (uint32_t)g_raceHudAssetTable[0] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
        g_raceHudAssetHandles[0]);

    table = g_raceHudAssetTable;
    descriptor.width = table[6];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[7];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[5] * (uint32_t)pitch +
        (uint32_t)table[4] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
        g_raceHudAssetHandles[1]);

    table = g_raceHudAssetTable;
    descriptor.width = table[10];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[11];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[9] * (uint32_t)pitch +
        (uint32_t)table[8] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
        g_raceHudAssetHandles[2]);

    table = g_raceHudAssetTable;
    descriptor.width = table[14];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[15];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[13] * (uint32_t)pitch +
        (uint32_t)table[12] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
        g_raceHudAssetHandles[3]);

    table = g_raceHudAssetTable;
    descriptor.width = table[106];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[107];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[105] * (uint32_t)pitch +
        (uint32_t)table[104] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
        g_raceHudAssetHandles[4]);

    for (i = 0; i < 9; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[18 + i * 4];
        pitch = g_raceHudAssetPitch;
        descriptor.height = table[19 + i * 4];
        descriptor.stride = pitch;
        descriptor.field_18 = 0;
        descriptor.field_1c = 0;
        pixel_address = (uint32_t)g_raceHudAssetSourceBaseB +
            (uint32_t)table[17 + i * 4] * (uint32_t)pitch +
            (uint32_t)table[16 + i * 4] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        (void)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
            g_raceHudAssetHandles[5 + i]);
    }

    for (i = 0; i < 3; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[110 + i * 4];
        pitch = g_raceHudAssetPitch;
        descriptor.height = table[111 + i * 4];
        descriptor.stride = pitch;
        pixel_address = (uint32_t)g_raceHudAssetSourceBaseA +
            (uint32_t)table[109 + i * 4] * (uint32_t)pitch +
            (uint32_t)table[108 + i * 4] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
            g_raceHudAssetHandles[14 + i]);
        g_raceHudAssetHandles[14 + i] = result;
    }

    for (i = 0; i < 4; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[134];
        descriptor.height = table[135];
        descriptor.stride = 227;
        descriptor.field_18 = 0;
        descriptor.field_1c = 0;
        pixel_address = (uint32_t)g_raceHudAssetSourceB +
            ((uint32_t)table[135] * (uint32_t)i + (uint32_t)g_raceHudAssetTable[133]) *
                227u + (uint32_t)g_raceHudAssetTable[132] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
            g_raceHudAssetHandles[29 + i]);
        g_raceHudAssetHandles[29 + i] = result;
    }

    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 4; ++column) {
            table = g_raceHudAssetTable;
            height_table = g_raceHudAssetTable;
            descriptor.width = table[138];
            descriptor.height = height_table[139];
            descriptor.stride = g_raceHudAssetTilePitch;
            descriptor.field_18 = 0;
            descriptor.field_1c = 0;
            pixel_address = (uint32_t)g_raceHudAssetSecondaryBase +
                ((uint32_t)height_table[139] * (uint32_t)row + (uint32_t)g_raceHudAssetTable[137]) *
                    (uint32_t)g_raceHudAssetTilePitch + (uint32_t)table[138] *
                    (uint32_t)column + (uint32_t)g_raceHudAssetTable[136] + 0x34eu;
            descriptor.pixels = (void *)pixel_address;
            result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor,
                g_raceHudAssetHandles[33 + row * 4 + column]);
            g_raceHudAssetHandles[33 + row * 4 + column] = result;
        }
    }
}

/* The two reserved descriptor words are deliberately untouched, as in the PE. */
#define RACE_HUD_DESCRIPTOR(w, h, p, s, ox, oy) \
    do { \
        descriptor.width = (w); \
        descriptor.height = (h); \
        descriptor.pixels = (void *)(p); \
        descriptor.stride = (s); \
        descriptor.field_18 = (ox); \
        descriptor.field_1c = (oy); \
    } while (0)

/* @original Race_InitHudAssets (IGN_WIN.EXE @ 0x0041E990, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-010
 */
void Race_InitHudAssets(void) {
    const int32_t *table;
    const int32_t *height_table;
    uint8_t *base_a;
    uint8_t *wide_base;
    uint8_t *secondary_base;
    int32_t pitch;
    SpriteDesc descriptor;
    GfxSpriteHandle *result;
    uint32_t pixel_address;
    int32_t i;
    int32_t row;
    int32_t column;

    if (g_ActiveFontColor == 0) {
        base_a = g_raceHudAssetSourceA;
        secondary_base = g_raceHudAssetSecondarySource;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = base_a;
        g_raceHudAssetTable = g_raceHudAssetTableCompact;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateCompact;
        g_raceHudAssetPitch = 123;
        g_raceHudAssetTilePitch = 56;
        g_raceHudAssetSecondaryBase = secondary_base;
    }
    if (g_ActiveFontColor == 1) {
        base_a = g_raceHudAssetSourceB;
        secondary_base = g_raceHudAssetSecondarySourceStandard;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = base_a;
        g_raceHudAssetTable = g_raceHudAssetTableStandard;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateStandard;
        g_raceHudAssetPitch = 227;
        g_raceHudAssetTilePitch = 112;
        g_raceHudAssetSecondaryBase = secondary_base;
    }
    if (g_ActiveFontColor == 2) {
        base_a = g_raceHudAssetSourceWideA;
        wide_base = g_raceHudAssetSourceWideB;
        secondary_base = g_raceHudAssetSecondarySourceWide;
        g_raceHudAssetSourceBaseA = base_a;
        g_raceHudAssetSourceBaseB = wide_base;
        g_raceHudAssetSecondaryBase = secondary_base;
        g_raceHudAssetPitch = 256;
        g_raceHudAssetTable = g_raceHudAssetTableWide;
        g_raceHudCoordinateTable = g_raceHudAssetCoordinateWide;
        g_raceHudAssetTilePitch = 256;
    }

    Race_SelectHudLayout();

    table = g_raceHudAssetTable;
    descriptor.width = table[2];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[3];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[1] * (uint32_t)pitch +
        (uint32_t)g_raceHudAssetTable[0] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    g_raceHudAssetHandles[0] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    table = g_raceHudAssetTable;
    descriptor.width = table[6];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[7];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[5] * (uint32_t)pitch +
        (uint32_t)table[4] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    g_raceHudAssetHandles[1] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    table = g_raceHudAssetTable;
    descriptor.width = table[10];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[11];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[9] * (uint32_t)pitch +
        (uint32_t)table[8] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    g_raceHudAssetHandles[2] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    table = g_raceHudAssetTable;
    descriptor.width = table[14];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[15];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[13] * (uint32_t)pitch +
        (uint32_t)table[12] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    g_raceHudAssetHandles[3] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    table = g_raceHudAssetTable;
    descriptor.width = table[106];
    pitch = g_raceHudAssetPitch;
    descriptor.height = table[107];
    descriptor.stride = pitch;
    descriptor.field_18 = 0;
    descriptor.field_1c = 0;
    pixel_address = (uint32_t)g_raceHudAssetSourceBaseA + (uint32_t)table[105] * (uint32_t)pitch +
        (uint32_t)table[104] + 0x34eu;
    descriptor.pixels = (void *)pixel_address;
    g_raceHudAssetHandles[4] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    for (i = 0; i < 9; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[18 + i * 4];
        pitch = g_raceHudAssetPitch;
        descriptor.height = table[19 + i * 4];
        descriptor.stride = pitch;
        descriptor.field_18 = 0;
        descriptor.field_1c = 0;
        pixel_address = (uint32_t)g_raceHudAssetSourceBaseB +
            (uint32_t)table[17 + i * 4] * (uint32_t)pitch +
            (uint32_t)table[16 + i * 4] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        g_raceHudAssetHandles[5 + i] =
        Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
    }

    for (i = 0; i < 3; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[110 + i * 4];
        pitch = g_raceHudAssetPitch;
        descriptor.height = table[111 + i * 4];
        descriptor.stride = pitch;
        descriptor.field_18 = 0;
        descriptor.field_1c = 0;
        pixel_address = (uint32_t)g_raceHudAssetSourceBaseA +
            (uint32_t)table[109 + i * 4] * (uint32_t)pitch +
            (uint32_t)table[108 + i * 4] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
        g_raceHudAssetHandles[14 + i] = result;
    }

    for (i = 0; i < 4; ++i) {
        table = g_raceHudAssetTable;
        descriptor.width = table[134];
        descriptor.height = table[135];
        descriptor.stride = 227;
        descriptor.field_18 = 0;
        descriptor.field_1c = 0;
        pixel_address = (uint32_t)g_raceHudAssetSourceB +
            ((uint32_t)table[135] * (uint32_t)i + (uint32_t)g_raceHudAssetTable[133]) *
                227u + (uint32_t)g_raceHudAssetTable[132] + 0x34eu;
        descriptor.pixels = (void *)pixel_address;
        result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
        g_raceHudAssetHandles[29 + i] = result;
    }

    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 4; ++column) {
            table = g_raceHudAssetTable;
            height_table = g_raceHudAssetTable;
            descriptor.width = table[138];
            descriptor.height = height_table[139];
            descriptor.stride = g_raceHudAssetTilePitch;
            descriptor.field_18 = 0;
            descriptor.field_1c = 0;
            pixel_address = (uint32_t)g_raceHudAssetSecondaryBase +
                ((uint32_t)height_table[139] * (uint32_t)row + (uint32_t)g_raceHudAssetTable[137]) *
                    (uint32_t)g_raceHudAssetTilePitch + (uint32_t)table[138] *
                    (uint32_t)column + (uint32_t)g_raceHudAssetTable[136] + 0x34eu;
            descriptor.pixels = (void *)pixel_address;
            result = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
            g_raceHudAssetHandles[33 + row * 4 + column] = result;
        }
    }

    for (i = 0; i < 6; ++i) {
        RACE_HUD_DESCRIPTOR(29, 24, (uint32_t)g_pSysGfxPic + 0x5431u +
            (uint32_t)i * 0x1800u, 256, 0, 0);
        g_raceHudResultHandles[i] = Gfx_HandleOpDispatch(
            (const GfxSpriteDescriptor *)&descriptor, NULL);
    }
    for (row = 0; row < 3; ++row) {
        for (column = 0; column < 4; ++column) {
            RACE_HUD_DESCRIPTOR(51, 44, (uint32_t)g_pSysGfxPic + 0x34eu +
                (uint32_t)row * 0x2c00u + (uint32_t)column * 0x33u, 256, 0, 0);
            g_raceHudSystemGridHandles[row * 4 + column] = Gfx_HandleOpDispatch(
                (const GfxSpriteDescriptor *)&descriptor, NULL);
        }
    }
    for (row = 0; row < 3; ++row) {
        for (column = 0; column < 4; ++column) {
            RACE_HUD_DESCRIPTOR(12, 17, (uint32_t)g_raceHudAssetSourceB + 0x7e98u +
                (uint32_t)row * 12u + (uint32_t)column * 0xf13u, 227, 0, 0);
            g_raceHudAssetGridHandles[row * 4 + column] = Gfx_HandleOpDispatch(
                (const GfxSpriteDescriptor *)&descriptor, NULL);
        }
    }
    for (row = 0; row < 2; ++row) {
        for (column = 0; column < 5; ++column) {
            RACE_HUD_DESCRIPTOR(24, 23, (uint32_t)g_raceHudAssetSourceB + 0x3a1u +
                (uint32_t)row * 0x1465u + (uint32_t)column * 0x18u, 227, 0, 0);
            g_raceHudSmallGridHandles[row * 5 + column] = Gfx_HandleOpDispatch(
                (const GfxSpriteDescriptor *)&descriptor, NULL);
        }
    }
    RACE_HUD_DESCRIPTOR(7, 120, (uint32_t)g_raceHudAssetSourceB + 0x7e8fu, 227, 0, 0);
    g_raceHudTallHandle = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(7, 300, (uint32_t)g_raceHudAssetSourceWideB + 0x42fu, 256, 0, 0);
    g_raceHudWideTallHandle = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(17, 12, (uint32_t)g_raceHudAssetSourceB + 0xbae4u, 227, 0, 0);
    g_raceHudMarkerHandle = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(153, 50, (uint32_t)g_pSysGfxPic + 0xc14eu, 256, 0, 0);
    g_raceHudPanelHandle = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(28, 25, (uint32_t)g_pSysGfxPic + 0x41au, 256, 0, 0);
    g_pCreditIconSprite = Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&descriptor, NULL);

    RACE_HUD_DESCRIPTOR(89, 84, (uint32_t)g_pSysG2Pic + 999u, 242, 0x2c00, 0x2a00);
    g_raceHudSecondaryPanelHandles[0] = Gfx_HandleOpDispatch(
        (const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(89, 84, (uint32_t)g_pSysG2Pic + 0x567eu, 242, 0x2c00, 0x2a00);
    g_raceHudSecondaryPanelHandles[1] = Gfx_HandleOpDispatch(
        (const GfxSpriteDescriptor *)&descriptor, NULL);
    RACE_HUD_DESCRIPTOR(89, 84, (uint32_t)g_pSysG2Pic + 0x56d7u, 242, 0x2c00, 0x2a00);
    g_raceHudSecondaryPanelHandles[2] = Gfx_HandleOpDispatch(
        (const GfxSpriteDescriptor *)&descriptor, NULL);
    for (i = 0; i < 3; ++i) {
        RACE_HUD_DESCRIPTOR(61, 103, (uint32_t)g_raceHudAlternateSource + 0x34eu +
            (uint32_t)i * 0x3du, 207, 0x1e00, 0x3300);
        g_raceHudAlternateHandles[0][i] = Gfx_HandleOpDispatch(
            (const GfxSpriteDescriptor *)&descriptor, NULL);
    }
    for (i = 0; i < 3; ++i) {
        RACE_HUD_DESCRIPTOR(61, 94, (uint32_t)g_raceHudAlternateSource + 0x5697u +
            (uint32_t)i * 0x3du, 207, 0x1e00, 0x2f00);
        g_raceHudAlternateHandles[1][i] = Gfx_HandleOpDispatch(
            (const GfxSpriteDescriptor *)&descriptor, NULL);
    }
    /* Original extra request: uses the last descriptor and is overwritten below. */
    g_raceHudAlternateHandles[2][0] = Gfx_HandleOpDispatch(
        (const GfxSpriteDescriptor *)&descriptor, NULL);
    for (i = 0; i < 3; ++i) {
        RACE_HUD_DESCRIPTOR(69, 136, (uint32_t)g_raceHudAlternateSource + 0xa299u +
            (uint32_t)i * 0x45u, 207, 0x2200, 0x4400);
        g_raceHudAlternateHandles[2][i] = Gfx_HandleOpDispatch(
            (const GfxSpriteDescriptor *)&descriptor, NULL);
    }
    for (i = 0; i < 3; ++i) {
        RACE_HUD_DESCRIPTOR(61, 93, (uint32_t)g_raceHudAlternateSource + 0x11091u +
            (uint32_t)i * 0x3du, 207, 0x1e00, 0x2e00);
        g_raceHudAlternateHandles[3][i] = Gfx_HandleOpDispatch(
            (const GfxSpriteDescriptor *)&descriptor, NULL);
    }
}

#undef RACE_HUD_DESCRIPTOR


/* @original Race_ReleaseHudAssets (IGN_WIN.EXE @ 0x00420990, original source unknown)
 * @fidelity EXACT
 */
void Race_ReleaseHudAssets(void) {
    int32_t i;
    int32_t group;

    (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[0]);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[1]);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[2]);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[3]);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[4]);
    for (i = 5; i < 14; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[i]);
    }
    for (i = 14; i < 17; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[i]);
    }
    for (i = 29; i < 33; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[i]);
    }
    for (i = 33; i < 49; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetHandles[i]);
    }
    for (i = 0; i < 6; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudResultHandles[i]);
    }
    for (i = 0; i < 12; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudSystemGridHandles[i]);
    }
    for (i = 0; i < 10; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudSmallGridHandles[i]);
    }
    for (i = 0; i < 12; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudAssetGridHandles[i]);
    }
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudTallHandle);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudWideTallHandle);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudMarkerHandle);
    (void)Gfx_HandleOpDispatch(NULL, g_raceHudPanelHandle);
    for (i = 0; i < 3; ++i) {
        (void)Gfx_HandleOpDispatch(NULL, g_raceHudSecondaryPanelHandles[i]);
    }
    (void)Gfx_HandleOpDispatch(NULL, g_pCreditIconSprite);
    for (group = 0; group < 4; ++group) {
        for (i = 0; i < 3; ++i) {
            (void)Gfx_HandleOpDispatch(NULL, g_raceHudAlternateHandles[group][i]);
        }
    }
    /* Release mutates backend handle records; original globals retain the pointers. */
}

#pragma data_seg(".RTEXT$B")
char g_pauseMenuStrings[6][7][30] = {
    {
        "CONTINUE",
        "RESTART",
        "QUIT",
        "CD TRACK",
        "RETRY",
        "DEFAULT",
        "RANDOM"
    },
    {
        "WEITER",
        "NEUSTART",
        "BEENDEN",
        "CD-TITEL",
        "NOCHMAL",
        "NORMAL",
        "ZUFbLLIG"
    },
    {
        "CONTINUA",
        "RIAVVIA",
        "ESCI",
        "BRANO CD",
        "RIPROVA",
        "PREDEF.",
        "A CASO"
    },
    {
        "CONTINUAR",
        "REINICIAR",
        "SALIR",
        "PISTA CD",
        "REINTENTAR",
        "POR DEF.",
        "ALEATORIO"
    },
    {
        "FORTSbTT",
        "STARTA OM",
        "AVSLUTA",
        "CD-SPaR",
        "NYTT FcRScK",
        "STANDARD",
        "SLUMP"
    },
    {
        "CONTINUER",
        "REDEMARRER",
        "QUITTER",
        "PISTE CD ",
        "REESSAYER",
        "DEFAUT",
        "ALEATOIRE"
    }
}; /* VA 0x00494D58 */
#pragma data_seg()

extern volatile int32_t g_raceNetworkState[3]; /* VA 0x00552F10..0x00552F1B */
extern volatile int32_t g_TimeTrialActive; /* VA 0x00563DA0 */
extern volatile int32_t g_IsAttractDemoMode; /* VA 0x005DAFF0 */
extern volatile int32_t g_ChampionshipCredits; /* VA 0x00552F28 */
extern volatile int32_t g_PlayerCarChoice; /* VA 0x005530A8 */
extern volatile int32_t g_pauseMenuSelection; /* VA 0x00563C04 */
extern volatile int32_t g_CurrentCdTrackNumber; /* VA 0x00552E54 */
extern GfxSpriteHandle * volatile g_pCreditIconSprite; /* VA 0x005287E8 */

/*
 * @original Race_FormatLapTime (IGN_WIN.EXE @ 0x004407C0, race.c)
 * @fidelity EXACT
 */
char *Race_FormatLapTime(double seconds) {
    int32_t minutes;
    int32_t converted;
    int32_t seconds_part;

    minutes = (int32_t)(seconds * 0.016666666666666666);
    if (minutes > 99) {
        minutes = 99;
    }
    converted = (int32_t)seconds;
    seconds_part = converted - minutes * 60;
    converted = (int32_t)((seconds - (double)converted) * 100.0);
    sprintf(g_raceFormattedTime4CD888, "%.2d:%.2d:%.2d", minutes, seconds_part, converted);
    return g_raceFormattedTime4CD888;
}


/* Canonical percent-s operand, shared with later race formatting. */
extern char g_logStringFormat[];

/*
 * @original Race_AddNotification (IGN_WIN.EXE @ 0x00441170, race.c)
 * @fidelity EXACT
 */
/* Cache only the scan cursor;each publication reloads the live root.
 * Advance the cursor before its slot count;unchecked formatting is original.
 * See windows_notification_insertion_c_recovery.md. */
/* Preserve native base/index order and live slot reloads in ordinary C. */
int32_t Race_AddNotification(const char *text, int32_t duration_ticks, int32_t y_offset, int32_t target_player) {
    int32_t i;
    volatile RaceNotification *scan;

    scan = g_pRaceNotifications;
    i = 0;
    do {
        if (scan->active == 0) {
            break;
        }
        ++scan;
        ++i;
    } while (i < RACE_MAX_NOTIFICATIONS);
    if (i == RACE_MAX_NOTIFICATIONS) {
        return -1;
    }
    g_pRaceNotifications[i].active = 1;
    sprintf(g_pRaceNotifications[i].text, g_logStringFormat, text);
    g_pRaceNotifications[i].duration_ticks = duration_ticks;
    g_pRaceNotifications[i].y_offset = y_offset;
    g_pRaceNotifications[i].elapsed_ticks = 0;
    g_pRaceNotifications[i].target_player = target_player;
    return i;
}

/*
 * @original Race_UpdateNotifications (IGN_WIN.EXE @ 0x00441210, race.c)
 * @fidelity EXACT
 */
/* Cache the active/increment view, then reload the live root before expiration.
 * Keep the elapsed snapshot before the duration read; unsigned addition retains
 * the original wrapping tick word. See windows_notification_tick_c_recovery.md. */
void Race_UpdateNotifications(void)
{
    int32_t offset;
    RaceNotification *slot;
    int32_t elapsed;
    offset = 0;
    do {
        slot = (RaceNotification *)((uint8_t *)g_pRaceNotifications + offset);
        if (slot->active == 1) {
            slot->elapsed_ticks = (int32_t)((uint32_t)slot->elapsed_ticks + 1u);
            slot = (RaceNotification *)((uint8_t *)g_pRaceNotifications + offset);
            elapsed = slot->elapsed_ticks;
            if (slot->duration_ticks < elapsed) {
                slot->active = 0;
            }
        }
        offset += sizeof(RaceNotification);
    } while (offset < (int32_t)(RACE_MAX_NOTIFICATIONS * sizeof(RaceNotification)));
}

/*
 * @original Race_DrawNotifications (IGN_WIN.EXE @ 0x00441250, race.c)
 * @fidelity EXACT
 */
/* Preserve the native x87 flash comparison and live font state. */
__declspec(naked)
void Race_DrawNotifications(void)
{
    __asm {
        sub esp, 4
        push ebx
        push esi
        push edi
        xor esi, esi
        push ebp
        xor edi, edi

    draw_slot:
        mov ebx, dword ptr [g_pRaceNotifications]
        add ebx, esi
        cmp dword ptr [ebx], 1
        jne next_slot
        fild dword ptr [ebx + 0x70]
        mov ebp, dword ptr [ebx + 0x6c]
        lea ecx, [ebp*2]
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        call _CIfmod
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fcompp
        fnstsw ax
        test ah, 1
        jne next_slot
        mov ecx, dword ptr [ebx + 0x74]
        cmp ecx, -1
        jne short center_in_viewport
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        sar eax, 1
        jmp short draw_text

    center_in_viewport:
        lea eax, [ecx + ecx*8]
        lea eax, [ecx + eax*2]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [ecx + eax*4]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, ecx
        cdq
        sub eax, edx
        sar eax, 1
        add eax, ecx

    draw_text:
        mov ecx, dword ptr [g_raceHudFontLayoutIndex527F2C]
        add ebx, 4
        mov edx, dword ptr [g_SystemFonts + ecx*4]
        lea ebp, [edx + edx*4]
        lea ecx, [ebp + ebp*4]
        mov ebp, dword ptr [g_raceHudFontLayoutIndex527F2C]
        shl ecx, 6
        mov dword ptr [g_fonts + 0x4 + ecx], 1
        mov ecx, 5
        sub ecx, ebp
        lea ebp, [edi + 1]
        imul ecx, ebp
        shl ecx, 3
        mov ebp, dword ptr [g_pGamePlayers]
        add ecx, dword ptr [ebp + 0x38]
        push ecx
        push eax
        push edx
        push ebx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_raceHudFontLayoutIndex527F2C]
        mov eax, dword ptr [g_SystemFonts + ecx*4]
        lea edx, [eax + eax*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + 0x4 + eax], 0

    next_slot:
        add esi, 0x78
        inc edi
        cmp esi, 0x258
        jl draw_slot
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

/*
 * @original Race_RestorePalette (IGN_WIN.EXE @ 0x00441360, race.c)
 * @fidelity EXACT
 */
void Race_RestorePalette(void) {
    Gfx_SetPaletteNative(g_pTrackCOL + 8);
    /* Preserve the original EAX result and ordered live DWORD publications.
     * VC4.2 C temporaries reorder accesses or reuse EAX; see matching evidence. */
    __asm {
        mov ecx, dword ptr [g_pActiveTAB]
        mov edx, dword ptr [g_lisaDrawCommands]
        mov dword ptr [g_menuRasterContext + 12], ecx
        mov dword ptr [g_menuRasterContext + 0], edx
    }
}

#include "race_vehicle_camera.h"
/* @original Race_UpdateVehicleCamera (IGN_WIN.EXE @ 0x00442D70, race.c)
 * @fidelity EXACT
 */
/* The full C owner emitted 340 bytes with a different status/register
 * schedule. Preserve the native one-word frame and x87 tests; see
 * windows_race_update_vehicle_camera.md for this assembly exception. */
__declspec(naked)
void Race_UpdateVehicleCamera(int32_t progress)
{
    /* Retain the C owner's typed local declarations. In pinned VC4.2 their
     * removal changes later x87 schedules and private numeric names. These
     * unused declarations emit no storage or instructions in this naked body. */
    volatile uint8_t *racer, *camera;
    uint32_t offset;
    int32_t temporary;
    uint16_t status;
    __asm {
        sub esp, 4
        mov ecx, g_ActiveVehicleIndex
        mov eax, ecx
        shl ecx, 8
        push ebx
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, g_pGameRacerStates
        mov ebx, [eax + ecx*4 + 0x528]
        lea ecx, [eax + ecx*4]
        cmp ebx, 1
        jne camera_supplied_progress
        mov eax, [ecx + 0x604]
        test eax, eax
        jne camera_supplied_progress
        mov eax, g_NumRacers
        mov edx, [ecx + 0x3a0]
        sub eax, edx
        mov [esp + 4], eax
        fild dword ptr [esp + 4]
        fmul qword ptr g_raceCameraFinishDelay
        fadd qword ptr [ecx + 0x3a4]
        fcomp qword ptr g_raceTime553090
        fnstsw ax
        test ah, 1
        je camera_supplied_progress
        mov ecx, 100
        jmp camera_have_progress
    camera_supplied_progress:
        mov ecx, [esp + 12]
    camera_have_progress:
        mov edx, g_ActiveVehicleIndex
        cmp ecx, 50
        mov eax, edx
        jle camera_clear_transition
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, g_pVehicleCameraStates
        shl edx, 4
        mov dword ptr [edx + eax + 0xd4], 1
        jmp camera_timer
    camera_clear_transition:
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, g_pVehicleCameraStates
        shl edx, 4
        mov dword ptr [edx + eax + 0xd4], 0
    camera_timer:
        fld qword ptr g_RaceTimer_P2
        fcomp qword ptr g_raceCameraTimerSentinel
        fnstsw ax
        test ah, 0x41
        jne camera_test_progress
        mov edx, g_ActiveVehicleIndex
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, g_pVehicleCameraStates
        shl edx, 4
        mov dword ptr [edx + eax + 0xd4], 1
    camera_test_progress:
        cmp ecx, 80
        jle camera_done
        mov ecx, g_ActiveVehicleIndex
        mov eax, ecx
        shl ecx, 3
        sub ecx, eax
        lea ecx, [eax + ecx*4]
        mov eax, g_pVehicleCameraStates
        shl ecx, 4
        fld qword ptr [ecx + eax + 0x98]
        fcomp qword ptr g_raceCameraSpeedLimit
        fnstsw ax
        test ah, 0x41
        jne camera_done
        mov ecx, g_ActiveVehicleIndex
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, g_pGameRacerStates
        mov dword ptr [eax + ebx*4 + 0x2f8], 10
    camera_done:
        pop ebx
        add esp, 4
        ret
    }
}

/* @original Race_UpdateCameraSmoothing (IGN_WIN.EXE @ 0x00444C20, race.c)
 * @fidelity EXACT
 */
/* Retain the original local declarations for the complete owner context.
 * The native x87/register schedule and both fault-visible exits require the
 * documented assembly exception in windows_race_update_camera_smoothing.md. */
__declspec(naked)
void Race_UpdateCameraSmoothing(int32_t delta_time)
{
    volatile uint8_t *racer, *player, *camera;
    const volatile double *threshold, *scale;
    const volatile int32_t *integer_divisor;
    uint32_t offset, racer_offset, model;
    int32_t kind;
    uint16_t status;
    double divisor;
    RaceCameraValue delta, factor;

    __asm {
        sub esp, 0x18
        mov ecx, g_ActiveVehicleIndex
        mov eax, ecx
        shl ecx, 8
        push ebx
        push esi
        add ecx, eax
        fild dword ptr [esp + 0x24]
        push edi
        lea edx, [ecx + ecx*8]
        push ebp
        nop
        lea ecx, [eax + edx*2]
        mov eax, g_pGameRacerStates
        fstp qword ptr [esp + 0x10]
        fld qword ptr [eax + ecx*4 + 0xa8]
        fmul qword ptr g_raceSmoothingTimeScale
        lea ecx, [eax + ecx*4]
        mov dword ptr [esp + 0x20], 0x33333333
        fmul qword ptr [esp + 0x10]
        fmul qword ptr g_raceSmoothingResponse
        fsub qword ptr [ecx + 0xb0]
        fmul qword ptr g_raceSmoothingBlend
        fadd qword ptr [ecx + 0xb0]
        fstp qword ptr [ecx + 0xb0]
        mov ecx, g_ActiveVehicleIndex
        mov ebx, g_pGamePlayers
        mov dword ptr [esp + 0x24], 0x3fd33333
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov esi, [ebx + ecx*4]
        mov edx, [ebx + ecx*4 + 4]
        lea ecx, [ebx + ecx*4]
        cmp edx, 1
        fild dword ptr [g_carCameraDivisors4924D8 + esi*4]
        je smoothing_special_vehicle
        fstp qword ptr [esp + 0x18]
        mov edi, g_ActiveVehicleIndex
        mov eax, edi
        shl edi, 8
        add edi, eax
        lea ebx, [edi + edi*8]
        lea edi, [eax + ebx*2]
        mov eax, g_pGameRacerStates
        shl edi, 2
        fld qword ptr [eax + edi + 0x118]
        fabs
        fcomp qword ptr [g_carSpeedThresholds492418 + esi*8]
        lea ebx, [eax + edi + 0x118]
        fnstsw ax
        test ah, 1
        je smoothing_delta
        fld qword ptr [g_carSpeedThresholds492418 + esi*8]
        fsub qword ptr [ebx]
        fdiv qword ptr [g_carSpeedScales492478 + esi*8]
        jmp smoothing_factor
    smoothing_special_vehicle:
        fstp qword ptr [esp + 0x18]
        mov eax, g_ActiveVehicleIndex
        mov esi, eax
        shl eax, 8
        add eax, esi
        lea ebx, [eax + eax*8]
        mov eax, g_pGameRacerStates
        lea ebp, [esi + ebx*2]
        lea esi, [eax + ebp*4 + 0x118]
        lea edi, [ebp*4]
        fld qword ptr [esi]
        fabs
        fcomp qword ptr [g_carSpeedThresholds492418 + 88]
        fnstsw ax
        test ah, 1
        je smoothing_delta
        fld qword ptr [g_carSpeedThresholds492418 + 88]
        fsub qword ptr [esi]
        fdiv qword ptr [g_carSpeedScales492478 + 88]
    smoothing_factor:
        fadd qword ptr g_raceSmoothingBase
        fstp qword ptr [esp + 0x20]
    smoothing_delta:
        fld qword ptr g_raceSmoothingNumerator
        fld qword ptr [esp + 0x10]
        fmul qword ptr g_raceSmoothingTimeScale
        mov eax, g_pGameRacerStates
        fxch st(1)
        fdiv qword ptr [eax + edi + 0x148]
        fmulp st(1), st(0)
        fmul qword ptr [esp + 0x20]
        fcom qword ptr g_raceSmoothingZero
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x40
        je smoothing_camera_mode
        fld qword ptr [esp + 0x18]
        fmul qword ptr g_raceSmoothingHalf
        fstp qword ptr [esp + 0x18]
    smoothing_camera_mode:
        cmp edx, 1
        je smoothing_direct
        mov eax, [ecx + 8]
        test eax, eax
        jg smoothing_direct
        mov ecx, g_ActiveVehicleIndex
        mov eax, ecx
        fld qword ptr [esp + 0x10]
        shl ecx, 3
        sub ecx, eax
        lea ecx, [eax + ecx*4]
        mov eax, g_pVehicleCameraStates
        shl ecx, 4
        fsub qword ptr [ecx + eax + 0xac]
        lea eax, [ecx + eax + 0xac]
        fdiv qword ptr [esp + 0x18]
        pop ebp
        pop edi
        pop esi
        pop ebx
        fadd qword ptr [eax]
        fstp qword ptr [eax]
        add esp, 0x18
        ret
    smoothing_direct:
        mov edx, g_ActiveVehicleIndex
        mov ecx, g_pVehicleCameraStates
        mov eax, edx
        mov ebx, [esp + 0x10]
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, [esp + 0x14]
        shl edx, 4
        pop ebp
        pop edi
        pop esi
        mov [edx + ecx + 0xb0], eax
        mov [edx + ecx + 0xac], ebx
        pop ebx
        add esp, 0x18
        ret
    }
}

/*
 * @original Race_FadePalette (IGN_WIN.EXE @ 0x00445F20, race.c)
 * @fidelity EXACT
 */
/* Preserve the native palette copy, mask traversal, and x87 conversion order. */
__declspec(naked)
uint8_t *Race_FadePalette(const uint8_t *src_palette, int32_t target_r, int32_t target_g, int32_t target_b, double factor, const int32_t *mask)
{
    __asm {
        mov ecx, dword ptr [esp + 4]
        sub esp, 4
        xor eax, eax
        nop
        push ebx
        push esi
        push edi
        push ebp
    copy_palette:
        mov dl, byte ptr [eax + ecx]
        inc eax
        cmp eax, 0x300
        nop
        mov byte ptr [g_raceFadedPalette4CD8A8 + eax - 1], dl
        jl short copy_palette
        fld qword ptr [esp + 0x28]
        mov edi, offset g_raceFadedPalette4CD8A8
        mov ebp, dword ptr [esp + 0x30]
        mov esi, ebp
    test_mask:
        test ebp, ebp
        je short fade_without_mask
        mov eax, dword ptr [esi]
        test eax, eax
        jne advance_color
        mov bl, byte ptr [edi]
        mov ecx, dword ptr [esp + 0x1c]
        xor eax, eax
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        fmul st, st(1)
        call _ftol
        add al, bl
        mov ecx, dword ptr [esp + 0x20]
        mov byte ptr [edi], al
        xor eax, eax
        mov bl, byte ptr [edi + 1]
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        fmul st, st(1)
        call _ftol
        add al, bl
        mov ecx, dword ptr [esp + 0x24]
        mov byte ptr [edi + 1], al
        xor eax, eax
        mov bl, byte ptr [edi + 2]
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        jmp short fade_blue
    fade_without_mask:
        mov bl, byte ptr [edi]
        mov ecx, dword ptr [esp + 0x1c]
        xor eax, eax
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        fmul st, st(1)
        call _ftol
        add al, bl
        mov ecx, dword ptr [esp + 0x20]
        mov byte ptr [edi], al
        xor eax, eax
        mov bl, byte ptr [edi + 1]
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
        fmul st, st(1)
        call _ftol
        add al, bl
        mov ecx, dword ptr [esp + 0x24]
        mov byte ptr [edi + 1], al
        xor eax, eax
        mov bl, byte ptr [edi + 2]
        mov al, bl
        sub ecx, eax
        mov dword ptr [esp + 0x10], ecx
        fild dword ptr [esp + 0x10]
    fade_blue:
        fmul st, st(1)
        call _ftol
        add al, bl
        mov byte ptr [edi + 2], al
    advance_color:
        add edi, 3
        add esi, 4
        cmp edi, offset g_raceFadedPalette4CD8A8 + 0x300
        jb test_mask
        fstp st(0)
        mov eax, offset g_raceFadedPalette4CD8A8
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

/*
 * @original Race_UpdateLeader (IGN_WIN.EXE @ 0x00438050, race.c)
 * @fidelity EXACT
 */
/* Preserve both leader scans and the original debounce and reset paths. */
__declspec(naked)
int32_t Race_UpdateLeader(void)
{
    __asm {
        sub esp, 4
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        nop
        push ebx
        push esi
        push edi
        je mode_three
        mov eax, dword ptr [g_NumRacers]
        xor esi, esi
        inc eax
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, esi
        jle short selected_other
        mov edx, dword ptr [g_pGameRacerStates]
        mov edi, dword ptr [esp + 0xc]
        add edx, 0x39c
        xor ebx, ebx
    check_other_racer:
        mov ecx, dword ptr [edx + 0x18c]
        test ecx, ecx
        jne short next_other_racer
        mov ecx, dword ptr [edx]
        cmp ecx, eax
        jge short next_other_racer
        mov eax, ecx
        mov edi, esi
    next_other_racer:
        add edx, 0x484c
        inc esi
        cmp dword ptr [g_NumRacers], esi
        jg short check_other_racer
        jmp short compare_other_leader
    selected_other:
        mov edi, dword ptr [esp + 0xc]
    compare_other_leader:
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        cmp edi, ecx
        je short reset_other_timer
        mov ecx, dword ptr [g_leaderDebounceTimer4949A8]
        inc ecx
        mov dword ptr [g_leaderDebounceTimer4949A8], ecx
        cmp ecx, 0x14
        jle finished
        mov dword ptr [g_leaderVehicle4949A4], edi
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    reset_other_timer:
        mov dword ptr [g_leaderDebounceTimer4949A8], 0
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    mode_three:
        mov eax, 1
        xor esi, esi
        cmp dword ptr [g_NumRacers], esi
        jle short selected_mode_three
        mov edx, dword ptr [g_pGameRacerStates]
        mov edi, dword ptr [esp + 0xc]
        add edx, 0x39c
        xor ebx, ebx
    check_mode_three_racer:
        mov ecx, dword ptr [edx + 0x18c]
        test ecx, ecx
        jne short next_mode_three_racer
        mov ecx, dword ptr [edx]
        cmp ecx, eax
        jle short next_mode_three_racer
        mov eax, ecx
        mov edi, esi
    next_mode_three_racer:
        add edx, 0x484c
        inc esi
        cmp dword ptr [g_NumRacers], esi
        jg short check_mode_three_racer
        jmp short adjust_solo_leader
    selected_mode_three:
        mov edi, dword ptr [esp + 0xc]
    adjust_solo_leader:
        cmp eax, 1
        jne short compare_mode_three_leader
        mov eax, dword ptr [g_NumRacers]
        inc eax
    compare_mode_three_leader:
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        cmp edi, ecx
        je short reset_mode_three_timer
        mov ecx, dword ptr [g_leaderDebounceTimer4949A8]
        inc ecx
        mov dword ptr [g_leaderDebounceTimer4949A8], ecx
        cmp ecx, 0x14
        jle short finished
        mov dword ptr [g_leaderVehicle4949A4], edi
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    reset_mode_three_timer:
        mov dword ptr [g_leaderDebounceTimer4949A8], 0
    finished:
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

#pragma data_seg(".RTEXT$U3")
volatile int32_t g_raceFallbackOrder[8] = {0, 1, 2, 3, 4, 5, 6, 7}; /* VA 0x004972B0 */
#pragma data_seg()

/*
 * @original Race_RecalculateStandings (IGN_WIN.EXE @ 0x00440C90, unknown original source)
 * @fidelity EXACT
 */
void Race_RecalculateStandings(void) {
    int32_t progress_scores[9];
    int32_t racer_indices[9];
    double race_times[9];
    int32_t count;
    int32_t racer_index;
    int32_t racer_number;
    int32_t pass;
    int32_t item;
    int32_t node_progress;
    int32_t quarter_threshold;
    int32_t lap_progress;
    int32_t score;
    int32_t position;
    int32_t trigger_index;
    int32_t swap_index;
    int32_t *track_record;
    RaceStandingFields *racer;
    RaceStandingFields *other_racer;

    g_raceOrderingResetState5530E0 = 0;
    count = g_NumRacers;
    quarter_threshold = (int32_t)((uint32_t)g_TrackSplineCount +
        (g_TrackSplineCount < 0 ? 3U : 0U));
    quarter_threshold >>= 2;

    for (racer_index = 0; racer_index < count; racer_index++) {
        racer = (RaceStandingFields *)(g_pGameRacerStates + racer_index * 0x484C);
        if (racer->has_quit_or_finished == 0) {
            node_progress = racer->current_road_node_index;
            if (node_progress < 0) {
                node_progress = (int32_t)(0U - (uint32_t)node_progress);
            }
            lap_progress = (int32_t)(((uint32_t)g_TrackSplineCount + 10U) *
                (uint32_t)racer->completed_laps);
            if (node_progress >= quarter_threshold &&
                racer->quarter_node_progress_gate == 0) {
                score = (int32_t)((uint32_t)lap_progress * 30U +
                    (uint32_t)racer->race_progress_adjustment);
            } else {
                score = (int32_t)(((uint32_t)lap_progress +
                    (uint32_t)node_progress) * 30U +
                    (uint32_t)racer->race_progress_adjustment);
            }
        } else {
            lap_progress = (int32_t)(((uint32_t)g_TrackSplineCount + 10U) *
                (uint32_t)racer->completed_laps);
            if (g_gameMode527F6C == 3) {
                score = (int32_t)(((uint32_t)lap_progress +
                    (uint32_t)racer->finish_order_group * (uint32_t)-10) *
                    30U + (uint32_t)racer->race_progress_adjustment);
            } else {
                score = (int32_t)(((uint32_t)lap_progress +
                    (uint32_t)(count - racer->finish_order_group) * 10U) *
                    30U + (uint32_t)racer->race_progress_adjustment);
                if (!(g_raceOrderingElapsedTime5285D8 >= 250.0)) {
                    score = (int32_t)((uint32_t)score - 11U);
                }
            }
        }
        progress_scores[racer_index] = score;
        racer_indices[racer_index] = racer_index;
    }

    for (pass = count - 1; pass >= 1; pass--) {
        for (item = 0; item < pass; item++) {
            if (progress_scores[item] < progress_scores[item + 1]) {
                score = progress_scores[item];
                progress_scores[item] = progress_scores[item + 1];
                progress_scores[item + 1] = score;
                racer_index = racer_indices[item];
                racer_indices[item] = racer_indices[item + 1];
                racer_indices[item + 1] = racer_index;
            }
        }
    }

    for (position = 0; position < count; position++) {
        racer = (RaceStandingFields *)(g_pGameRacerStates +
            racer_indices[position] * 0x484C);
        racer->current_standing_rank = position + 1;
    }

    for (racer_index = 0; racer_index < count; racer_index++) {
        racer = (RaceStandingFields *)(g_pGameRacerStates + racer_index * 0x484C);
        if (racer->has_quit_or_finished == 1) {
            for (racer_number = racer_index + 1; racer_number < count; racer_number++) {
                other_racer = (RaceStandingFields *)(g_pGameRacerStates +
                    racer_number * 0x484C);
                if (other_racer->has_quit_or_finished == 1 &&
                    racer->finish_order_group == other_racer->finish_order_group) {
                    for (item = 0; item < count; item++) {
                        other_racer = (RaceStandingFields *)(g_pGameRacerStates +
                            item * 0x484C);
                        race_times[item + 1] = *(double *)((uint8_t *)other_racer + 0x3A4);
                        racer_indices[item + 1] = item;
                    }
                    for (pass = count - 1; pass >= 0; pass--) {
                        for (item = 1; item <= pass; item++) {
                            if (race_times[item + 1] < race_times[item]) {
                                double time = race_times[item];
                                race_times[item] = race_times[item + 1];
                                race_times[item + 1] = time;
                                swap_index = racer_indices[item];
                                racer_indices[item] = racer_indices[item + 1];
                                racer_indices[item + 1] = swap_index;
                            }
                        }
                    }
                    for (position = 1; position <= count; position++) {
                        other_racer = (RaceStandingFields *)(g_pGameRacerStates +
                            racer_indices[position] * 0x484C);
                        other_racer->finish_order_group = position;
                    }
                }
            }
        }
    }

    if (!(g_raceOrderingElapsedTime5285D8 >= 250.0) &&
        ((RaceStandingFields *)g_pGameRacerStates)->has_quit_or_finished == 0) {
        for (racer_index = 0; racer_index < count; racer_index++) {
            racer = (RaceStandingFields *)(g_pGameRacerStates + racer_index * 0x484C);
            racer->current_standing_rank = (int32_t)((uint32_t)g_raceFallbackOrder[racer_index] + 1u);
        }
    }

    racer = (RaceStandingFields *)g_pGameRacerStates;
    if (g_raceOrderingModeFlag553068 == 1 && racer->has_quit_or_finished == 0) {
        track_record = (int32_t *)(g_pRaceOrderingTrackRecords563D7C +
            g_raceOrderingTrackIndex552F54 * 0x0E + 0x0C);
        trigger_index = *(int16_t *)track_record;
        if (progress_scores[0] < trigger_index) {
            racer->current_standing_rank = 2;
            g_raceOrderingResult6035E0 = 1;
            return;
        }
        racer->current_standing_rank = 1;
        g_raceOrderingResult6035E0 = 2;
    }
}

/*
 * @original Race_MirrorViewportH (IGN_WIN.EXE @ 0x00438180, race.c)
 * @fidelity EXACT
 */
__declspec(naked)
void Race_MirrorViewportH(int32_t player_index)
{
    /* The first write can change the live right bound. Read it again before
     * the second write, then reload both bounds for the signed half width. */
    enum { LEFT = 0x2c, TOP = 0x30, RIGHT = 0x34, BOTTOM = 0x38 };
    __asm {
        mov eax, [esp + 4]
        push ebx
        push esi
        mov ecx, g_pGamePlayers
        push edi
        lea esi, [eax + eax*8]
        push ebp
        lea esi, [eax + esi*2]
        mov ebx, [ecx + esi*4 + TOP]
        mov edx, [ecx + esi*4 + BOTTOM]
        lea esi, [ecx + esi*4]
        cmp edx, ebx
        jle finished
        mov ecx, g_gameWidth553000
        imul ecx, ebx
    next_row:
        xor edi, edi
        mov eax, [esi + RIGHT]
        sub eax, [esi + LEFT]
        cdq
        sub eax, edx
        sar eax, 1
        test eax, eax
        jle row_done
    swap_pair:
        mov eax, [esi + LEFT]
        mov edx, [esi + RIGHT]
        add eax, edi
        sub edx, edi
        lea ebp, g_gameSurfaceBuffer563DB0[eax + ecx]
        mov dl, g_gameSurfaceBuffer563DB0[edx + ecx - 1]
        xor eax, eax
        mov al, [ebp]
        mov [ebp], dl
        mov edx, [esi + RIGHT]
        sub edx, edi
        inc edi
        mov g_gameSurfaceBuffer563DB0[edx + ecx - 1], al
        mov eax, [esi + RIGHT]
        sub eax, [esi + LEFT]
        cdq
        sub eax, edx
        sar eax, 1
        cmp eax, edi
        jg swap_pair
    row_done:
        mov eax, g_gameWidth553000
        inc ebx
        add ecx, eax
        mov edx, [esi + BOTTOM]
        cmp edx, ebx
        jg next_row
    finished:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

const double g_raceWaveCoefficients[5] = {-100.0, 300.0, 2.0, 0.5, 0.75};

/*
 * @original Race_DrawTransitionWave (IGN_WIN.EXE @ 0x00438210, race.c)
 * @fidelity EXACT
 */
/* Retain the native x87 and scanline cursor schedule. */
__declspec(naked)
void Race_DrawTransitionWave(int32_t progress) {
    __asm {
        sub esp, 0x1c
        mov ecx, 0x140
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        idiv ecx
        mov dword ptr [esp + 0xc], eax
        push ebx
        push esi
        push edi
        push ebp
        fild dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x30]
        shl eax, 2
        mov dword ptr [esp + 0x1c], eax
        fild dword ptr [esp + 0x1c]
        fmul st(0), st(1)
        call _ftol
        fld qword ptr [g_raceWaveCoefficients]
        fmul st(0), st(1)
        mov ebp, eax
        call _ftol
        fmul qword ptr [g_raceWaveCoefficients + 8]
        mov dword ptr [esp + 0x14], eax
        mov edi, eax
        fild dword ptr [esp + 0x14]
        fxch st(1)
        fstp qword ptr [esp + 0x1c]
        fcomp qword ptr [esp + 0x1c]
        fnstsw ax
        test ah, 1
        je return_wave
        mov esi, dword ptr [g_gameWidth553000]
        mov eax, dword ptr [g_gameHeight563C10]
        cdq
        imul esi, edi
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x18], eax
        sub eax, ebp
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x24], eax
        add eax, 4
        mov dword ptr [esp + 0x28], eax

    check_wave_bounds:
        /* Keep the original integer edges around the x87 calculation. */
        mov eax, dword ptr [esp + 0x14]
        cmp eax, edi
        jge short clear_displacement
        mov eax, dword ptr [esp + 0x18]
        add eax, ebp
        cmp eax, edi
        jle short clear_displacement
        fld qword ptr [g_raceWaveCoefficients + 0x10]
        mov eax, ebp
        mov ecx, dword ptr [esp + 0x18]
        sub eax, ecx
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        add eax, edi
        mov dword ptr [esp + 0x10], eax
        fmul st(1), st(0)
        fild dword ptr [esp + 0x10]
        fdivrp st(2), st(0)
        fxch st(1)
        fsub qword ptr [g_raceWaveCoefficients + 0x18]
        fmul qword ptr [g_raceWaveCoefficients + 0x10]
        call _CIasin
        fild dword ptr [g_gameHeight563C10]
        fild dword ptr [g_gameWidth553000]
        fxch st(2)
        fcos
        fdivrp st(1), st(0)
        fmulp st(1), st(0)
        fmulp st(1), st(0)
        fmul qword ptr [g_raceWaveCoefficients + 0x20]
        call _ftol
        jmp short clamp_displacement
    clear_displacement:
        xor eax, eax
    clamp_displacement:
        test eax, eax
        jge short check_scanline
        xor eax, eax
    check_scanline:
        mov ecx, dword ptr [esp + 0x28]
        cmp eax, ecx
        jg short next_scanline
        test edi, edi
        jl short next_scanline
        mov ecx, dword ptr [g_gameHeight563C10]
        cmp ecx, edi
        jle short next_scanline
        xor edx, edx
        mov ecx, dword ptr [g_gameWidth553000]
        cmp ecx, edx
        jle short next_scanline
        lea ebx, [eax + eax*4]
        mov ecx, dword ptr [g_gameViewGradientTable]
        mov eax, dword ptr [esp + 0x24]
        lea ebx, [ebx + ebx*4]
        shl ebx, 5
        sub ebx, eax
        add ebx, ecx

    blend_pixel:
        /* Advance the column before writing through the buffer-minus-one addend. */
        xor eax, eax
        xor ecx, ecx
        mov al, byte ptr [ebx + edx + 0x190]
        mov cl, byte ptr [g_gameSurfaceBuffer563DB0 + esi + edx]
        shl eax, 8
        inc edx
        add eax, ecx
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        mov al, byte ptr [eax + ecx]
        mov byte ptr [g_gameSurfaceBuffer563DB0 - 1 + esi + edx], al
        mov eax, dword ptr [g_gameWidth553000]
        cmp eax, edx
        jg short blend_pixel

    next_scanline:
        /* Reload the physical width before advancing the row offset. */
        mov eax, dword ptr [g_gameWidth553000]
        inc edi
        add esi, eax
        mov dword ptr [esp + 0x10], edi
        fild dword ptr [esp + 0x10]
        fcomp qword ptr [esp + 0x1c]
        fnstsw ax
        test ah, 1
        jne check_wave_bounds
    return_wave:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x1c
        ret
    }
}

/*
 * @original Race_ShadeBlit (IGN_WIN.EXE @ 0x00446240, race.c)
 * @fidelity EXACT
 */
__declspec(naked)
void Race_ShadeBlit(
    const uint8_t *pSrc,
    int32_t srcLeft,
    int32_t srcTop,
    int32_t srcRight,
    int32_t srcBottom,
    uint8_t *pDest,
    int32_t destX,
    int32_t destY,
    const uint8_t *pShadeTable,
    int32_t srcStride,
    int32_t destStride
)
{
    /* ESP at the scan loop includes the row counter and four saved registers. */
    enum {
        ROWS = 16, SAVED = 20,
        SOURCE = SAVED + 4,
        LEFT = SAVED + 8,
        TOP = SAVED + 12,
        RIGHT = SAVED + 16,
        BOTTOM = SAVED + 20,
        DESTINATION = SAVED + 24,
        DEST_X = SAVED + 28,
        DEST_Y = SAVED + 32,
        SHADE = SAVED + 36,
        SOURCE_STRIDE = SAVED + 40,
        DEST_STRIDE = SAVED + 44
    };
    __asm {
        mov edx, [esp + TOP - SAVED]
        mov eax, [esp + BOTTOM - SAVED]
        sub esp, 4
        cmp eax, edx
        push ebx
        push esi
        push edi
        push ebp
        jle finished
        mov ecx, edx
        mov esi, [esp + DEST_STRIDE]
        mov ebx, [esp + LEFT]
        mov eax, [esp + DEST_X]
        imul ecx, [esp + SOURCE_STRIDE]
        imul esi, [esp + DEST_Y]
        add ecx, [esp + SOURCE]
        sub esi, ebx
        add esi, eax
        mov ebp, [esp + RIGHT]
        mov eax, [esp + DESTINATION]
        mov edi, [esp + SHADE]
        add eax, esi
        mov esi, [esp + BOTTOM]
        sub esi, edx
        mov [esp + ROWS], esi
    next_row:
        mov esi, [esp + LEFT]
        cmp ebp, esi
        jle advance
    shade_pixel:
        xor edx, edx
        xor ebx, ebx
        mov dl, [ecx + esi]
        mov bl, [eax + esi]
        shl edx, 8
        inc esi
        add edx, ebx
        cmp ebp, esi
        mov dl, [edx + edi]
        mov [eax + esi - 1], dl
        jg shade_pixel
    advance:
        mov edx, [esp + SOURCE_STRIDE]
        mov ebx, [esp + DEST_STRIDE]
        add ecx, edx
        add eax, ebx
        dec dword ptr [esp + ROWS]
        jne next_row
    finished:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

extern char g_hudPositionFormat[3];


/*
 * @original Race_DrawPauseMenu (IGN_WIN.EXE @ 0x004383B0, race.c)
 * @fidelity EXACT
 */
/* Keep one mode snapshot, but reload the live language at each string use.
 * These are authenticated read lifetimes, not a complete byte-match claim.
 * See windows_race_pause_snapshots_matching.md. */
void Race_DrawPauseMenu(void) {
    uint8_t *temp_surface;
    int32_t multiplayer_mode;
    int32_t restart_sel_font;
    int32_t restart_unsel_font;
    int32_t continue_w;
    int32_t restart_w;
    int32_t quit_w;
    int32_t cd_track_label_w;
    int32_t cd_val_w;
    const char *cd_val_str;
    char buf[16];
    int32_t font_id;
    int32_t cd_text_x;
    int32_t i;
    Point2D pos;

    temp_surface = g_pGameSurfaceBuffer563D40 + 0x25800;

    Gfx_ConfigureDispatch(temp_surface, 320, 320, 480, 8);
    g_spriteRenderLookup = g_pGameColorLookup;
    memset(temp_surface, 0, 32000);

    multiplayer_mode = g_MultiplayerMode;
    if ((multiplayer_mode == 2 || multiplayer_mode == 3) &&
        g_TimeTrialActive != 1 &&
        g_IsAttractDemoMode != 1 &&
        g_ChampionshipCredits > 0 &&
        g_PlayerCarChoice <= 5)
    {
        restart_sel_font = 1;
        restart_unsel_font = 0;
    } else {
        restart_sel_font = 4;
        restart_unsel_font = 4;
    }


    continue_w = Font_GetTextWidth(g_pauseMenuStrings[g_gameLanguageId][0], g_FontId_Medium);
    Menu_AddBackgroundNode(0x39, 0, continue_w, 0, 0);

    restart_w = Font_GetTextWidth(g_pauseMenuStrings[g_gameLanguageId][1], g_FontId_Medium);
    Menu_AddBackgroundNode(0x39, 1, restart_w, 0, 0);

    quit_w = Font_GetTextWidth(g_pauseMenuStrings[g_gameLanguageId][2], g_FontId_Medium);
    Menu_AddBackgroundNode(0x39, 2, quit_w, 0, 0);

    cd_track_label_w = Font_GetTextWidth(g_pauseMenuStrings[g_gameLanguageId][3], g_FontId_Medium);
    Menu_AddBackgroundNode(0x39, 3, cd_track_label_w, 0, 0);

    Menu_DrawBackground(temp_surface, 320);
    Menu_ClearBackgroundNodes();

    if (g_AudioCdTrackMode == 0) {
        cd_val_str = g_pauseMenuStrings[g_gameLanguageId][5];
    } else if (g_AudioCdTrackMode == -1) {
        cd_val_str = g_pauseMenuStrings[g_gameLanguageId][6];
    } else {
        cd_val_str = "00";
    }

    cd_val_w = Font_GetTextWidth(cd_val_str, g_SystemFonts[3]);
    Menu_AddBackgroundNode(cd_track_label_w + 87, 3, cd_val_w, 0, 1);
    Menu_DrawBackground(temp_surface, 320);
    Menu_ClearBackgroundNodes();

    /* Option 0: Continue */
    font_id = (g_pauseMenuSelection == 0) ? g_SystemFonts[1] : g_SystemFonts[0];
    Font_DrawText(g_pauseMenuStrings[g_gameLanguageId][0], font_id, 70, 12);

    /* Option 1: Restart */
    font_id = (g_pauseMenuSelection == 1) ? g_SystemFonts[restart_sel_font] : g_SystemFonts[restart_unsel_font];
    Font_DrawText(g_pauseMenuStrings[g_gameLanguageId][1], font_id, 70, 31);

    /* Option 2: Quit */
    font_id = (g_pauseMenuSelection == 2) ? g_SystemFonts[1] : g_SystemFonts[0];
    Font_DrawText(g_pauseMenuStrings[g_gameLanguageId][2], font_id, 70, 50);

    /* Option 3: CD Track */
    font_id = (g_pauseMenuSelection == 3) ? g_SystemFonts[1] : g_SystemFonts[0];
    Font_DrawText(g_pauseMenuStrings[g_gameLanguageId][3], font_id, 70, 69);

    /* CD Track Value text */
    if (g_AudioCdTrackMode == 0) {
        sprintf(buf, g_logStringFormat, g_pauseMenuStrings[g_gameLanguageId][5]);
    } else if (g_AudioCdTrackMode == -1) {
        sprintf(buf, g_logStringFormat, g_pauseMenuStrings[g_gameLanguageId][6]);
    } else {
        sprintf(buf, g_hudPositionFormat, g_CurrentCdTrackNumber);
    }

    g_fonts[g_SystemFonts[3]].alignment = 1;
    cd_text_x = (cd_val_w / 2) + cd_track_label_w + 100;
    Font_DrawText(buf, g_SystemFonts[3], cd_text_x, 69);
    g_fonts[g_SystemFonts[3]].alignment = 0;

    /* Championship credits */
    if (g_gameMode527F6C == 0) {
        int32_t restart_text_w;
        restart_text_w = Font_GetTextWidth(g_pauseMenuStrings[g_gameLanguageId][1], g_FontId_Medium);
        if (g_ChampionshipCredits > 0) {
            int32_t credit_x;
            credit_x = (restart_text_w + 103) << 8;
            for (i = 0; i < g_ChampionshipCredits; i++) {
                pos.x = credit_x;
                pos.y = 0x1B00;
                credit_x += 0x1A00;
                Gfx_DrawDispatch(g_pCreditIconSprite, &pos, NULL);
            }
        }
    }

    Race_ShadeBlit(
        temp_surface,
        0, 0,
        320, 100,
        g_gameSurfaceBuffer563DB0,
        (g_gameWidth553000 / 2) - 160,
        (g_gameHeight563C10 / 2) - 50,
        g_pShadeTable5DFE64,
        320,
        g_gameWidth553000
    );

    Gfx_ConfigureDispatch(
        g_gameSurfaceBuffer563DB0,
        g_gameWidth553000,
        g_gameWidth553000,
        g_gameHeight563C10,
        8
    );

    g_spriteRenderLookup = g_pShadeTable5DFE64;
}


volatile int32_t g_raceViewportMode4949C4 = 0; /* VA 0x004949C4 */

/*
 * @original Race_PresentScreen (IGN_WIN.EXE @ 0x00446410, race.c)
 * @fidelity EXACT
 */
/* Complete C trials duplicate/reorder live dimension reads or retain a
 * different register schedule. Preserve the original single width read and
 * actual copy/present arms;see windows_frame_presentation_schedule.md. */
__declspec(naked)
void Race_PresentScreen(void)
{
    __asm {
        mov eax, dword ptr [g_raceViewportMode4949C4]
        push 0
        push 0
        cmp eax, 1
        jne short race_present_type1
        push offset g_nativePrimarySurface
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        push eax
        push 0
        push 0
        push eax
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_SurfaceCopyPixelsDispatch
        add esp, 36
        ret
race_present_type1:
        push offset g_nativeType1Surfaces
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        push eax
        push 0
        push 0
        push eax
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_SurfaceCopyPixelsDispatch
        add esp, 36
        push offset g_nativeType1Surfaces
        call Gfx_PresentSurfaceNative
        add esp, 4
        ret
    }
}

/*
 * @original Race_PresentScreenThunk (IGN_WIN.EXE @ 0x0043E6C0, race.c)
 * @fidelity EXACT
 */
void Race_PresentScreenThunk(void)
{
    Race_PresentScreen();
}

/*
 * @original Race_SceneReset (IGN_WIN.EXE @ 0x0043E6D0, original source unknown)
 * @fidelity EXACT
 */
void Race_SceneReset(void)
{
    uint32_t storage_address = (uint32_t)(uintptr_t)g_lisaRasterPacketStorage;

    /* Original publications reload the live pointer cells between stores. */
    ((volatile uint32_t *)g_lisaDrawCommands)[0] = storage_address;
    ((volatile uint32_t *)g_lisaDrawCommands)[1] = 0;
    ((volatile LisaRasterClearCommand *)g_lisaRasterPacketStorage)->opcode = 0;
    ((volatile LisaRasterClearCommand *)g_lisaRasterPacketStorage)->color_index_word = 0;
    ((volatile LisaRasterClearCommand *)g_lisaRasterPacketStorage)->shading_word = 0;

    (void)Race_ExecuteRasterCommands(&g_menuRasterContext);
}

#include "race_asset_paths.h"

/* Writable texture-name slots at VA 0x00497230, followed by GENERAL at 0x00497290. */
#pragma data_seg(".RTEXT$U2")
char g_raceLightTextureName[16] = "LIGHT";
char g_raceSmokeTextureName[16] = "SMOKE";
char g_raceDarkSmokeTextureName[16] = "DARKSMOK";
char g_raceBoomTextureName[16] = "BOOM";
char g_raceExhaustTextureName[16] = "EXSMOKE";
char g_raceDivSpriteTextureName[16] = "DIVSPR";
char g_raceGeneralAssetDirectory[32] = "GENERAL\\";
#pragma data_seg()

#pragma data_seg(".RTEXT$9")
ScreenScaleFactor g_viewportScreenScaleTable[4] = {
    {1.0, 1.0},
    {0.8, 1.0},
    {0.6, 1.0},
    {0.5, 0.83}
}; /* VA 0x004949F0 */

char g_raceAssetDirectories[2][32] = { "CARS\\", "FONTS\\" };
char g_raceCarDirectories494A70[11][9] = {
    "COOPER",
    "PORSCHE",
    "JEEP",
    "COP",
    "MUSTANG",
    "SCHOOL",
    "VAN",
    "VW",
    "TRUCK",
    "DODGE",
    "NASCAR",
};
#include "menu_spline_dump_text.h"
char *g_testSplineFilenamePtr = g_menuSplineDumpText.test_filename;
extern struct MenuSettingsText g_menuSettingsText;
/* The settings filename is the first member of the menu-owned record. */
char * volatile g_raceSettingsFilename494AD8 = (char *)&g_menuSettingsText; /* VA00494AD8 */
#pragma data_seg()


extern volatile int32_t g_SplitScreenMode; /* VA 0x00552F58 */
extern volatile int32_t g_CameraViewportWidth; /* VA 0x005285C4 */
extern volatile int32_t g_CameraViewportHeight; /* VA 0x00552F50 */
extern volatile int32_t g_raceProjectionWidth552D80; /* VA 0x00552D80 */
extern volatile int32_t g_raceProjectionHeight552F5C; /* VA 0x00552F5C */
/* One original initialized-data span; the workflow checks source-built offsets. */
int32_t g_sceneFlareMeshPrefix[12] = {1,1,0,0,0,7,0,0,0,16384,16384,0}; /* VA00498448 */
volatile int32_t g_raceProjectionScaleX498478 = 6553500; /* VA00498478 */
volatile int32_t g_raceProjectionScaleY49847C = 6553500; /* VA0049847C */
int32_t g_racePathIntervals498480[7] = {6,20,2,4,12,9,12}; /* VA00498480 */
extern uint8_t * volatile g_pVehicleConfigs; /* VA 0x005DAFF4 */

/*
 * @original Race_InitGraphicsScene (IGN_WIN.EXE @ 0x0043E2A0, race.c)
 * @fidelity EXACT
 */
void Race_InitGraphicsScene(void)
{
    int32_t i;
    int32_t width;
    int32_t height;
    int32_t screen_size;
    int32_t cam_w;
    int32_t half_w;
    int32_t half_vw;
    int32_t half_h;
    int32_t half_vh;
    int32_t three_quarters_w;
    int32_t quarter_w;
    uint8_t *player;
    uint8_t *configs;

    screen_size = g_ScreenSizeSetting;
    if (g_IsSplitScreen && g_SplitScreenMode != 1) {
        g_CameraViewportWidth = (int32_t)(g_gameWidth553000 * g_viewportScreenScaleTable[screen_size].x * 0.5);
    } else {
        g_CameraViewportWidth = (int32_t)(g_gameWidth553000 * g_viewportScreenScaleTable[screen_size].x);
    }

    g_CameraViewportHeight = (int32_t)(g_gameHeight563C10 * g_viewportScreenScaleTable[screen_size].y);
    g_raceProjectionWidth552D80 = (int32_t)(g_gameWidth553000 * 204.796875);
    g_raceProjectionHeight552F5C = (int32_t)(g_gameHeight563C10 * 327.675);

    if (g_IsSplitScreen && g_SplitScreenMode != 1) {
        for (i = 0; i < g_NumRacers; i++) {
            three_quarters_w = (g_gameWidth553000 / 4) * 3;
            half_vw = g_CameraViewportWidth / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x2C) = three_quarters_w - half_vw + 1;
            half_h = g_gameHeight563C10 / 2;
            half_vh = g_CameraViewportHeight / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x30) = half_h - half_vh;
            three_quarters_w = (g_gameWidth553000 / 4) * 3;
            half_vw = g_CameraViewportWidth / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x34) = three_quarters_w + half_vw;
            half_vh = g_CameraViewportHeight / 2;
            half_h = g_gameHeight563C10 / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x38) = half_vh + half_h;

            configs = g_pVehicleConfigs;
            *(int32_t *)(configs + i * 200 + 0x58) = *(int32_t *)(configs + 0x58);
            configs = g_pVehicleConfigs;
            *(int32_t *)(configs + i * 200 + 0x5C) = *(int32_t *)(configs + 0x5C);
            configs = g_pVehicleConfigs;
            *(int32_t *)(configs + i * 200 + 0x64) = *(int32_t *)(configs + 0x64);
            *(int32_t *)(configs + i * 200 + 0x60) = *(int32_t *)(configs + 0x60);
        }

        quarter_w = g_gameWidth553000 / 4;
        half_vw = g_CameraViewportWidth / 2;
        player = g_pGamePlayers + 0x4C;
        *(int32_t *)(player + 0x2C) = quarter_w - half_vw;
        half_h = g_gameHeight563C10 / 2;
        half_vh = g_CameraViewportHeight / 2;
        player = g_pGamePlayers + 0x4C;
        *(int32_t *)(player + 0x30) = half_h - half_vh;
        half_vw = g_CameraViewportWidth / 2;
        quarter_w = g_gameWidth553000 / 4;
        player = g_pGamePlayers + 0x4C;
        *(int32_t *)(player + 0x34) = half_vw + quarter_w - 1;
        half_vh = g_CameraViewportHeight / 2;
        half_h = g_gameHeight563C10 / 2;
        player = g_pGamePlayers + 0x4C;
        *(int32_t *)(player + 0x38) = half_vh + half_h;
    } else {
        for (i = 0; i < g_NumRacers; i++) {
            half_w = g_gameWidth553000 / 2;
            half_vw = g_CameraViewportWidth / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x2C) = half_w - half_vw;
            half_h = g_gameHeight563C10 / 2;
            half_vh = g_CameraViewportHeight / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x30) = half_h - half_vh;
            half_vw = g_CameraViewportWidth / 2;
            half_w = g_gameWidth553000 / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x34) = half_vw + half_w;
            half_vh = g_CameraViewportHeight / 2;
            half_h = g_gameHeight563C10 / 2;
            player = g_pGamePlayers + i * 0x4C;
            *(int32_t *)(player + 0x38) = half_vh + half_h;
        }
    }

    if (g_IsSplitScreen && g_SplitScreenMode != 1) {
        height = g_gameHeight563C10;
        cam_w = g_gameWidth553000 / 2;
        Lisa_SetCameraViewport(cam_w, height);
    } else {
        height = g_gameHeight563C10;
        cam_w = g_gameWidth553000;
        Lisa_SetCameraViewport(cam_w, height);
    }

    width = g_gameWidth553000;
    g_menuRenderPacket498740 = 0;
    g_menuRenderPacket498744 = 0;
    g_menuRenderPacket498748 = width - 1;
    g_menuRenderPacket49874c = g_gameHeight563C10 - 1;

    if (Lisa_InitRasterizerBridge(g_gameWidth553000, g_gameHeight563C10, 0) < 0) {
        Log_Printf("Error while initializing lisaGM\n");
        exit(1);
    }

    g_menuRenderPacket498730 = (int32_t)(uintptr_t)g_lisaDrawCommands;
    g_menuRenderPacket49873c = g_pActiveTAB;
    g_menuRenderPacket498734 = g_gameSurfaceBuffer563DB0;
    g_menuRenderPacket498738 = g_gameSurfaceBuffer563DB0;

    Race_SceneReset();

    if (Lisa_InitRasterizerBridge(g_gameWidth553000, g_gameHeight563C10, 0) < 0) {
        Log_Printf("Error while initializing lisaGM\n");
        exit(1);
    }

    g_raceProjectionScaleX498478 = g_raceProjectionWidth552D80 * 500;
    g_raceProjectionScaleY49847C = g_raceProjectionHeight552F5C * 500;
}

extern volatile int32_t g_WeatherActive[2]; /* VA 0x00552F30 */
extern volatile int32_t g_WeatherViewportCount; /* VA 0x0054F98C */
extern volatile int32_t g_WeatherType; /* VA 0x00553774 */
extern int32_t * volatile g_pRainMesh_P2; /* VA 0x00563C34 */

/*
 * @original Race_ConfigureScreenResolution (IGN_WIN.EXE @ 0x0043DEA0, race.c)
 * @fidelity EXACT
 */
/* Original records are four-byte packed; untouched spans remain opaque. */
#pragma pack(push, 1)
typedef union RaceConfigDouble {
    double value;
    struct { uint32_t low, high; } words;
} RaceConfigDouble;
typedef struct RaceVehicleConfig {
    double position_y;                    /* +0x00 */
    RaceConfigDouble heading;             /* +0x08 */
    uint8_t unclassified10[0x28];
    RaceConfigDouble reset38;             /* +0x38 */
    RaceConfigDouble distance40;          /* +0x40 */
    RaceConfigDouble distance48;          /* +0x48 */
    int32_t distance50;                   /* +0x50 */
    int32_t distance54;                   /* +0x54 */
    int32_t distance58;                   /* +0x58 */
    int32_t distance5c;                   /* +0x5c */
    RaceConfigDouble value60;             /* +0x60 */
    uint8_t unclassified68[0x10];
    double camera_x;                      /* +0x78 */
    RaceConfigDouble camera_y;            /* +0x80 */
    double camera_z;                      /* +0x88 */
    uint8_t unclassified90[0x18];
    RaceConfigDouble heading_copy;        /* +0xa8 */
    RaceConfigDouble angle_copy;          /* +0xb0 */
    uint8_t unclassifiedb8[8];
    RaceConfigDouble resetc0;             /* +0xc0 */
} RaceVehicleConfig;
typedef struct RaceConfigRacerView {
    double position_x;                    /* +0x00 */
    RaceConfigDouble position_y;          /* +0x08 */
    double position_z;                    /* +0x10 */
    uint8_t unclassified18[0xe0];
    RaceConfigDouble heading;             /* +0xf8 */
    uint8_t unclassified100[0x10];
    RaceConfigDouble angle;               /* +0x110 */
} RaceConfigRacerView;
#pragma pack(pop)
typedef char RaceVehicleConfig200[(sizeof(RaceVehicleConfig) == 200) ? 1 : -1];
typedef char RaceConfigRacerHeading[(offsetof(RaceConfigRacerView, heading) == 0xf8) ? 1 : -1];
typedef char RaceConfigRacerAngle[(offsetof(RaceConfigRacerView, angle) == 0x110) ? 1 : -1];
typedef char RaceConfigRacerY[(offsetof(RaceConfigRacerView, position_y) == 8) ? 1 : -1];
typedef char RaceConfigRacerZ[(offsetof(RaceConfigRacerView, position_z) == 0x10) ? 1 : -1];
typedef char RaceConfigHeading08[(offsetof(RaceVehicleConfig, heading) == 8) ? 1 : -1];
typedef char RaceConfigDistance50[(offsetof(RaceVehicleConfig, distance50) == 0x50) ? 1 : -1];
typedef char RaceConfigDistance54[(offsetof(RaceVehicleConfig, distance54) == 0x54) ? 1 : -1];
typedef char RaceConfigCameraX[(offsetof(RaceVehicleConfig, camera_x) == 0x78) ? 1 : -1];
typedef char RaceConfigCameraY[(offsetof(RaceVehicleConfig, camera_y) == 0x80) ? 1 : -1];
typedef char RaceConfigCameraZ[(offsetof(RaceVehicleConfig, camera_z) == 0x88) ? 1 : -1];
typedef char RaceConfigHeadingCopy[(offsetof(RaceVehicleConfig, heading_copy) == 0xa8) ? 1 : -1];
typedef char RaceConfigResetC0[(offsetof(RaceVehicleConfig, resetc0) == 0xc0) ? 1 : -1];
typedef char RaceConfigAngleCopy[(offsetof(RaceVehicleConfig, angle_copy) == 0xb0) ? 1 : -1];

/* Canonical writable error text at original VA004989DC. */
char g_graphicsModeErrorText[32] = "Cannot use this graphics mode.\n";

/* Complete native schedule; see windows_resolution_native.md. */
__declspec(naked)
int32_t Race_ConfigureScreenResolution(void)
{
    static const volatile double kResolutionRainFactors[2] = {0.02, 0.5};
    /* Borrowed native stack and outgoing cdecl argument views; no C storage. */
#pragma pack(push, 4)
    typedef struct ResolutionNativeFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t rain_half;
        void *return_address;
    } ResolutionNativeFrame;
    typedef struct ResolutionFadeArguments {
        const uint8_t *palette;
        int32_t red, green, blue;
        double factor;
        void *pool;
    } ResolutionFadeArguments;
#pragma pack(pop)
    enum {
        RR_WORD=sizeof(uint32_t),
        RR_FRAME_BYTES=offsetof(ResolutionNativeFrame,return_address),
        RR_LOCAL_BYTES=RR_FRAME_BYTES-4*RR_WORD,
        RR_RAIN_HALF=offsetof(ResolutionNativeFrame,rain_half),
        RR_ARG_FACTOR=offsetof(ResolutionFadeArguments,factor),
        RR_RECORD_BYTES=sizeof(RaceVehicleConfig),
        RR_C_DISTANCE58=offsetof(RaceVehicleConfig,distance58),
        RR_C_DISTANCE5C=offsetof(RaceVehicleConfig,distance5c),
        RR_C_VALUE60=offsetof(RaceVehicleConfig,value60)
    };
    typedef char ResolutionFrameSize[(sizeof(ResolutionNativeFrame)==24 && RR_FRAME_BYTES==20 && RR_LOCAL_BYTES==4 && RR_WORD==4)?1:-1];
    typedef char ResolutionFrameFields[(RR_RAIN_HALF==16 && RR_ARG_FACTOR==16 && sizeof(ResolutionFadeArguments)==28 && sizeof(double)==8)?1:-1];
    typedef char ResolutionConfigFields[(RR_RECORD_BYTES==200 && RR_C_DISTANCE58==0x58 && RR_C_DISTANCE5C==0x5c && RR_C_VALUE60==0x60)?1:-1];
    __asm {
        sub esp, RR_LOCAL_BYTES
        mov eax, dword ptr [g_gameResolutionMode]
        test eax, eax
        nop
        push ebx
        push esi
        push edi
        push ebp
        jne resolution_check_mode_640
        mov dword ptr [g_nativeSurfaceWidth], 0x140
        mov dword ptr [g_nativeSurfaceHeight], 0xc8
        mov dword ptr [g_nativeSurfaceBitDepth], 8
        mov esi, 1
        mov dword ptr [g_nativeBackbufferCount], esi
        call Gfx_Rebuild
        test eax, eax
        jne short resolution_configure_320
        push offset g_graphicsModeErrorText
        push offset g_gameErrorMessage
        call sprintf
        add esp, 8
        xor eax, eax
        mov dword ptr [g_gameGraphicsInitErrorFlag], esi
        nop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RR_LOCAL_BYTES
        ret
resolution_configure_320:
        mov edx, 0xc8
        xor ecx, ecx
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [g_gameHeight563C10], edx
        mov dword ptr [g_gameWidth553000], 0x140
        cmp eax, ecx
        jle short resolution_palette_320
        xor eax, eax
        mov esi, 0xa4
        xor edi, edi
        mov ebx, 0x40390000
resolution_racers_320:
        mov ebp, dword ptr [g_pVehicleConfigs]
        inc ecx
        mov dword ptr [ebp + eax + RR_C_DISTANCE58], edx
        mov ebp, dword ptr [g_pVehicleConfigs]
        mov dword ptr [ebp + eax + RR_C_DISTANCE5C], esi
        mov ebp, dword ptr [g_pVehicleConfigs]
        mov dword ptr [ebp + eax + RR_C_VALUE60], edi
        mov dword ptr [ebp + eax + RR_C_VALUE60 + RR_WORD], ebx
        add eax, edx
        cmp dword ptr [g_NumRacers], ecx
        jg short resolution_racers_320
resolution_palette_320:
        call Race_RestorePalette
        mov eax, dword ptr [g_WeatherActive]
        cmp eax, 1
        jne short resolution_check_mode_640
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short resolution_check_mode_640
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, 1
        jne short resolution_check_mode_640
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        jne short resolution_check_mode_640
        mov eax, dword ptr [g_pRainMesh_P2]
        push 0
        mov eax, dword ptr [eax + 4]
        cdq
        sub eax, edx
        sub esp, 8
        sar eax, 1
        mov dword ptr [esp + RR_RAIN_HALF + 3*RR_WORD], eax
        push 0x31
        fild dword ptr [esp + RR_RAIN_HALF + 4*RR_WORD]
        push 0x22
        mov eax, dword ptr [g_pTrackCOL]
        push 0x22
        add eax, 8
        fmul qword ptr [kResolutionRainFactors]
        push eax
        fmul qword ptr [kResolutionRainFactors + 8]
        fstp qword ptr [esp + RR_ARG_FACTOR]
        call Race_FadePalette
        add esp, 0x1c
        push eax
        call Gfx_SetPaletteNative
        add esp, 4
resolution_check_mode_640:
        mov esi, 1
        mov eax, dword ptr [g_gameResolutionMode]
        cmp eax, esi
        jne resolution_check_mode_800
        mov dword ptr [g_nativeSurfaceWidth], 0x280
        mov dword ptr [g_nativeSurfaceHeight], 0x1e0
        mov dword ptr [g_nativeSurfaceBitDepth], 8
        mov dword ptr [g_nativeBackbufferCount], esi
        call Gfx_Rebuild
        test eax, eax
        jne short resolution_configure_640
        push offset g_graphicsModeErrorText
        push offset g_gameErrorMessage
        call sprintf
        add esp, 8
        xor eax, eax
        mov dword ptr [g_gameGraphicsInitErrorFlag], esi
        nop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RR_LOCAL_BYTES
        ret
resolution_configure_640:
        xor edx, edx
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [g_gameWidth553000], 0x280
        mov dword ptr [g_gameHeight563C10], 0x1e0
        cmp eax, edx
        jle short resolution_palette_640
        xor ecx, ecx
        mov esi, 0x1a9
        xor edi, edi
        mov ebx, 0x40240000
resolution_racers_640:
        mov eax, dword ptr [g_pVehicleConfigs]
        add ecx, RR_RECORD_BYTES
        mov dword ptr [eax + ecx + RR_C_DISTANCE58 - RR_RECORD_BYTES], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        inc edx
        nop
        mov dword ptr [eax + ecx + RR_C_DISTANCE5C - RR_RECORD_BYTES], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + RR_C_VALUE60 - RR_RECORD_BYTES], edi
        mov dword ptr [eax + ecx + RR_C_VALUE60 + RR_WORD - RR_RECORD_BYTES], ebx
        cmp dword ptr [g_NumRacers], edx
        jg short resolution_racers_640
resolution_palette_640:
        call Race_RestorePalette
        mov eax, dword ptr [g_WeatherActive]
        cmp eax, 1
        jne short resolution_check_mode_800
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short resolution_check_mode_800
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, 1
        jne short resolution_check_mode_800
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        jne short resolution_check_mode_800
        mov eax, dword ptr [g_pRainMesh_P2]
        push 0
        mov eax, dword ptr [eax + 4]
        cdq
        sub eax, edx
        sub esp, 8
        sar eax, 1
        mov dword ptr [esp + RR_RAIN_HALF + 3*RR_WORD], eax
        push 0x31
        fild dword ptr [esp + RR_RAIN_HALF + 4*RR_WORD]
        push 0x22
        mov eax, dword ptr [g_pTrackCOL]
        push 0x22
        add eax, 8
        fmul qword ptr [kResolutionRainFactors]
        push eax
        fmul qword ptr [kResolutionRainFactors + 8]
        fstp qword ptr [esp + RR_ARG_FACTOR]
        call Race_FadePalette
        add esp, 0x1c
        push eax
        call Gfx_SetPaletteNative
        add esp, 4
resolution_check_mode_800:
        mov eax, dword ptr [g_gameResolutionMode]
        cmp eax, 2
        jne resolution_dispatch
        mov dword ptr [g_nativeSurfaceWidth], 0x320
        mov dword ptr [g_nativeSurfaceHeight], 0x258
        mov dword ptr [g_nativeSurfaceBitDepth], 8
        mov esi, 1
        mov dword ptr [g_nativeBackbufferCount], esi
        call Gfx_Rebuild
        test eax, eax
        jne short resolution_configure_800
        push offset g_graphicsModeErrorText
        push offset g_gameErrorMessage
        call sprintf
        add esp, 8
        xor eax, eax
        mov dword ptr [g_gameGraphicsInitErrorFlag], esi
        nop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RR_LOCAL_BYTES
        ret
resolution_configure_800:
        xor edx, edx
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [g_gameWidth553000], 0x320
        mov dword ptr [g_gameHeight563C10], 0x258
        cmp eax, edx
        jle short resolution_palette_800
        xor ecx, ecx
        mov esi, 0x226
        xor edi, edi
        mov ebx, 0x40240000
resolution_racers_800:
        mov eax, dword ptr [g_pVehicleConfigs]
        add ecx, RR_RECORD_BYTES
        mov dword ptr [eax + ecx + RR_C_DISTANCE58 - RR_RECORD_BYTES], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        inc edx
        nop
        mov dword ptr [eax + ecx + RR_C_DISTANCE5C - RR_RECORD_BYTES], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + RR_C_VALUE60 - RR_RECORD_BYTES], edi
        mov dword ptr [eax + ecx + RR_C_VALUE60 + RR_WORD - RR_RECORD_BYTES], ebx
        cmp dword ptr [g_NumRacers], edx
        jg short resolution_racers_800
resolution_palette_800:
        call Race_RestorePalette
        mov eax, dword ptr [g_WeatherActive]
        cmp eax, 1
        jne short resolution_dispatch
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short resolution_dispatch
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, 1
        jne short resolution_dispatch
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        jne short resolution_dispatch
        mov eax, dword ptr [g_pRainMesh_P2]
        push 0
        mov eax, dword ptr [eax + 4]
        cdq
        sub eax, edx
        sub esp, 8
        sar eax, 1
        mov dword ptr [esp + RR_RAIN_HALF + 3*RR_WORD], eax
        push 0x31
        fild dword ptr [esp + RR_RAIN_HALF + 4*RR_WORD]
        push 0x22
        mov eax, dword ptr [g_pTrackCOL]
        push 0x22
        add eax, 8
        fmul qword ptr [kResolutionRainFactors]
        push eax
        fmul qword ptr [kResolutionRainFactors + 8]
        fstp qword ptr [esp + RR_ARG_FACTOR]
        call Race_FadePalette
        add esp, 0x1c
        push eax
        call Gfx_SetPaletteNative
        add esp, 4
resolution_dispatch:
        push 8
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        mov ecx, dword ptr [g_gameWidth553000]
        push ecx
        push ecx
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov edx, dword ptr [g_gameWidth553000]
        imul edx, dword ptr [g_gameHeight563C10]
        test edx, edx
        jle short resolution_scene
        mov edi, offset g_gameSurfaceBuffer563DB0
        xor eax, eax
        mov ecx, edx
        shr ecx, 2
        rep stosd
        mov ecx, edx
        and ecx, 3
        rep stosb
resolution_scene:
        call Race_InitGraphicsScene
        call Timer_GetDeltaTime
        fstp st(0)
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RR_LOCAL_BYTES
        ret
    }
}

extern volatile double g_RaceTimer; /* VA 0x0054F980 */

const double g_raceIntroCameraCoefficients[4] = {30.0, 120.0, -0.5, -1.0 / 30.0};

/*
 * @original Race_UpdateIntroCamera (IGN_WIN.EXE @ 0x0043D410, race.c)
 * @fidelity EXACT
 */
/* Preserve the x87 time window and camera coordinate updates. */
__declspec(naked)
void Race_UpdateIntroCamera(void)
{
    __asm {
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_raceIntroCameraCoefficients]
        sub esp, 4
        push ebx
        push esi
        push edi
        push ebp
        fnstsw ax
        test ah, 0x41
        jne finished
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_raceIntroCameraCoefficients + 0x8]
        fnstsw ax
        test ah, 1
        je finished
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov ecx, dword ptr [g_pVehicleConfigs]
        lea eax, [edx + edx*4]
        lea edx, [eax + eax*4]
        fild dword ptr [ecx + edx*8 + 0x54]
        fld qword ptr [ecx + edx*8 + 8]
        fcos
        lea edx, [ecx + edx*8]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea ebx, [ecx + ecx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fmulp st(1), st
        fmul qword ptr [g_raceIntroCameraCoefficients + 0x10]
        fadd qword ptr [eax + ebp*4]
        fsubr qword ptr [edx + 0x78]
        fmul qword ptr [g_raceIntroCameraCoefficients + 0x18]
        fadd qword ptr [edx + 0x78]
        fstp qword ptr [edx + 0x78]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov esi, dword ptr [g_pVehicleConfigs]
        lea edx, [ecx + ecx*4]
        lea edx, [edx + edx*4]
        mov eax, ecx
        shl ecx, 8
        fild dword ptr [esi + edx*8 + 0x54]
        fld qword ptr [esi + edx*8 + 8]
        fcos
        add ecx, eax
        lea edx, [esi + edx*8]
        lea ebx, [ecx + ecx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fmulp st(1), st
        fmul qword ptr [g_raceIntroCameraCoefficients + 0x10]
        fadd qword ptr [eax + ebp*4 + 0x10]
        fsubr qword ptr [edx + 0x88]
        fmul qword ptr [g_raceIntroCameraCoefficients + 0x18]
        fadd qword ptr [edx + 0x88]
        fstp qword ptr [edx + 0x88]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        mov edi, dword ptr [g_pVehicleConfigs]
        add edx, eax
        lea ecx, [edx + edx*8]
        lea edx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        lea ecx, [esi + esi*4]
        lea esi, [ecx + ecx*4]
        mov ecx, dword ptr [eax + edx*4 + 0xfc]
        mov dword ptr [edi + esi*8 + 0xac], ecx
        mov eax, dword ptr [eax + edx*4 + 0xf8]
        mov dword ptr [edi + esi*8 + 0xa8], eax
    finished:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

const double g_raceWrongWayAngles[4] = {1.5707963267949, 6.2831853071796, 2.0943951023932, 4.1887902047864};

/*
 * @original Race_UpdateWrongWayWarning (IGN_WIN.EXE @ 0x0043EDF0, race.c)
 * @fidelity EXACT
 */
/* Keep the native angle precision and warning timer schedule. */
__declspec(naked)
void Race_UpdateWrongWayWarning(int32_t vehicle_index, double delta_time)
{
    __asm {
        mov eax, dword ptr [esp + 4]
        sub esp, 8
        mov ecx, eax
        shl ecx, 8
        push esi
        push edi
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea eax, [eax + edx*2]
        lea esi, [eax*4]
        mov eax, dword ptr [ecx + eax*4 + 0x364]
        test eax, eax
        jl short reverse_segment
        lea eax, [eax + eax*2]
        mov ecx, dword ptr [g_pTrackRoadSequence]
        fld qword ptr [ecx + eax*8 + 4]
        jmp short wrap_track_angle

    reverse_segment:
        cdq
        xor eax, edx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        sub eax, edx
        lea eax, [eax + eax*2]
        fld qword ptr [ecx + eax*8 + 0x10]

    wrap_track_angle:
        fsub qword ptr [g_raceWrongWayAngles]
        fstp qword ptr [esp + 8]
        mov eax, dword ptr [esp + 0xc]
        push 0x401921fb
        mov ecx, dword ptr [esp + 0xc]
        push 0x54442d28
        push eax
        push ecx
        call Math_WrapRange
        fstp qword ptr [esp + 0x18]
        add esp, 0x10
        mov eax, dword ptr [g_pGameRacerStates]
        push 0x401921fb
        mov ecx, dword ptr [eax + esi + 0xfc]
        push 0x54442d28
        mov edx, dword ptr [eax + esi + 0xf8]
        push ecx
        push edx
        call Math_WrapRange
        fsubr qword ptr [esp + 0x18]
        fabs
        fstp qword ptr [esp + 0x18]
        fld qword ptr [esp + 0x28]
        fld qword ptr [esp + 0x18]
        fcomp qword ptr [g_raceWrongWayAngles + 0x10]
        fnstsw ax
        add esp, 0x10
        test ah, 0x41
        jne short decay_warning
        fld qword ptr [esp + 8]
        fcomp qword ptr [g_raceWrongWayAngles + 0x18]
        fnstsw ax
        test ah, 1
        je short decay_warning
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + esi + 0x580]
        lea edi, [eax + esi + 0x580]
        fadd st(0), st(1)
        call _ftol
        mov dword ptr [edi], eax
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + esi + 0x580]
        lea eax, [eax + esi + 0x580]
        cmp ecx, 0x78
        jle short finish_warning
        fstp st(0)
        pop edi
        mov dword ptr [eax], 0x78
        pop esi
        add esp, 8
        ret

    decay_warning:
        mov eax, dword ptr [g_pGameRacerStates]
        lea esi, [eax + esi + 0x580]
        mov eax, dword ptr [esi]
        test eax, eax
        jle short finish_warning
        fild dword ptr [esi]
        fsub st(0), st(1)
        call _ftol
        mov dword ptr [esi], eax

    finish_warning:
        fstp st(0)
        pop edi
        pop esi
        add esp, 8
        ret
    }
}

volatile int32_t g_ShowDebugCoords = 0; /* VA 0x004949BC */
extern volatile double g_CameraPosX; /* VA 0x005532C0 */
extern volatile double g_CameraPosY; /* VA 0x005532B8 */
extern volatile double g_CameraPosZ; /* VA 0x00553288 */
extern volatile double g_CameraAngleX; /* VA 0x006192F8 */
extern volatile double g_CameraAngleY; /* VA 0x00619318 */
extern volatile double g_CameraAngleZ; /* VA 0x00619308 */
extern volatile int32_t g_variable5532B0; /* VA 0x005532B0 */
extern const uint8_t * volatile g_pHudFontData525E58; /* VA 0x00525E58 */

/*
 * @original Race_DrawDebugCoords (IGN_WIN.EXE @ 0x0043EC70, race.c)
 * @fidelity EXACT
 */
void Race_DrawDebugCoords(void)
{
    char buf[32];

    if (!g_ShowDebugCoords) {
        return;
    }

    sprintf(buf, "X %.0f", *(const double *)&g_CameraPosX);
    Menu_DrawHUDText(0, 0, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20);

    sprintf(buf, "Y %.0f", *(const double *)&g_CameraPosY);
    Menu_DrawHUDText(0, 10, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20);

    sprintf(buf, "Z %.0f", *(const double *)&g_CameraPosZ);
    Menu_DrawHUDText(0, 20, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20);

    sprintf(buf, "X VIN %.2f", *(const double *)&g_CameraAngleX);
    Menu_DrawHUDText(0, 30, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20);

    sprintf(buf, "Y VIN %.2f", *(const double *)&g_CameraAngleY);
    Menu_DrawHUDText(0, 40, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20);
}

/* @original Race_ExecuteRasterCommands (IGN_WIN.EXE @ 0x00438030, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-007
 */
/* The inner pair of saves brackets the private ESI call in both wrappers. */
__declspec(naked)
int32_t Race_ExecuteRasterCommands(const volatile MenuRasterContext *context)
{
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 4
        push esi
        push edi
        push esi
        push edi
        mov esi, [ebp + 8]
        call Lisa_ExecuteRasterCommands
        mov [ebp - 4], eax
        pop edi
        pop esi
        mov eax, [ebp - 4]
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret
    }
}

extern uint8_t * volatile g_variable525E94; /* VA 0x00525E94 */
#pragma data_seg(".RTEXT$E")
char g_variable4953B8[6][30] = {
    "LOADING",
    "LADE...",
    "CARICAMENTO",
    "CARGANDO",
    "LADDAR",
    "CHARGEMENT"
}; /* VA 0x004953B8 */
#pragma data_seg()

/* Native stack layout after the three callee saves. */
typedef struct RaceLoadingProgressFrame {
    uint32_t edi, esi, ebx;
    int32_t product;
    void *return_address;
    int32_t progress;
} RaceLoadingProgressFrame;
enum {
    LOADING_PRODUCT = offsetof(RaceLoadingProgressFrame, product),
    LOADING_PROGRESS = offsetof(RaceLoadingProgressFrame, progress)
};
typedef char Race_LoadingFrameLayout[(LOADING_PRODUCT == 12 && LOADING_PROGRESS == 20 &&
    sizeof(RaceLoadingProgressFrame) == 24) ? 1 : -1];

const double g_raceLoadingProgressFactor = 0.011899999999999999;

/*
 * @original Race_DrawLoadingProgress (IGN_WIN.EXE @ 0x00418A60, race.c)
 * @fidelity EXACT
 */
/* Preserve the live-width reads around the two blits and the integer-to-x87
 * stack handoff. See windows_race_localized_loading.md. */
__declspec(naked)
void Race_DrawLoadingProgress(int32_t progress) {
    __asm {
        sub esp, 4
        xor edx, edx
        mov ecx, 27
        nop
        push ebx
        push esi
        push edi
progress_restore_row:
        mov edi, 104
progress_restore_pixel:
        lea eax, [edx + edi]
        mov esi, g_variable525E94
        inc edi
        cmp edi, 295
        mov bl, byte ptr [eax + esi + 34eh]
        mov byte ptr [g_gameSurfaceBuffer563DB0 + eax], bl
        jl progress_restore_pixel
        add edx, g_gameWidth553000
        dec ecx
        jne progress_restore_row

        mov eax, dword ptr [g_SystemFonts + 4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_variable4953B8
        push eax
        call Font_GetTextWidth
        add esp, 8
        add eax, 20
        imul eax, dword ptr [esp + LOADING_PROGRESS]
        mov dword ptr [esp + LOADING_PRODUCT], eax
        fild dword ptr [esp + LOADING_PRODUCT]
        fmul qword ptr [g_raceLoadingProgressFactor]
        call _ftol
        mov esi, eax
        mov ecx, g_gameWidth553000
        push ecx
        mov eax, g_pShadeTable5DFE64
        push 320
        mov ebx, 3
        push eax
        push 4
        push 0
        mov eax, ecx
        cdq
        idiv ebx
        push offset g_gameSurfaceBuffer563DB0
        add eax, esi
        push 75
        mov ecx, g_pGameSurfaceBuffer563D40
        push eax
        push 50
        push 0
        push ecx
        call Race_ShadeBlit
        add esp, 44
        mov eax, g_gameWidth553000
        cdq
        idiv ebx
        mov edx, g_pShadeTable5DFE64
        nop
        lea ecx, [esi + eax]
        mov eax, g_gameWidth553000
        push eax
        push 320
        push edx
        push 4
        push ecx
        push offset g_gameSurfaceBuffer563DB0
        push 125
        push 320
        push 100
        push ecx
        mov ecx, g_pGameSurfaceBuffer563D40
        push ecx
        call Race_ShadeBlit
        add esp, 44
        call Race_PresentScreen
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

/* Shared race startup configuration and original mutable lookup tables. */
volatile int32_t g_raceTrackSequence4984A0[28] = {
    0, 1, 2, 3, 4, 0, 0, 3, 2, 0, 4, 1, 5, 0,
    4, 3, 5, 1, 0, 2, 6, 5, 0, 4, 6, 2, 1, 3
};
extern volatile int32_t g_raceCdTrackTable497EB8[7];
extern volatile int32_t g_raceSetting527F20;
extern volatile int32_t g_raceSetting527F30;
extern volatile int32_t g_raceSetting527F78; /* shared PE zero region */
extern volatile int32_t g_raceSetting525E68; /* shared PE zero region */
extern volatile int32_t g_raceSetting552E58;
extern volatile int32_t g_raceSetting563BE0;
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile int32_t g_raceSetting553084;
extern volatile int32_t g_raceSetting601668;
extern volatile int32_t g_raceSetting54F958;
/* Settings writer view of g_WeatherViewportCount, VA 0x0054F98C. */
extern volatile int32_t g_raceSetting54F98C;
extern volatile int32_t g_raceScreenSizeShadow563C6C;
extern char g_raceTrackDisplayName5532A0[12];

void sub_00418650(void);

extern uint8_t * volatile g_raceTrackShading527F74; /* VA 0x00527F74 */
extern uint8_t * volatile g_raceTrackPositions553064; /* VA 0x00553064 */

/* Windows asset-loading children require complete owned reconstructions. */
extern void sub_00419A90(void);
extern void sub_00419D10(void);
extern void sub_0041AC40(void);
extern void sub_0041AF70(void);

/* @original sub_00418DD0 (IGN_WIN.EXE @ 0x00418DD0, original source unknown)
 * @fidelity EXACT
 */
void sub_00418DD0(void)
{
    char path[60];
    char picture_path[52];
    int file;
    int32_t size;
    uint8_t *buffer;

#define LOAD_TRACK_FILE(extension, target, extra, mask) do { \
    sprintf(path, "LEVELS\\%s%s." extension, g_variable553790, g_variable552F40); \
    file = _open(path, 0x8000); \
    if (file < 0) { Log_Printf("Error while trying to read %s\n", path); exit(1); } \
    size = (int32_t)_filelength(file); \
    buffer = (uint8_t *)Mem_Alloc(g_variable55307C, (uint32_t)size + (extra)); \
    (target) = buffer; \
    RACE_LIVE_ALLOCATION_BYTES = (int32_t)((uint32_t)RACE_LIVE_ALLOCATION_BYTES + (uint32_t)size + (extra)); \
    if (buffer == NULL) { Mem_FatalOutOfMemory(); buffer = (target); } \
    (target) = buffer; \
    if ((extra) != 0u) { \
        buffer = (uint8_t *)(uintptr_t)(((uint32_t)(uintptr_t)buffer + (extra) - 1u) & (mask)); \
        (target) = buffer; \
    } \
    (void)_read(file, buffer, (uint32_t)size); \
    (void)_close(file); \
} while (0)

    LOAD_TRACK_FILE("COL", g_pTrackCOL, 0u, 0xffffffffu);
    LOAD_TRACK_FILE("PAN", g_pShadeTable5DFE64, 0x10000u, 0xffff0000u);
    sprintf(picture_path, "LEVELS\\%s%s.PIC", g_variable553790, g_variable552F40);
    g_variable525E94 = (uint8_t *)File_LoadToMemory(picture_path);
    if (g_variable525E94 == NULL) {
        Log_Printf("Error while loading %s\n", picture_path);
        exit(1);
    }
    Game_SetDisplayLowRes();
    g_nativeSurfaceWidth = 320;
    g_nativeSurfaceHeight = 200;
    g_nativeSurfaceBitDepth = 8;
    g_nativeBackbufferCount = 1;
    if (!Gfx_Rebuild()) {
        sprintf(g_gameErrorMessage, g_graphicsModeErrorText);
        g_gameGraphicsInitErrorFlag = 1;
        return;
    }
    sub_00418650();
    LOAD_TRACK_FILE("SHD", g_raceTrackShading527F74, 0x10000u, 0xffff0000u);
    g_lisaActiveShadeTable = g_raceTrackShading527F74;
    LOAD_TRACK_FILE("TAB", g_pActiveTAB, 0x100u, 0xffffff00u);
    Race_DrawLoadingProgress(5);
    sub_00419A90();
    Race_DrawLoadingProgress(12);
    Race_LoadMeshFiles();
    Race_DrawLoadingProgress(18);
    sub_00419D10();
    Race_DrawLoadingProgress(25);
    LOAD_TRACK_FILE("POS", g_raceTrackPositions553064, 0u, 0xffffffffu);
    sub_0041AC40();
    sub_0041AF70();
    Race_DrawLoadingProgress(30);
#undef LOAD_TRACK_FILE
}
#define RACE_SAVED_BYTE(offset) (*(volatile uint8_t *)(uintptr_t)((uint32_t)(uintptr_t)&g_gameSavedSettings + (uint32_t)(offset)))
#define RACE_SAVED_WORD(offset) (*(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)&g_gameSavedSettings + (uint32_t)(offset)))
#define RACE_PLAYER_WORD(offset) (*(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_pGamePlayers + (uint32_t)(offset)))
#define RACE_PLAYER_BYTE(offset) (*(volatile uint8_t *)(uintptr_t)((uint32_t)(uintptr_t)g_pGamePlayers + (uint32_t)(offset)))

/* @original sub_00419260 (IGN_WIN.EXE @ 0x00419260, original source unknown)
 * @fidelity EXACT
 */
void sub_00419260(void)
{
    int file, size;
    int32_t mode, index, count, track, converted;
    uint32_t player_offset, word_offset, name_offset, controls_offset;
    static const double kRandomTrackOne = 1.0;

    file = _open(g_raceSettingsFilename494AD8, 0x8000);
    if (file < 0) {
        Log_Printf("Error while trying to read %s\n", g_raceSettingsFilename494AD8);
        exit(1);
    }
    size = (int)File_GetSize(g_raceSettingsFilename494AD8);
    (void)_close(file);
    if (File_ReadAt(g_raceSettingsFilename494AD8, (void *)&g_gameSavedSettings, (unsigned int)size, 0) == 0) {
        Log_Printf("LOAD ERROR\n");
        exit(1);
    }
    mode = RACE_SAVED_WORD(0x08);
    if ((uint32_t)mode <= 3u) g_gameMode527F6C = mode;
    if (g_gameMode527F6C == 0) {
        index = (int32_t)((uint32_t)RACE_SAVED_WORD(0x0c) * 7u + (uint32_t)RACE_SAVED_WORD(0xf3));
        track = *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_raceTrackSequence4984A0 + (uint32_t)index * 4u);
        g_CurrentTrackIndex = track;
    } else {
        g_CurrentTrackIndex = RACE_SAVED_WORD(0xf3);
    }
    Race_ResolveTrackNames();
    g_NumRacers = RACE_SAVED_WORD(0x153);
    g_gameResolutionMode = RACE_SAVED_WORD(0x10b);
    g_ScreenSizeSetting = RACE_SAVED_WORD(0x107);
    g_raceScreenSizeShadow563C6C = RACE_SAVED_WORD(0x107);
    g_IsSplitScreen = RACE_SAVED_WORD(0x04);
    g_MultiplayerMode = RACE_SAVED_WORD(0x197);
    g_raceOrderingModeFlag553068 = RACE_SAVED_WORD(0x10);
    g_raceSetting527F78 = RACE_SAVED_WORD(0x15b);
    g_raceSetting525E68 = RACE_SAVED_WORD(0x10f);
    g_raceSetting552E58 = RACE_SAVED_WORD(0x113);
    g_raceSetting563BE0 = RACE_SAVED_WORD(0x117);
    g_raceTrackStyle563CE8 = RACE_SAVED_WORD(0x0c);
    g_raceSetting553084 = RACE_SAVED_WORD(0x14);
    if (RACE_SAVED_WORD(0x10) == 1 && g_gameMode527F6C != 2) g_raceOrderingModeFlag553068 = 0;
    if (g_gameMode527F6C == 0) g_raceSetting553084 = 1;
    if (g_AudioCdTrackMode == 0) {
        index = *(volatile int32_t *)&g_CurrentTrackIndex;
        g_CurrentCdTrackNumber = *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_raceCdTrackTable497EB8 + (uint32_t)index * 4u);
        if (g_CurrentCdTrackNumber > *(volatile int32_t *)&g_cdTrackCount) g_CurrentCdTrackNumber = *(volatile int32_t *)&g_cdTrackCount;
    } else if (g_AudioCdTrackMode == -1) {
        /* Keep the random return in ST(0), including its extended exponent.
         * The original _ftol handles truncation and indefinite integer results. */
        __asm {
            call Random_GetUnitFloat
            fild g_cdTrackCount
            fmulp st(1), st(0)
            fadd kRandomTrackOne
        }
        converted = (int32_t)_ftol();
        g_CurrentCdTrackNumber = converted;
    } else {
        g_CurrentCdTrackNumber = g_AudioCdTrackMode;
    }
    g_raceSetting54F958 = 6;
    g_raceSetting527F20 = 100;
    g_variable5DAFF8 = 0;
    g_raceSetting601668 = (int32_t)((uint32_t)RACE_SAVED_WORD(0xff) * 10u);
    g_raceSetting527F30 = (int32_t)((uint32_t)g_variable63949B * 10u);
    if (g_raceSetting601668 != 0) g_variable5DAFF8 = 1;
    index = 0; player_offset = 0; word_offset = 0; name_offset = 0; controls_offset = 0;
    if (*(volatile int32_t *)&g_NumRacers > 0) {
        do {
            RACE_PLAYER_WORD(player_offset) = RACE_SAVED_WORD(0x1c + word_offset);
            RACE_PLAYER_WORD(player_offset + 12u) = RACE_SAVED_WORD(0x48 + word_offset);
            RACE_PLAYER_WORD(player_offset + 4u) = RACE_SAVED_WORD(0x15f + word_offset);
            RACE_PLAYER_WORD(player_offset + 20u) = 30;
            RACE_PLAYER_WORD(player_offset + 24u) = 0;
            *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_raceFallbackOrder + word_offset) = RACE_SAVED_WORD(0x133 + word_offset);
            sprintf((char *)(uintptr_t)((uint32_t)(uintptr_t)g_pGamePlayers + player_offset + 0x3cu), g_logStringFormat,
                    (const char *)(uintptr_t)((uint32_t)(uintptr_t)&g_gameSavedSettings + 0x6cu + name_offset));
            if (player_offset == 0 || (player_offset == 0x4cu && g_IsSplitScreen == 1)) {
                if (g_raceTrackStyle563CE8 < 3) {
                    RACE_PLAYER_BYTE(player_offset + 0x1cu) = RACE_SAVED_BYTE(0x17fu + controls_offset);
                    RACE_PLAYER_BYTE(player_offset + 0x1du) = RACE_SAVED_BYTE(0x180u + controls_offset);
                } else {
                    RACE_PLAYER_BYTE(player_offset + 0x1cu) = RACE_SAVED_BYTE(0x180u + controls_offset);
                    RACE_PLAYER_BYTE(player_offset + 0x1du) = RACE_SAVED_BYTE(0x17fu + controls_offset);
                }
                RACE_PLAYER_BYTE(player_offset + 0x1eu) = RACE_SAVED_BYTE(0x181u + controls_offset);
                RACE_PLAYER_BYTE(player_offset + 0x1fu) = RACE_SAVED_BYTE(0x182u + controls_offset);
                RACE_PLAYER_BYTE(player_offset + 0x20u) = RACE_SAVED_BYTE(0x183u + controls_offset);
                RACE_PLAYER_BYTE(player_offset + 0x21u) = RACE_SAVED_BYTE(0x184u + controls_offset);
                RACE_PLAYER_BYTE(player_offset + 0x22u) = RACE_SAVED_BYTE(0x185u + controls_offset);
                RACE_PLAYER_BYTE(player_offset + 0x23u) = RACE_SAVED_BYTE(0x186u + controls_offset);
                RACE_PLAYER_WORD(player_offset + 8u) = RACE_SAVED_WORD(0x123 + word_offset);
                RACE_PLAYER_WORD(player_offset + 24u) = RACE_SAVED_WORD(0x12b + word_offset);
            }
            word_offset += 4u; controls_offset += 8u; name_offset += 15u; player_offset += 0x4cu;
            index = (int32_t)((uint32_t)index + 1u);
        } while (index < *(volatile int32_t *)&g_NumRacers);
    }
    count = 0;
    index = *(volatile int32_t *)&g_NumRacers;
    if (index > 0) {
        volatile int32_t *player_type = (volatile int32_t *)(void *)(g_pGamePlayers + 4);
        do {
            if (*player_type != 1) count = (int32_t)((uint32_t)count + 1u);
            player_type = (volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)player_type + 0x4cu);
            --index;
        } while (index != 0);
    }
    if (count > 1) g_raceOrderingModeFlag553068 = 0;
    g_raceSetting54F98C = (int32_t)((uint32_t)g_IsSplitScreen + 1u);
}
#undef RACE_SAVED_BYTE
#undef RACE_SAVED_WORD
#undef RACE_PLAYER_WORD
#undef RACE_PLAYER_BYTE

/* @original Race_ResolveTrackNames (IGN_WIN.EXE @ 0x004198D0, original source unknown)
 * @fidelity EXACT
 */
void Race_ResolveTrackNames(void)
{
    int32_t track = g_CurrentTrackIndex;
    if (track == 5) {
        sprintf(g_variable553790, "ICELAND\\"); sprintf(g_variable552F40, "ICELAND"); sprintf(g_raceTrackDisplayName5532A0, "CAPETHOR");
        track = g_CurrentTrackIndex;
    }
    if (track == 0) {
        sprintf(g_variable553790, "CANADA\\"); sprintf(g_variable552F40, "CANADA"); sprintf(g_raceTrackDisplayName5532A0, "MOOSEJAW");
        track = g_CurrentTrackIndex;
    }
    if (track == 1) {
        sprintf(g_variable553790, "USA\\"); sprintf(g_variable552F40, "USA"); sprintf(g_raceTrackDisplayName5532A0, "GOLDRUSH");
        track = g_CurrentTrackIndex;
    }
    if (track == 2) {
        sprintf(g_variable553790, "CARIB\\"); sprintf(g_variable552F40, "CARIB"); sprintf(g_raceTrackDisplayName5532A0, "SNAKEISL");
        track = g_CurrentTrackIndex;
    }
    if (track == 4) {
        sprintf(g_variable553790, "AUSTRIA\\"); sprintf(g_variable552F40, "AUSTRIA"); sprintf(g_raceTrackDisplayName5532A0, "YODELPEA");
        track = g_CurrentTrackIndex;
    }
    if (track == 6) {
        sprintf(g_variable553790, "JAPAN\\"); sprintf(g_variable552F40, "JAPAN"); sprintf(g_raceTrackDisplayName5532A0, "TOKYOBUL");
        track = g_CurrentTrackIndex;
    }
    if (track == 3) {
        sprintf(g_variable553790, "BRAZIL\\"); sprintf(g_variable552F40, "BRAZIL"); sprintf(g_raceTrackDisplayName5532A0, "LOSTRUIN");
    }
}


/*
 * @original Race_LoadStage1 (IGN_WIN.EXE @ 0x00418B70, race.c)
 * @fidelity EXACT
 */
void Race_LoadStage1(void) {
    int32_t pool;
    uint8_t *players;

    g_spriteRenderLookup = g_pGameColorLookup;
    pool = Mem_CreatePool((const char *)0);
    g_variable55307C = pool;
    g_pGameSurfaceBuffer563D40 = (uint8_t *)Mem_Calloc(pool, 0x77240);
    players = (uint8_t *)Mem_Calloc(g_variable55307C, 0x344);
    g_pGamePlayers = players;
    /* VC4.2 splits the volatile C update into a load and a store. */
    __asm { add dword ptr [g_variable494980], 0x344 }
    if (players == NULL) {
        Mem_FatalOutOfMemory();
    }
    g_IsSplitScreen = 0;
    sub_00419260();
    sub_00418DD0();
}

/*
 * @original Race_LoadStage2 (IGN_WIN.EXE @ 0x00418BE0, race.c)
 * @fidelity EXACT
 */
void Race_LoadStage2(void) {
    sub_0041B360();
    sub_00416250();
    sub_00418A60(34);
    sub_0041B400();
    sub_00418A60(40);
    sub_0041D190();
    sub_00418A60(46);
    sub_0041E740();
    sub_00418A60(52);
    sub_0041F9B0();
    sub_00418A60(60);
    Race_InitSceneAndCars();
    sub_00418A60(70);
}

extern volatile uint8_t g_variable5531D0[176];
extern char g_variable553790[32];
extern char g_variable552F40[32];

#pragma data_seg(".RTEXT$A")
char g_raceLocalizedTrackNames494AE0[6][7][15] = {
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"},
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"},
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"},
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"},
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"},
    {"MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS", "YODEL PEAKS", "CAPE THOR", "TOKYO BULLET"}
}; /* VA 0x00494AE0 */
#pragma data_seg()

/* @original sub_00418650 (IGN_WIN.EXE @ 0x00418650, original source unknown)
 * @fidelity EXACT
 */
void sub_00418650(void)
{
    int32_t index, pixels, track_width, loading_width;
    Point2D position;
    char text[52];
    const int32_t *table;
    volatile uint8_t *frame = g_gameSurfaceBuffer563DB0;

    pixels = (int32_t)((uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10);
    for (index = 0; index < pixels; ++index)
        frame[index] = ((volatile uint8_t *)g_variable525E94)[index + 0x34e];
    Race_RestorePalette();
    g_spriteRenderLookup = g_pShadeTable5DFE64;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, g_gameWidth553000,
                          g_gameWidth553000, g_gameHeight563C10, 8);
    position.x = 0; position.y = 0;
    Gfx_DrawDispatch((GfxSpriteHandle *)(uintptr_t)g_gameSysGfxHandles[0], &position, NULL);
    table = g_pSysGfxSpriteTable;
    position.x = (int32_t)(((uint32_t)g_gameWidth553000 - (uint32_t)table[2]) << 8);
    position.y = 0;
    Gfx_DrawDispatch((GfxSpriteHandle *)(uintptr_t)g_gameSysGfxHandles[1], &position, NULL);
    position.x = 0;
    table = g_pSysGfxSpriteTable;
    position.y = (int32_t)(((uint32_t)g_gameHeight563C10 - (uint32_t)table[3]) << 8);
    Gfx_DrawDispatch((GfxSpriteHandle *)(uintptr_t)g_gameSysGfxHandles[2], &position, NULL);
    table = g_pSysGfxSpriteTable;
    position.x = (int32_t)(((uint32_t)g_gameWidth553000 - (uint32_t)table[2]) << 8);
    position.y = (int32_t)(((uint32_t)g_gameHeight563C10 - (uint32_t)table[3]) << 8);
    Gfx_DrawDispatch((GfxSpriteHandle *)(uintptr_t)g_gameSysGfxHandles[3], &position, NULL);
    for (index = 0; index < 480000; ++index)
        ((volatile uint8_t *)g_pGameSurfaceBuffer563D40)[index] = 0;
    g_spriteRenderLookup = g_pGameColorLookup;
    sprintf(text, g_logStringFormat, g_raceLocalizedTrackNames494AE0[g_gameLanguageId][g_CurrentTrackIndex]);
    track_width = Font_GetTextWidth(text, g_FontId_Medium);
    Menu_ClearBackgroundNodes();
    Menu_AddBackgroundNode(g_gameWidth553000 / 3, 0, track_width, 18, 0);
    Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 320);
    Menu_ClearBackgroundNodes();
    Gfx_ConfigureDispatch(g_pGameSurfaceBuffer563D40, 320, 320, 480, 8);
    Font_DrawText(text, g_FontId_Medium, g_gameWidth553000 / 3 + 13, 30);
    pixels = (int32_t)((uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10);
    for (index = 0; index < pixels; ++index) {
        uint32_t blend = ((uint32_t)((volatile uint8_t *)g_pGameSurfaceBuffer563D40)[index] << 8) | frame[index];
        frame[index] = ((volatile uint8_t *)g_pShadeTable5DFE64)[blend];
    }
    for (index = 0; index < pixels; ++index) {
        ((volatile uint8_t *)g_pGameSurfaceBuffer563D40)[index] = 0;
        pixels = (int32_t)((uint32_t)g_gameWidth553000 * (uint32_t)g_gameHeight563C10);
    }
    sprintf(text, g_logStringFormat, g_variable4953B8[g_gameLanguageId]);
    loading_width = Font_GetTextWidth(text, g_FontId_Medium);
    Menu_AddBackgroundNode(g_gameWidth553000 / 3, 0, loading_width, 45, 1);
    Menu_AddBackgroundNode(g_gameWidth553000 / 3, 1, track_width, 45, 1);
    Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 320);
    Menu_ClearBackgroundNodes();
    Menu_AddBackgroundNode(g_gameWidth553000 / 3, 0, loading_width, 95, 0);
    Menu_AddBackgroundNode(g_gameWidth553000 / 3, 1, track_width, 95, 0);
    Menu_DrawBackground(g_pGameSurfaceBuffer563D40, 320);
    Menu_ClearBackgroundNodes();
    g_spriteRenderLookup = g_pGameColorLookup;
    Font_DrawText(text, g_SystemFonts[3], g_gameWidth553000 / 3 + 13, 57);
    Font_DrawText(text, g_FontId_Medium, g_gameWidth553000 / 3 + 13, 107);
    g_spriteRenderLookup = g_pShadeTable5DFE64;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, g_gameWidth553000,
                          g_gameWidth553000, g_gameHeight563C10, 8);
    position.x = 0x2c00; position.y = 0x100;
    g_spriteRenderLookup = g_pShadeTable5DFE64;
    Gfx_DrawDispatch((GfxSpriteHandle *)(uintptr_t)g_gameMouseCursorHandle, &position, NULL);
    Race_DrawLoadingProgress(0);
    Race_PresentScreen();
}

extern volatile int32_t g_variable563C18;

extern char g_sceneSurfaceFormat[16]; /* Existing writable owner at VA004989FC. */
typedef struct RaceStage3NativeFrame {
    uint32_t saved_edi;
    char srf_path[52];
    uint32_t return_address;
} RaceStage3NativeFrame;
enum {
    RACE_STAGE3_WORD = sizeof(uint32_t),
    RACE_STAGE3_LOCAL_BYTES = sizeof(((RaceStage3NativeFrame *)0)->srf_path),
    RACE_STAGE3_PATH = offsetof(RaceStage3NativeFrame, srf_path),
    RACE_STAGE3_CLEAR_STRIDE = 4 * sizeof(uint32_t),
    RACE_STAGE3_CLEAR_BYTES = sizeof(g_variable5531D0),
    RACE_STAGE3_PHASE = 2 * sizeof(g_raceNetworkState[0]),
    RACE_STAGE3_ACTIVE_WORDS = sizeof(g_menuCarModelActiveSlots) / sizeof(g_menuCarModelActiveSlots[0]),
    RACE_STAGE3_NOTIFICATION_BYTES = 600
};
typedef char Race_Stage3NativeViews[(RACE_STAGE3_WORD == 4 && RACE_STAGE3_PHASE == 8 &&
    sizeof(RaceStage3NativeFrame) == 60 && RACE_STAGE3_LOCAL_BYTES == 52 &&
    RACE_STAGE3_PATH == 4 && offsetof(RaceStage3NativeFrame, return_address) == 56 &&
    RACE_STAGE3_ACTIVE_WORDS == 23 && sizeof(g_variable5531D0) == 176 &&
    sizeof(g_sceneSurfaceFormat) == 16 && sizeof(g_RaceTimer_P2) == 8 &&
    sizeof(g_pRaceNotifications) == 4 && sizeof(g_variable494980) == 4 &&
    sizeof(g_variable55307C) == 4 && sizeof(g_raceNetworkState) == 12 &&
    sizeof(g_variable563C18) == 4 && sizeof(g_raceExitFlag563D88) == 4 &&
    sizeof(g_gameNetworkEventCode) == 4 && sizeof(g_gameQuittingPlayerIndex) == 4 &&
    sizeof(g_gameHostQuitFlag) == 4 && sizeof(g_gameHostRestartFlag) == 4 &&
    sizeof(g_cdAudioMediaPresent) == 4 && sizeof(g_CurrentCdTrackNumber) == 4) ? 1 : -1];

/*
 * @original Race_LoadStage3 (IGN_WIN.EXE @ 0x00418C40, race.c)
 * @fidelity EXACT
 * Native call/publication schedule and 52-byte path frame. Complete-owner C
 * controls reorder the live mode/phase reads or split the accounting update;
 * mixed C/assembly forces an EBP frame. See windows_race_load_stage3.md.
 */
__declspec(naked)
void Race_LoadStage3(void)
{
    __asm {
        sub esp, RACE_STAGE3_LOCAL_BYTES
        push edi
        call sub_004356D0
        call sub_00414E40
        push 75
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        mov eax, offset g_variable5531D0
        xor ecx, ecx
race_stage3_clear:
        mov [eax], ecx
        add eax, RACE_STAGE3_CLEAR_STRIDE
        cmp eax, offset g_variable5531D0 + RACE_STAGE3_CLEAR_BYTES
        mov [eax - 3 * RACE_STAGE3_WORD], ecx
        mov [eax - 2 * RACE_STAGE3_WORD], ecx
        mov [eax - RACE_STAGE3_WORD], ecx
        jb race_stage3_clear
        call sub_0041CD70
        push 78
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        call Race_InitHudAssets
        push 81
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        call sub_0041FE60
        push 84
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        call sub_00420090
        push 90
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        call sub_00420240
        push 95
        call sub_00418A60
        lea eax, [esp + RACE_STAGE3_PATH + RACE_STAGE3_WORD]
        add esp, RACE_STAGE3_WORD
        push offset g_variable552F40
        push offset g_variable553790
        push offset g_sceneSurfaceFormat
        push eax
        call sprintf
        lea ecx, [esp + RACE_STAGE3_PATH + 4 * RACE_STAGE3_WORD]
        add esp, 4 * RACE_STAGE3_WORD
        mov eax, g_lisaSpatialObjects
        push eax
        push ecx
        call Menu_LoadSpatialGrid
        add esp, 2 * RACE_STAGE3_WORD
        push 100
        call sub_00418A60
        add esp, RACE_STAGE3_WORD
        call Race_ConfigureScreenResolution
        push RACE_STAGE3_NOTIFICATION_BYTES
        mov ecx, g_variable55307C
        push ecx
        call Mem_Calloc
        add esp, 2 * RACE_STAGE3_WORD
        mov g_pRaceNotifications, eax
        add dword ptr [g_variable494980], RACE_STAGE3_NOTIFICATION_BYTES
        test eax, eax
        jne race_stage3_allocated
        call Mem_FatalOutOfMemory
race_stage3_allocated:
        xor eax, eax
        mov ecx, dword ptr [g_raceNetworkState]
        mov g_variable563C18, eax
        mov g_raceExitFlag563D88, eax
        cmp ecx, 2
        je race_stage3_multiplayer
        mov edi, offset g_menuCarModelActiveSlots
        mov ecx, RACE_STAGE3_ACTIVE_WORDS
        mov dword ptr [g_raceNetworkState + RACE_STAGE3_PHASE], 2
        /* Original REP inherits DF; no CLD is inserted. */
        rep stosd
        jmp race_stage3_mode_ready
race_stage3_multiplayer:
        mov dword ptr [g_raceNetworkState + RACE_STAGE3_PHASE], 4
        xor eax, eax
        mov dword ptr [g_RaceTimer_P2], eax
        mov dword ptr [g_RaceTimer_P2 + RACE_STAGE3_WORD], eax
race_stage3_mode_ready:
        xor eax, eax
        mov ecx, dword ptr [g_raceNetworkState + RACE_STAGE3_PHASE]
        mov g_gameNetworkEventCode, eax
        mov g_gameQuittingPlayerIndex, eax
        mov g_gameHostQuitFlag, eax
        mov g_gameHostRestartFlag, eax
        cmp ecx, 4
        jne race_stage3_timer
        call Audio_CheckCDMediaPresent
        mov eax, g_cdAudioMediaPresent
        cmp eax, 1
        jne race_stage3_timer
        call Audio_InitCDTracks
        mov eax, g_CurrentCdTrackNumber
        push eax
        call Audio_PlayCDTrack
        add esp, RACE_STAGE3_WORD
race_stage3_timer:
        call Timer_GetDeltaTime
        fstp st(0)
        call sub_0041F8F0
        pop edi
        add esp, RACE_STAGE3_LOCAL_BYTES
        ret
    }
}

extern uint32_t * volatile g_pActivePLC;        /* VA 0x0054F9CC */
extern uint32_t * volatile g_pActiveMSH;           /* VA 0x00525E60 */
extern uint32_t * volatile g_pCarsMSH;             /* VA 0x00527F34, shared PE zero region */
extern int32_t * volatile g_TrackSegmentTable;  /* VA 0x00552E40 */

/*
 * @original Race_InitTrackSegments (IGN_WIN.EXE @ 0x0041B360, race.c)
 * @fidelity EXACT
 */
/* Pinned VC4.2 moves the first table load past the offset increment in C.
 * The original reads both live pointers before advancing either offset.
 * See docs/ghidra/windows_race_init_track_segments.md. */
__declspec(naked)
void Race_InitTrackSegments(void)
{
    enum {
        segment_bytes = 3 * sizeof(uint32_t),
        placement_bytes = 5 * sizeof(uint32_t),
        packed_offset = 2 * sizeof(uint32_t),
        surface_offset = sizeof(uint32_t),
        curve_offset = 2 * sizeof(uint32_t),
        retained_mask = 0x0fff
    };
    __asm {
        push ebx
        mov eax, g_pActivePLC
        push esi
        push edi
        push ebp
        mov ecx, [eax]
        lea eax, [ecx+ecx*2]
        mov ecx, g_variable55307C
        shl eax, 2
        xor esi, esi
        push eax
        push ecx
        call Mem_Calloc
        mov g_TrackSegmentTable, eax
        mov eax, g_pActivePLC
        add esp, 8
        xor edx, edx
        cmp [eax], edx
        jle segments_done

        xor ecx, ecx
        mov edi, retained_mask
    segment:
        mov eax, g_pActivePLC
        mov ebp, g_TrackSegmentTable
        add ecx, segment_bytes
        add edx, placement_bytes
        inc esi
        mov ebx, [eax+edx+packed_offset-placement_bytes]

        /* Unpack the flag nibble and two upper bytes into three DWORDs. */
        mov eax, ebx
        and eax, 0f000h
        shr eax, 12
        mov [ebp+ecx-segment_bytes], eax
        mov eax, ebx
        shr ebx, 24
        and eax, 0ff0000h
        shr eax, 16
        mov ebp, g_TrackSegmentTable
        mov [ebp+ecx+surface_offset-segment_bytes], eax
        mov ebp, g_TrackSegmentTable
        mov [ebp+ecx+curve_offset-segment_bytes], ebx

        /* Mask the live PLC word after the stores, which can alias it. */
        mov eax, g_pActivePLC
        and [eax+edx+packed_offset-placement_bytes], edi
        mov eax, g_pActivePLC
        cmp [eax], esi
        jg segment
    segments_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

extern uint8_t * volatile g_variable563CF8;        /* VA 0x00563CF8 */
extern uint8_t * volatile g_pLisaTransparencyLUT;  /* VA 0x0063C5B4 */
extern uint8_t * volatile g_pLisaShadeTable63C5F4; /* VA 0x0063C5F4 */

/*
 * @original Race_InitTransparencyTable (IGN_WIN.EXE @ 0x0041B400, race.c)
 * @fidelity EXACT
 */
void Race_InitTransparencyTable(void) {
    uint8_t *raw_buf;
    uint8_t *aligned_buf;

    raw_buf = (uint8_t *)Mem_Calloc(g_variable55307C, 0x20000);
    g_variable563CF8 = raw_buf;
    /* Retain the original single memory RMW across whole-owner CPU scheduling. */
    __asm { add dword ptr [g_variable494980], 0x20000 }
    if (raw_buf == NULL) {
        Mem_FatalOutOfMemory();
        raw_buf = g_variable563CF8;
    }

    g_variable563CF8 = raw_buf;
    aligned_buf = (uint8_t *)(((uintptr_t)raw_buf + 0xFFFF) & ~(uintptr_t)0xFFFF);
    g_variable563CF8 = aligned_buf;

    Color_GenerateTransparencyTable(aligned_buf);

    /* Original41b44d preserves EAX from table generation. The C forms either
     * interleave publications or reuse EAX; this bounded exception retains both. */
    __asm {
        mov ecx, dword ptr [g_variable563CF8]
        mov edx, dword ptr [g_pShadeTable5DFE64]
        mov dword ptr [g_pLisaTransparencyLUT], ecx
        mov dword ptr [g_pLisaShadeTable63C5F4], edx
    }
}

/* Extended intermediates are now explicit x87 registers, not C long double.
 * Guard the assembler backend and the authenticated memory-operand widths.
 * All existing record size/offset assertions below remain in force. */
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Race extended arithmetic requires the pinned x86 VC4.2 assembler backend
#endif
typedef char Race_X87Double64[(sizeof(double) == 8) ? 1 : -1];
typedef char Race_X87Float32[(sizeof(float) == 4) ? 1 : -1];
typedef char Race_X87Integer32[(sizeof(int32_t) == 4) ? 1 : -1];

/* Observed readonly view at VA00479950; unused original cells are retained. */
typedef struct VehicleConfigNumericView {
    double distance40, distance48, height, value60;
    uint8_t opaque_zero20[8];
    double offset_scale, camera_reset_xz;
    uint8_t opaque_zero38[8];
} VehicleConfigNumericView;
typedef char VehicleConfigNumeric64[(sizeof(VehicleConfigNumericView)==64 && sizeof(double)==8)?1:-1];
typedef char VehicleConfigNumericFields[(offsetof(VehicleConfigNumericView,height)==16 && offsetof(VehicleConfigNumericView,opaque_zero20)==32 && offsetof(VehicleConfigNumericView,offset_scale)==40 && offsetof(VehicleConfigNumericView,camera_reset_xz)==48 && offsetof(VehicleConfigNumericView,opaque_zero38)==56)?1:-1];
const VehicleConfigNumericView g_raceVehicleConfigNumbers = {
    420.0, 450.0, 1400.0, 25.0, {0}, -0.5, 25600.0, {0}
};

/*
 * @original Race_InitVehicleConfigs (IGN_WIN.EXE @ 0x0041E740, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_vehicle_effects_native.md. */
__declspec(naked)
void Race_InitVehicleConfigs(void)
{
    /* Borrowed native stack view; no C runtime storage is allocated. */
    typedef struct VehicleConfigNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        unsigned int reserved;
        void *return_address;
    } VehicleConfigNativeFrame;
    enum {
        VC_WORD=sizeof(unsigned int),
        VC_FRAME_BYTES=offsetof(VehicleConfigNativeFrame,return_address),
        VC_LOCAL_BYTES=VC_FRAME_BYTES-4*VC_WORD,
        VC_RECORD_BYTES=sizeof(RaceVehicleConfig),
        VC_RACER_STRIDE=0x484c,
        VC_HIGH=sizeof(uint32_t),
        VC_C_POSITION_Y=offsetof(RaceVehicleConfig,position_y),
        VC_C_HEADING=offsetof(RaceVehicleConfig,heading),
        VC_C_RESET38=offsetof(RaceVehicleConfig,reset38),
        VC_C_DISTANCE40=offsetof(RaceVehicleConfig,distance40),
        VC_C_DISTANCE48=offsetof(RaceVehicleConfig,distance48),
        VC_C_DISTANCE50=offsetof(RaceVehicleConfig,distance50),
        VC_C_DISTANCE54=offsetof(RaceVehicleConfig,distance54),
        VC_C_DISTANCE58=offsetof(RaceVehicleConfig,distance58),
        VC_C_DISTANCE5C=offsetof(RaceVehicleConfig,distance5c),
        VC_C_VALUE60=offsetof(RaceVehicleConfig,value60),
        VC_C_CAMERA_X=offsetof(RaceVehicleConfig,camera_x),
        VC_C_CAMERA_Y=offsetof(RaceVehicleConfig,camera_y),
        VC_C_CAMERA_Z=offsetof(RaceVehicleConfig,camera_z),
        VC_C_HEADING_COPY=offsetof(RaceVehicleConfig,heading_copy),
        VC_C_ANGLE_COPY=offsetof(RaceVehicleConfig,angle_copy),
        VC_C_RESETC0=offsetof(RaceVehicleConfig,resetc0),
        VC_R_POSITION_X=offsetof(RaceConfigRacerView,position_x),
        VC_R_POSITION_Y=offsetof(RaceConfigRacerView,position_y),
        VC_R_POSITION_Z=offsetof(RaceConfigRacerView,position_z),
        VC_R_HEADING=offsetof(RaceConfigRacerView,heading),
        VC_R_ANGLE=offsetof(RaceConfigRacerView,angle)
    };
    typedef char VehicleConfigNativeFrameSize[(sizeof(VehicleConfigNativeFrame)==24)?1:-1];
    typedef char VehicleConfigNativeFrameFrame[(VC_WORD==4 && VC_FRAME_BYTES==20 && VC_LOCAL_BYTES==4)?1:-1];
    typedef char VehicleConfigNativeFrameViews[(VC_RECORD_BYTES==200 && VC_RACER_STRIDE==0x484c && VC_HIGH==4 && sizeof(RaceConfigDouble)==8 && sizeof(double)==8 && sizeof(g_CameraPosX)==8 && sizeof(g_CameraPosY)==8 && sizeof(g_CameraPosZ)==8 && sizeof(g_CameraAngleX)==8 && sizeof(g_CameraAngleY)==8 && sizeof(g_CameraAngleZ)==8)?1:-1];
    __asm {
        sub esp, VC_LOCAL_BYTES
        mov eax, dword ptr [g_NumRacers]
        push ebx
        lea ecx, [eax + eax*4]
        push esi
        push edi
        push ebp
        lea eax, [ecx + ecx*4]
        shl eax, 3
        mov ecx, dword ptr [g_variable55307C]
        push eax
        push ecx
        call Mem_Calloc
        add esp, 8
        mov ecx, dword ptr [g_NumRacers]
        mov ebx, dword ptr [g_variable494980]
        mov dword ptr [g_pVehicleConfigs], eax
        lea edx, [ecx + ecx*4]
        mov ebp, dword ptr [g_pVehicleConfigs]
        test ebp, ebp
        lea eax, [edx + edx*4]
        lea ebx, [ebx + eax*8]
        mov dword ptr [g_variable494980], ebx
        jne short vc_allocated
        call Mem_FatalOutOfMemory
vc_allocated:
        xor esi, esi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, esi
        jle vc_camera_reset
        xor edx, edx
        xor ecx, ecx
        xor edi, edi
vc_config_loop:
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_DISTANCE50], 0x190
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_DISTANCE54], 0x190
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_DISTANCE40], edi
        mov dword ptr [eax + ecx + VC_C_DISTANCE40 + VC_HIGH], 0x407a4000
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_DISTANCE48], edi
        mov dword ptr [eax + ecx + VC_C_DISTANCE48 + VC_HIGH], 0x407c2000
        mov ebx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [g_pVehicleConfigs]
        fld qword ptr [ebx + edx + VC_R_POSITION_Y]
        fadd qword ptr [g_raceVehicleConfigNumbers.height]
        fstp qword ptr [eax + ecx + VC_C_POSITION_Y]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_pVehicleConfigs]
        mov ebp, dword ptr [eax + edx + VC_R_HEADING + VC_HIGH]
        mov dword ptr [ebx + ecx + VC_C_HEADING + VC_HIGH], ebp
        mov eax, dword ptr [eax + edx + VC_R_HEADING]
        mov dword ptr [ebx + ecx + VC_C_HEADING], eax
        mov ebx, dword ptr [g_pVehicleConfigs]
        mov dword ptr [ebx + ecx + VC_C_DISTANCE58], 0xc8
        mov ebx, dword ptr [g_pVehicleConfigs]
        mov dword ptr [ebx + ecx + VC_C_DISTANCE5C], 0xa4
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_VALUE60], edi
        mov dword ptr [eax + ecx + VC_C_VALUE60 + VC_HIGH], 0x40390000
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_RESET38], edi
        mov dword ptr [eax + ecx + VC_C_RESET38 + VC_HIGH], edi
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [eax + ecx + VC_C_RESETC0], edi
        mov dword ptr [eax + ecx + VC_C_RESETC0 + VC_HIGH], edi
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_pVehicleConfigs]
        add ebx, ecx
        fild dword ptr [ebx + VC_C_DISTANCE54]
        fld qword ptr [ebx + VC_C_HEADING]
        fcos
        mov ebp, dword ptr [ebx + VC_C_DISTANCE54]
        fmulp st(1), st(0)
        fmul qword ptr [g_raceVehicleConfigNumbers.offset_scale]
        fadd qword ptr [eax + edx + VC_R_POSITION_X]
        fstp qword ptr [ebx + VC_C_CAMERA_X]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_pVehicleConfigs]
        mov ebp, dword ptr [eax + edx + VC_R_POSITION_Y + VC_HIGH]
        mov dword ptr [ebx + ecx + VC_C_CAMERA_Y + VC_HIGH], ebp
        mov eax, dword ptr [eax + edx + VC_R_POSITION_Y]
        mov dword ptr [ebx + ecx + VC_C_CAMERA_Y], eax
        mov ebp, dword ptr [g_pVehicleConfigs]
        fild dword ptr [ebp + ecx + VC_C_DISTANCE54]
        fld qword ptr [ebp + ecx + VC_C_HEADING]
        fsin
        lea ebx, [ebp + ecx]
        mov ebp, dword ptr [g_pGameRacerStates]
        fmulp st(1), st(0)
        fmul qword ptr [g_raceVehicleConfigNumbers.offset_scale]
        fadd qword ptr [ebp + edx + VC_R_POSITION_Z]
        fstp qword ptr [ebx + VC_C_CAMERA_Z]
        mov ebp, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebp + edx + VC_R_HEADING + VC_HIGH]
        mov ebx, dword ptr [g_pVehicleConfigs]
        add edx, VC_RACER_STRIDE
        add ecx, VC_RECORD_BYTES
        inc esi
        mov dword ptr [ebx + ecx + VC_C_HEADING_COPY + VC_HIGH - VC_RECORD_BYTES], eax
        mov ebp, dword ptr [ebp + edx + VC_R_HEADING - VC_RACER_STRIDE]
        mov dword ptr [ebx + ecx + VC_C_HEADING_COPY - VC_RECORD_BYTES], ebp
        mov ebp, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_pVehicleConfigs]
        mov eax, dword ptr [ebp + edx + VC_R_ANGLE + VC_HIGH - VC_RACER_STRIDE]
        mov dword ptr [ebx + ecx + VC_C_ANGLE_COPY + VC_HIGH - VC_RECORD_BYTES], eax
        mov ebp, dword ptr [ebp + edx + VC_R_ANGLE - VC_RACER_STRIDE]
        mov dword ptr [ebx + ecx + VC_C_ANGLE_COPY - VC_RECORD_BYTES], ebp
        cmp dword ptr [g_NumRacers], esi
        jg vc_config_loop
vc_camera_reset:
        xor eax, eax
        mov ecx, 0x40d90000
        mov dword ptr [g_CameraPosX], eax
        mov dword ptr [g_CameraPosY], eax
        mov dword ptr [g_CameraPosX + VC_HIGH], ecx
        mov dword ptr [g_CameraPosY + VC_HIGH], eax
        mov dword ptr [g_CameraPosZ], eax
        mov dword ptr [g_CameraAngleX], eax
        mov dword ptr [g_CameraPosZ + VC_HIGH], ecx
        mov dword ptr [g_CameraAngleX + VC_HIGH], eax
        pop ebp
        mov dword ptr [g_CameraAngleY], eax
        pop edi
        mov dword ptr [g_CameraAngleY + VC_HIGH], eax
        pop esi
        mov dword ptr [g_CameraAngleZ], eax
        pop ebx
        mov dword ptr [g_CameraAngleZ + VC_HIGH], eax
        add esp, VC_LOCAL_BYTES
        mov dword ptr [g_variable5532B0], eax
        ret
    }
}

/* The geometry stride and count follow the Windows skid-mark producer. */
typedef char RaceSkidGeometryStride[(sizeof(RaceSkidGeometryRecord) == 0xc4) ? 1 : -1];
typedef char RaceSkidDescriptorStride[(sizeof(LisaObjectDescriptor) == 0x20) ? 1 : -1];
extern RaceSkidGeometryRecord g_skidGeometryRecords[700]; /* VA 0x005DFE70 */
extern LisaObjectDescriptor * volatile g_pSkidObjectDescriptors; /* VA 0x00563CEC */
char g_skidObjectLimitMessage[] = "Maximum of objects reached!\n";
extern char g_sceneWorldError[]; /* Same writable message as the scene initializer. */
extern volatile int32_t g_skidObjectCursor; /* VA 0x005532F0 */

/*
 * @original Race_InitSkidObjects (IGN_WIN.EXE @ 0x0041CE20, original source unknown)
 * @fidelity EXACT
 */
void Race_InitSkidObjects(void)
{
    int32_t offset;
    LisaObjectDescriptor *descriptors;
    descriptors = (LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, 0x5780u);
    g_pSkidObjectDescriptors = descriptors;
    __asm { add dword ptr [g_variable494980], 0x5780 }
    if (descriptors == NULL) {
        Mem_FatalOutOfMemory();
    }
    for (offset = 0; offset < 0x5780; offset += 0x20) {
        if (Lisa_CreateDynamicObject(
                (LisaObjectDescriptor *)((uint8_t *)g_pSkidObjectDescriptors + offset),
                &g_skidGeometryRecords[0].mesh,
                NULL, 0, 0, 0xffffffffu, 0) == -1) {
            Log_Printf(g_skidObjectLimitMessage);
            exit(1);
        }
    }
    g_skidObjectCursor = 0;
}

/* Shared Windows scenery records; remaining fields retain legacy names only. */
typedef char RaceSceneryParticleStride[(sizeof(SceneryParticle) == 0x64) ? 1 : -1];
typedef char RaceSceneryGeometryStride[(sizeof(RaceSceneryGeometryRecord) == 0x320) ? 1 : -1];
extern SceneryParticle g_SceneryParticles[200]; /* VA 0x005DB040 */
extern RaceSceneryGeometryRecord g_sceneryGeometryRecords[200]; /* VA 0x00528800 */
extern LisaObjectDescriptor * volatile g_pSceneryObjectDescriptors; /* VA 0x0054F994 */

/*
 * @original Race_InitSceneryObjects (IGN_WIN.EXE @ 0x0041CD70, original source unknown)
 * @fidelity EXACT
 */
void Race_InitSceneryObjects(void)
{
    enum {
        DESCRIPTOR_STRIDE = sizeof(LisaObjectDescriptor),
        GEOMETRY_STRIDE = sizeof(RaceSceneryGeometryRecord),
        PARTICLE_STRIDE = sizeof(SceneryParticle),
        PARTICLE_BYTES = sizeof(g_SceneryParticles)
    };
    LisaObjectDescriptor *descriptors;
    Race_InitSkidObjects();
    descriptors = (LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, 0x1900u);
    g_pSceneryObjectDescriptors = descriptors;
    __asm { add dword ptr [g_variable494980], 0x1900 }
    if (descriptors == NULL) {
        Mem_FatalOutOfMemory();
    }
    /* VC4.2 hoists zero into EBP in the C loop. Preserve the three native
     * cursors and the particle store between the argument pushes. */
    __asm {
        xor ebx, ebx
        mov edi, offset g_sceneryGeometryRecords
        mov esi, offset g_SceneryParticles
    scenery_next_descriptor:
        push 0
        mov eax, g_pSceneryObjectDescriptors
        push -1
        add eax, ebx
        push 0
        mov dword ptr [esi], 0
        push 0
        push 1
        push edi
        push eax
        call Lisa_CreateDynamicObject
        add esp, 28
        cmp eax, -1
        jne scenery_check_array
        push offset g_sceneWorldError
        call Log_Printf
        add esp, 4
        push 1
        call exit
        add esp, 4
    scenery_check_array:
        mov eax, g_pSceneryObjectDescriptors
        test eax, eax
        jne scenery_advance
        call Mem_FatalOutOfMemory
    scenery_advance:
        add ebx, DESCRIPTOR_STRIDE
        add edi, GEOMETRY_STRIDE
        add esi, PARTICLE_STRIDE
        cmp esi, offset g_SceneryParticles + PARTICLE_BYTES
        jb scenery_next_descriptor
    }
    sub_0041CEA0();
}

/* Windows spatial sound state, shared with the eventual migrated FX owner. */
extern int32_t g_CurrentTrackIndex; /* VA 0x00552FC4; menu-owned */
extern int32_t g_CinematicCameraAngleState; /* VA 0x00563D20 */
float g_TrackFlybyCameras[105] = { /* VA 0x00498538; seven tracks, three 5-float records */
    27271.0f, 1380.0f, 24168.0f, 1.0f, 1.71000004f,
    25496.0f, 685.0f, 29226.0f, 0.74000001f, 4.67000008f,
    20893.0f, 930.0f, 21161.0f, 0.860000014f, 0.460000008f,
    25763.0f, 2415.0f, 25466.0f, 1.09000003f, 3.95000005f,
    25467.0f, 580.0f, 28550.0f, 0.639999986f, 4.51999998f,
    27824.0f, 930.0f, 23659.0f, 0.810000002f, 5.86999989f,
    29574.0f, -396.0f, 24628.0f, 1.10000002f, 0.810000002f,
    30184.0f, -397.0f, 21494.0f, 0.949999988f, 5.84000015f,
    23627.0f, -745.0f, 29066.0f, 0.819999993f, 4.9000001f,
    19066.0f, 895.0f, 25362.0f, 0.949999988f, 2.42000008f,
    25317.0f, 1035.0f, 21688.0f, 1.05999994f, 4.88000011f,
    27566.0f, -220.0f, 32713.0f, 0.75999999f, 3.17000008f,
    25187.0f, 245.0f, 24708.0f, 0.939999998f, 0.270000011f,
    29237.0f, 155.0f, 23979.0f, 0.910000026f, 5.11000013f,
    23877.0f, 1265.0f, 20036.0f, 1.02999997f, 2.3499999f,
    26833.0f, 290.0f, 27697.0f, 0.779999971f, 0.280000001f,
    21149.0f, 660.0f, 26885.0f, 0.870000005f, 0.409999996f,
    19892.0f, 190.0f, 24149.0f, 0.75f, 5.03999996f,
    26307.0f, 510.0f, 28597.0f, 0.879999995f, 4.71000004f,
    29128.0f, 160.0f, 25507.0f, 0.649999976f, 0.74000001f,
    21943.0f, 475.0f, 24885.0f, 0.839999974f, 6.11999989f,
};
extern volatile SoundRequest g_raceSpatialSoundRequest; /* VA 0x005532D0 */

typedef union RaceSpatialDouble {
    double value;
    uint32_t words[2];
} RaceSpatialDouble;
typedef char RaceSpatialDouble64[(sizeof(RaceSpatialDouble) == 8) ? 1 : -1];

#define RACE_SPATIAL_FACTOR(DX, DZ, OUT, TAG) do { \
    __asm { \
        __asm fld qword ptr DX \
        __asm fmul qword ptr DX \
        __asm fld qword ptr DZ \
        __asm fmul qword ptr DZ \
        __asm faddp st(1), st(0) \
        __asm fcom kSpatialZero \
        __asm fstp qword ptr DX \
        __asm fnstsw ax \
        __asm test ah, 40h \
        __asm jnz TAG##_zero \
        __asm fld qword ptr DX \
        __asm fsqrt \
        __asm fsubr kSpatialRadius \
        __asm jmp TAG##_scale \
        __asm TAG##_zero: \
        __asm fld kSpatialRadius \
        __asm fsub qword ptr DX \
        __asm TAG##_scale: \
        __asm fmul kSpatialAttenuation \
        __asm fstp qword ptr OUT \
    } \
} while (0)
/* @original Race_PlaySpatialSound (IGN_WIN.EXE @ 0x0043E710, original source unknown)
 * @fidelity EXACT
 */
int32_t Race_PlaySpatialSound(int32_t bank, int32_t group, int32_t sample,
    int32_t loops, int32_t volume, int32_t frequency, int32_t priority,
    float source_x, float source_z)
{
    static const double kSpatialZero = 0.0;
    static const volatile double kSpatialDistanceScale = 0.8;
    static const double kSpatialRadius = 1500.0;
    static const volatile double kSpatialAttenuation = 0.0006666666666666666;
    volatile RaceSpatialDouble delta_x, delta_z, factor;
    volatile uint8_t *racer;
    int cinematic = 0;
    int32_t converted;

    if (g_RaceTimer >= 120.0) {
        if (g_IsSplitScreen == 0) {
            racer = g_pGameRacerStates;
            if (*(volatile int32_t *)(void *)(racer + 0x528) == 1) {
                cinematic = 1;
            }
        }
        if (!cinematic && g_IsSplitScreen == 1) {
            racer = g_pGameRacerStates;
            if (*(volatile int32_t *)(void *)(racer + 0x528) == 1 &&
                *(volatile int32_t *)(void *)(racer + 0x4d74) == 1) {
                cinematic = 1;
            }
        }
    }
    if (cinematic) {
        __asm {
            fld source_x
            mov eax, g_CurrentTrackIndex
            mov ecx, g_CinematicCameraAngleState
            lea eax, [eax + eax*2]
            fld source_z
            add eax, ecx
            shl eax, 2
            fsub dword ptr [g_TrackFlybyCameras + eax + eax*4 + 8]
            fxch st(1)
            fsub dword ptr [g_TrackFlybyCameras + eax + eax*4]
            fabs
            fstp qword ptr delta_x
            fabs
            fstp qword ptr delta_z
        }
    } else {
        __asm {
            mov eax, g_leaderVehicle4949A4
            fld source_x
            imul eax, eax, 484Ch
            fld source_z
            mov ecx, g_pGameRacerStates
            fsub qword ptr [ecx + eax + 10h]
            fxch st(1)
            fsub qword ptr [ecx + eax]
            fabs
            fstp qword ptr delta_x
            fabs
            fstp qword ptr delta_z
        }
    }
    if ((delta_x.words[0] | (delta_x.words[1] & 0x7fffffffu) |
         delta_z.words[0] | (delta_z.words[1] & 0x7fffffffu)) != 0) {
        __asm {
            fld qword ptr delta_x
            fmul kSpatialDistanceScale
            fld qword ptr delta_z
            fmul kSpatialDistanceScale
            fxch st(1)
            fstp qword ptr delta_x
            fstp qword ptr delta_z
        }
    }
    RACE_SPATIAL_FACTOR(delta_x, delta_z, factor, race_first);
    __asm {
        fldz
        fcomp qword ptr factor
        fnstsw ax
        test ah, 41h
        jnz race_keep_factor
        xor eax, eax
        mov dword ptr factor, eax
        mov dword ptr factor + 4, eax
    race_keep_factor:
    }
    if (g_IsSplitScreen == 1 && g_SplitScreenMode == 0) {
        __asm {
            fld source_x
            fld source_z
            mov eax, g_pGameRacerStates
            fsub qword ptr [eax + 485Ch]
            fxch st(1)
            fsub qword ptr [eax + 484Ch]
            fxch st(1)
            fabs
            fxch st(1)
            fabs
            fxch st(1)
            fstp qword ptr delta_z
            fstp qword ptr delta_x
        }
        if ((delta_x.words[0] | (delta_x.words[1] & 0x7fffffffu) |
             delta_z.words[0] | (delta_z.words[1] & 0x7fffffffu)) != 0) {
            __asm {
                fld qword ptr delta_x
                fmul kSpatialDistanceScale
                fld qword ptr delta_z
                fmul kSpatialDistanceScale
                fxch st(1)
                fstp qword ptr delta_x
                fstp qword ptr delta_z
            }
        }
        /* The original reuses the X-distance slot for the second factor. */
        RACE_SPATIAL_FACTOR(delta_x, delta_z, delta_x, race_second);
        __asm {
            fld qword ptr factor
            fcomp qword ptr delta_x
            fnstsw ax
            test ah, 1
            jz race_keep_first_factor
            mov eax, dword ptr delta_x + 4
            mov ecx, dword ptr delta_x
            mov dword ptr factor + 4, eax
            mov dword ptr factor, ecx
        race_keep_first_factor:
        }
    }
    __asm fild volume
    g_raceSpatialSoundRequest.bank_index = bank;
    __asm fmul qword ptr factor
    g_raceSpatialSoundRequest.group_index = group;
    g_raceSpatialSoundRequest.sample_index = sample;
    g_raceSpatialSoundRequest.loop_remaining = loops;
    converted = (int32_t)_ftol();
    g_raceSpatialSoundRequest.volume = converted;
    g_raceSpatialSoundRequest.frequency = frequency;
    g_raceSpatialSoundRequest.priority_bias = priority;
    return Audio_PlaySoundRequest((const SoundRequest *)(const void *)&g_raceSpatialSoundRequest);
}
#undef RACE_SPATIAL_FACTOR

/* Track results are shared with the yet-unmigrated results and settings code. */
extern volatile uint32_t g_raceTrackBestTimeWords[2]; /* VA 0x0054F9B0 */

/*
 * @original Race_ResetRacerTiming (IGN_WIN.EXE @ 0x0041F8F0, original source unknown)
 * @fidelity EXACT
 */
/* The best time is copied high word first. Reload the racer base for each
 * pair of stores. See docs/ghidra/windows_race_racer_reset.md. */
__declspec(naked)
void Race_ResetRacerTiming(void)
{
    enum {
        best_low = offsetof(MenuPersistentSettings, track_records) +
                   sizeof(MenuTrackRecord) + offsetof(MenuTrackRecord, times),
        best_high = best_low + sizeof(uint32_t),
        racer_stride = 0x484c,
        snapshot = offsetof(RaceStandingFields, race_time_snapshot_low) - racer_stride,
        timing_first = 0x3b4 - racer_stride,
        split_bytes = sizeof(double),
        split_first = 0x3bc - racer_stride
    };
    __asm {
        push ebx
        xor edx, edx
        push esi
        mov eax, g_NumRacers
        push edi
        cmp eax, edx
        push ebp
        jle publish_timestamp
        xor ecx, ecx
        xor esi, esi
    reset_racer:
        mov eax, g_CurrentTrackIndex
        add ecx, racer_stride
        shl eax, 3
        inc edx
        lea eax, [eax+eax*2]
        mov edi, dword ptr g_gameSavedSettings[eax+eax*4+best_high]
        mov ebx, dword ptr g_gameSavedSettings[eax+eax*4+best_low]
        mov eax, g_pGameRacerStates
        mov dword ptr g_raceTrackBestTimeWords+4, edi
        mov dword ptr g_raceTrackBestTimeWords, ebx
        mov [eax+ecx*1+timing_first], esi
        mov [eax+ecx*1+timing_first+4], esi
        mov eax, g_pGameRacerStates
        mov [eax+ecx*1+snapshot], esi
        mov [eax+ecx*1+snapshot+4], esi
        mov eax, g_pGameRacerStates
        mov [eax+ecx*1+split_first], esi
        mov [eax+ecx*1+split_first+4], esi
        mov eax, g_pGameRacerStates
        mov [eax+ecx*1+split_first+split_bytes], esi
        mov [eax+ecx*1+split_first+split_bytes+4], esi
        mov eax, g_pGameRacerStates
        mov [eax+ecx*1+split_first+2*split_bytes], esi
        mov [eax+ecx*1+split_first+2*split_bytes+4], esi
        cmp g_NumRacers, edx
        jg reset_racer
    publish_timestamp:
        mov eax, g_nativeLastFrameTime
        pop ebp
        pop edi
        mov g_racePauseElapsedMilliseconds, eax
        pop esi
        pop ebx
        ret
    }
}

/* Authenticated shared cells for scene construction and vehicle-object updates.
 * See windows_race_dynamic_object_state.md; mesh backing extents remain pending.
 * Later reconstructed producers/consumers must reuse these definitions. */
#include "race_object_state.h"
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile LisaObjectDescriptor * volatile g_pRaceWheelDescriptors552FBC;
extern volatile LisaObjectDescriptor * volatile g_pRaceModel7Descriptors552F70;
extern volatile LisaObjectDescriptor * volatile g_pRaceShadowDescriptors552F20;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern volatile int32_t g_raceObjectUpdateSuppression54F930;
typedef char RaceObjectStatePointer4[(sizeof(g_pRaceCarDescriptors5DB02C) == 4) ? 1 : -1];
typedef char RaceObjectStateFlag4[(sizeof(g_raceObjectUpdateSuppression54F930) == 4) ? 1 : -1];
typedef char RaceObjectStateDescriptor32[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];

/* Shared result-choice word: writes4396DC/4397E5/4398FC/439A0C/439A80. */
extern volatile int32_t g_raceResultsSelection563D68; /* VA0x00563D68 */

#include <string.h>

/* Original cells hold offsets during sizing, then aligned addresses. */
extern volatile uint32_t g_raceTrackTextureBytes54F974; /* VA0054F974 */
extern uint8_t * volatile g_raceTrackTexture5530F0; /* VA005530F0 */
extern uint8_t * volatile g_raceCarsTexture5530F4; /* VA005530F4 */
extern uint8_t * volatile g_raceDivSpriteTexture5530F8; /* VA005530F8 */
extern uint8_t * volatile g_raceLightTexture5530FC; /* VA005530FC */
extern uint8_t * volatile g_raceSmokeTexture553100; /* VA00553100 */
extern uint8_t * volatile g_raceDarkSmokeTexture553104; /* VA00553104 */
extern uint8_t * volatile g_raceBoomTexture553108; /* VA00553108 */
extern uint8_t * volatile g_raceExSmokeTexture55310C; /* VA0055310C */
extern uint8_t * volatile g_raceTextureEnd553110; /* VA00553110 */

/* @original sub_00419D10 (IGN_WIN.EXE @ 0x00419D10, original source unknown)
 * @fidelity EXACT
 * Semantic identity: Texture_LoadAllPages. Two-pass, 64KB-aligned texture load.
 */
void sub_00419D10(void)
{
    char path[52];
    char name[52];
    uint32_t track_size, cars_size, light_size, smoke_size;
    uint32_t dark_size, boom_size, ex_size, div_size;
    uint32_t total, bytes, accounted;
    /* Keep pool, returned base and alignment accesses in original publication order. */
    volatile uint32_t aligned;
    uint32_t cars, div, light, smoke, dark, boom, ex, end;
    int file;
    volatile int pool;
    uint8_t * volatile allocated;

#define TEXTURE_SIZE_OPEN() do { \
    file = _open(path, 0x8000); \
    if (file < 0) { \
        /* Original sizing failures pass the path consumed by %s. */ \
        Log_Printf("Error while trying to read %s\n", path); exit(1); \
    } \
} while (0)
#define TEXTURE_GENERAL_PATH(asset) do { \
    strcpy(path, g_raceGeneralAssetDirectory); strcpy(name, asset); \
    strcat(path, name); strcat(path, ".TEX"); \
} while (0)
#define TEXTURE_SIZE_GENERAL(asset, target, length) do { \
    TEXTURE_GENERAL_PATH(asset); TEXTURE_SIZE_OPEN(); \
    target = (uint8_t *)(uintptr_t)total; \
    bytes = (uint32_t)_filelength(file); \
    total += (bytes + 0xffffu) & 0xffff0000u; \
    length = (uint32_t)_filelength(file); \
    (void)_close(file); \
} while (0)
#define TEXTURE_READ() do { \
    file = _open(path, 0x8000); \
    if (file < 0) { \
        Log_Printf("Error while trying to read %s\n", path); exit(1); \
    } \
} while (0)
#define TEXTURE_READ_GENERAL(asset, target, length) do { \
    TEXTURE_GENERAL_PATH(asset); TEXTURE_READ(); \
    (void)_read(file, target, length); (void)_close(file); \
} while (0)

    sprintf(path, "LEVELS\\%s%s.TEX", g_variable553790, g_variable552F40);
    TEXTURE_SIZE_OPEN();
    bytes = (uint32_t)_filelength(file);
    total = (bytes + 0xffffu) & 0xffff0000u;
    g_raceTrackTextureBytes54F974 = total;
    track_size = total;
    (void)_close(file);

    /* The original sizing path has an additional separator. */
    sprintf(path, "%s\\CARS.TEX", g_raceCarAssetDirectory);
    TEXTURE_SIZE_OPEN();
    g_raceCarsTexture5530F4 = (uint8_t *)(uintptr_t)total;
    bytes = (uint32_t)_filelength(file);
    total += (bytes + 0xffffu) & 0xffff0000u;
    cars_size = (uint32_t)_filelength(file);
    (void)_close(file);
    TEXTURE_SIZE_GENERAL(g_raceLightTextureName, g_raceLightTexture5530FC, light_size);
    TEXTURE_SIZE_GENERAL(g_raceSmokeTextureName, g_raceSmokeTexture553100, smoke_size);
    TEXTURE_SIZE_GENERAL(g_raceDarkSmokeTextureName, g_raceDarkSmokeTexture553104, dark_size);
    TEXTURE_SIZE_GENERAL(g_raceBoomTextureName, g_raceBoomTexture553108, boom_size);
    TEXTURE_SIZE_GENERAL(g_raceExhaustTextureName, g_raceExSmokeTexture55310C, ex_size);
    TEXTURE_SIZE_GENERAL(g_raceDivSpriteTextureName, g_raceDivSpriteTexture5530F8, div_size);

    bytes = total + 0x1ffffu;
    pool = g_variable55307C;
    g_raceTextureEnd553110 = (uint8_t *)(uintptr_t)total;
    allocated = (uint8_t *)Mem_Calloc(pool, bytes);
    accounted = (uint32_t)RACE_LIVE_ALLOCATION_BYTES;
    g_raceTrackTexture5530F0 = allocated;
    allocated = g_raceTrackTexture5530F0;
    accounted += bytes;
    RACE_LIVE_ALLOCATION_BYTES = (int32_t)accounted;
    if (allocated == NULL) Mem_FatalOutOfMemory();

    aligned = (uint32_t)(uintptr_t)g_raceTrackTexture5530F0;
    cars = (uint32_t)(uintptr_t)g_raceCarsTexture5530F4;
    aligned = (aligned + 0xffffu) & 0xffff0000u;
    div = (uint32_t)(uintptr_t)g_raceDivSpriteTexture5530F8;
    light = (uint32_t)(uintptr_t)g_raceLightTexture5530FC;
    cars += aligned; div += aligned; light += aligned;
    smoke = (uint32_t)(uintptr_t)g_raceSmokeTexture553100;
    smoke += aligned;
    g_raceTrackTexture5530F0 = (uint8_t *)(uintptr_t)aligned;
    dark = (uint32_t)(uintptr_t)g_raceDarkSmokeTexture553104;
    g_raceCarsTexture5530F4 = (uint8_t *)(uintptr_t)cars;
    dark += aligned;
    boom = (uint32_t)(uintptr_t)g_raceBoomTexture553108;
    boom += aligned;
    g_raceDivSpriteTexture5530F8 = (uint8_t *)(uintptr_t)div;
    ex = (uint32_t)(uintptr_t)g_raceExSmokeTexture55310C;
    g_raceLightTexture5530FC = (uint8_t *)(uintptr_t)light;
    ex += aligned;
    g_raceSmokeTexture553100 = (uint8_t *)(uintptr_t)smoke;
    g_raceDarkSmokeTexture553104 = (uint8_t *)(uintptr_t)dark;
    g_raceBoomTexture553108 = (uint8_t *)(uintptr_t)boom;
    end = (uint32_t)(uintptr_t)g_raceTextureEnd553110;
    end += aligned;
    g_raceExSmokeTexture55310C = (uint8_t *)(uintptr_t)ex;
    g_raceTextureEnd553110 = (uint8_t *)(uintptr_t)end;

    sprintf(path, "LEVELS\\%s%s.TEX", g_variable553790, g_variable552F40);
    TEXTURE_READ();
    (void)_read(file, g_raceTrackTexture5530F0, track_size);
    (void)_close(file);
    sprintf(path, "%sCARS.TEX", g_raceCarAssetDirectory);
    TEXTURE_READ();
    (void)_read(file, g_raceCarsTexture5530F4, cars_size);
    (void)_close(file);
    TEXTURE_READ_GENERAL(g_raceLightTextureName, g_raceLightTexture5530FC, light_size);
    TEXTURE_READ_GENERAL(g_raceSmokeTextureName, g_raceSmokeTexture553100, smoke_size);
    TEXTURE_READ_GENERAL(g_raceDarkSmokeTextureName, g_raceDarkSmokeTexture553104, dark_size);
    TEXTURE_READ_GENERAL(g_raceBoomTextureName, g_raceBoomTexture553108, boom_size);
    TEXTURE_READ_GENERAL(g_raceExhaustTextureName, g_raceExSmokeTexture55310C, ex_size);
    TEXTURE_READ_GENERAL(g_raceDivSpriteTextureName, g_raceDivSpriteTexture5530F8, div_size);
#undef TEXTURE_SIZE_OPEN
#undef TEXTURE_GENERAL_PATH
#undef TEXTURE_SIZE_GENERAL
#undef TEXTURE_READ
#undef TEXTURE_READ_GENERAL
}

/* Complete effects closure; original source boundaries are unknown. */
extern void __cdecl sub_0042BC80(void);
extern void __cdecl sub_004333E0(void);
extern void __cdecl sub_004338D0(void);
extern void __cdecl sub_00433F90(void);

/* @original sub_0042BC20 (IGN_WIN.EXE @ 0x0042BC20, original source unknown)
 * Capture the selector before scaling to recover the native one-save schedule.
 * Keep wrapped32-bit address arithmetic and conditional field-read/call order.
 * See windows_race_effects_dispatch.md.
 */
void sub_0042BC20(void)
{
    uint32_t offset = (uint32_t)g_ActiveVehicleIndex;
    uint32_t records = (uint32_t)g_pGameRacerStates;
    uint32_t racer = records + offset * 0x484cu;
    int32_t disabled = *(const volatile int32_t *)(racer + 0x354u);
    if (disabled == 0 &&
        *(const volatile int32_t *)(racer + 0x358u) == 0 &&
        *(const volatile int32_t *)(racer + 0x35cu) == 0) {
        sub_0042BC80();
        sub_004333E0();
        sub_004338D0();
        sub_00433F90();
    }
}

/* Shared native particle scratch and observed tag/UV data. See the original
 * producer,25-DWORD publisher and transparent-sprite consumer evidence. */
extern volatile SceneryParticle g_raceParticleScratch; /* VA00639330,100 bytes */
typedef char RaceParticleScratchSize[(sizeof(g_raceParticleScratch) == 100) ? 1 : -1];
typedef char RaceParticleScratchType[(offsetof(SceneryParticle, type) == 0) ? 1 : -1];
typedef char RaceParticleScratchPosition[(offsetof(SceneryParticle, pos_x) == 4) ? 1 : -1];
typedef char RaceParticleScratchFrames[(offsetof(SceneryParticle, rot_z) == 56) ? 1 : -1];
typedef char RaceParticleScratchAge[(offsetof(SceneryParticle, field_54) == 84) ? 1 : -1];
typedef char RaceParticleScratchLifetime[(offsetof(SceneryParticle, field_58) == 88) ? 1 : -1];
int32_t g_raceParticlePriorities[12] = {0,5,2,90,20,10,10,90,2,50,90,10}; /* VA004986E0 */
extern int32_t g_raceSmokeFrames[18][4];
typedef char RaceParticlePriorities48[(sizeof(g_raceParticlePriorities) == 48) ? 1 : -1];
typedef char RaceSmokeFrames288[(sizeof(g_raceSmokeFrames) == 288) ? 1 : -1];
extern const volatile double g_raceSmokeMinimumSpeed;
extern const volatile double g_raceSmokeProbabilityScale;
extern const volatile double g_raceSmokeRandomRange;
extern const volatile double g_raceSmokeFixedScale;
extern const volatile double g_raceSmokeVerticalRange;
extern const volatile double g_raceSmokeVerticalBias;
extern const volatile double g_raceSmokeSizeRange;
extern const volatile double g_raceSmokeGrowthRange;
extern const volatile double g_raceSmokeGrowthScale;
extern const volatile double g_raceParticleFarTime;

/* @original sub_00434380 (IGN_WIN.EXE @ 0x00434380, original source unknown)
 * Complete C schedule trials retain different reloads, registers and epilogues.
 * The native four-byte work word is deliberately uninitialized, and signed
 * candidate tests and the forward scalar copy preserve the original bugs.
 * Type witnesses/checks have no runtime homes. See windows_particle_publisher_schedule.md.
 */
__declspec(naked)
uint32_t sub_00434380(const SceneryParticle *particle)
{
    const volatile SceneryParticle *input;
    const volatile unsigned char *leader;
    const volatile unsigned char *second;
    const volatile uint32_t *read;
    volatile uint32_t *write;
    uint32_t leader_offset;
    uint32_t selected;
    uint32_t candidate;
    uint32_t index;
    uint32_t delta;
    volatile uint32_t temporary; /* Original stack work word can remain uninitialized. */
    int32_t type;
    int32_t px;
    int32_t camera;
    int32_t pz;
    double coordinate;
    double now;
    int32_t distance;
    int32_t least;
    int32_t priority;
    int32_t incoming;
    uint32_t value;
    int allowed;
    /* Keep the prior type witnesses; the checked native frame owns their homes. */
    typedef char PublisherInputPointer[(sizeof(input)==4) ? 1 : -1];
    typedef char PublisherCameraPointers[(sizeof(leader)==4 && sizeof(second)==4) ? 1 : -1];
    typedef char PublisherCopyPointers[(sizeof(read)==4 && sizeof(write)==4) ? 1 : -1];
    typedef char PublisherOffsets[(sizeof(leader_offset)==4 && sizeof(selected)==4) ? 1 : -1];
    typedef char PublisherIndices[(sizeof(candidate)==4 && sizeof(index)==4 && sizeof(delta)==4) ? 1 : -1];
    typedef char PublisherWorkWord[(sizeof(temporary)==4) ? 1 : -1];
    typedef char PublisherCameraValues[(sizeof(coordinate)==8 && sizeof(now)==8) ? 1 : -1];
    typedef char PublisherSignedCoordinates[(sizeof(px)==4 && sizeof(camera)==4 && sizeof(pz)==4 && sizeof(distance)==4) ? 1 : -1];
    typedef char PublisherPacket[(sizeof(SceneryParticle)==100 && offsetof(SceneryParticle,type)==0 && offsetof(SceneryParticle,pos_x)==4 && offsetof(SceneryParticle,pos_z)==12) ? 1 : -1];
    typedef char PublisherPriorityWords[(sizeof(g_raceParticlePriorities)==48 && sizeof(type)==4 && sizeof(least)==4 && sizeof(priority)==4 && sizeof(incoming)==4 && sizeof(value)==4 && sizeof(allowed)==4) ? 1 : -1];
    __asm {
        /* Work word at incoming ESP-4 remains intentionally uninitialized. */
        sub esp, 4
        push ebx
        push esi
        mov esi, [esp+16]
        push edi
        push ebp
        mov edi, 1
        mov eax, [esi]
        cmp eax, edi
        je publisher_visibility
        cmp eax, 2
        je publisher_visibility
        cmp eax, 8
        jne publisher_allowed
publisher_visibility:
        xor edi, edi
        mov eax, [esi+4]
        cdq
        and edx, 1023
        mov ebp, [g_leaderVehicle4949A4]
        add eax, edx
        sar eax, 10
        mov ebx, eax
        mov eax, ebp
        shl ebp, 8
        mov [esp+16], ebx
        add ebp, eax
        lea ecx, [ebp+ebp*8]
        lea ebp, [eax+ecx*2]
        mov eax, [g_pGameRacerStates]
        fld qword ptr [eax+ebp*4]
        lea ebp, [eax+ebp*4]
        call _ftol
        mov ecx, [esp+16]
        sub ecx, eax
        mov eax, ecx
        mov [esp+16], ecx
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 3500
        jge publisher_leader_timer
        fld qword ptr [ebp+16]
        mov eax, [esi+12]
        cdq
        and edx, 1023
        add eax, edx
        sar eax, 10
        mov [esp+16], eax
        call _ftol
        mov ecx, [esp+16]
        sub ecx, eax
        mov eax, ecx
        mov [esp+16], ecx
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 3500
        jl publisher_leader_visible
publisher_leader_timer:
        fld g_RaceTimer
        fcomp g_raceParticleFarTime
        fnstsw ax
        test ah, 1
        je publisher_leader_visible
        mov eax, [g_variable5532B0]
        cmp eax, 1
        jne publisher_second_gate
publisher_leader_visible:
        mov edi, 1
publisher_second_gate:
        mov eax, [g_IsSplitScreen]
        cmp eax, 1
        jne publisher_allowed
        mov eax, [g_pGameRacerStates]
        fld qword ptr [eax+0x484c]
        call _ftol
        sub ebx, eax
        mov eax, ebx
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 2500
        jge publisher_second_timer
        mov eax, [esi+12]
        cdq
        and edx, 1023
        add eax, edx
        sar eax, 10
        mov ebx, eax
        mov eax, [g_pGameRacerStates]
        fld qword ptr [eax+0x485c]
        call _ftol
        sub ebx, eax
        mov eax, ebx
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 2500
        jl publisher_second_visible
publisher_second_timer:
        fld g_RaceTimer
        fcomp g_raceParticleFarTime
        fnstsw ax
        test ah, 1
        jne publisher_allowed
publisher_second_visible:
        mov edi, 1
publisher_allowed:
        cmp edi, 1
        jne publisher_visibility_reject
        xor eax, eax
        mov ecx, offset g_SceneryParticles
publisher_free_scan:
        mov edx, [ecx]
        test edx, edx
        je publisher_scan_done
        add ecx, 100
        inc eax
        cmp ecx, offset g_SceneryParticles + 200*100
        jb publisher_free_scan
publisher_scan_done:
        cmp eax, 200
        jl publisher_copy
        mov eax, [esi]
        mov edi, 100
        mov ebp, offset g_SceneryParticles
        mov edx, [esp+16]
        mov ebx, [g_raceParticlePriorities+eax*4]
        xor eax, eax
publisher_priority_scan:
        mov ecx, [ebp]
        mov ecx, [g_raceParticlePriorities+ecx*4]
        cmp ecx, edi
        jge publisher_next_priority
        mov edi, ecx
        mov edx, eax
publisher_next_priority:
        add ebp, 100
        inc eax
        cmp ebp, offset g_SceneryParticles + 200*100
        jb publisher_priority_scan
        cmp ebx, edi
        jle publisher_priority_done
        mov eax, edx
publisher_priority_done:
        cmp eax, 200
        jge publisher_priority_reject
publisher_copy:
        lea ecx, [eax*4]
        lea ebx, [ecx+ecx*4]
        mov ecx, 25
        lea edx, [g_SceneryParticles+ebx+ebx*4]
publisher_copy_word:
        mov edi, [esi]
        add esi, 4
        mov [edx], edi
        add edx, 4
        dec ecx
        jne publisher_copy_word
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
publisher_priority_reject:
        mov eax, -1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
publisher_visibility_reject:
        mov eax, -1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}


/* @original sub_00433F90 (IGN_WIN.EXE @ 0x00433F90, original source unknown)
 * Seventeen complete-owner C forms retain a different reload/register schedule.
 * Own the original x87 probability home, conditional reads and ordered partial
 * publication. No C value witness below receives a runtime stack home.
 * See windows_race_tire_smoke_schedule.md.
 */
__declspec(naked)
void sub_00433F90(void)
{
    /* Retain the existing C type witnesses without runtime homes. */
    uint32_t offset;
    uint32_t racer;
    volatile uint32_t *output;
    int32_t surface;
    volatile double probability;
    typedef char SmokeNativeWords[(sizeof(offset)==4 && sizeof(racer)==4 &&
        sizeof(output)==4 && sizeof(surface)==4) ? 1 : -1];
    typedef char SmokeNativeHome[(sizeof(probability)==8) ? 1 : -1];
    typedef char SmokeNativePacket[(sizeof(SceneryParticle)==100 &&
        offsetof(SceneryParticle,type)==0 && offsetof(SceneryParticle,pos_x)==4 &&
        offsetof(SceneryParticle,pos_y)==8 && offsetof(SceneryParticle,pos_z)==12 &&
        offsetof(SceneryParticle,field_5c)==92 && offsetof(SceneryParticle,field_60)==96) ? 1 : -1];
    __asm {
        /* One checked binary64 home; ESI/EDI saves then precede it. */
        sub esp, 8
        mov ecx, [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        push esi
        push edi
        add ecx, eax
        lea edx, [ecx+ecx*8]
        lea ecx, [eax+edx*2]
        mov eax, [g_pGameRacerStates]
        lea ecx, [eax+ecx*4]
        mov eax, [ecx+0x158]
        test eax, eax
        jl tire_smoke_other_surface
        cmp eax, 39
        jle tire_smoke_surface_ready
tire_smoke_other_surface:
        mov eax, [ecx+0x15c]
        test eax, eax
        jl tire_smoke_default_surface
        cmp eax, 39
        jle tire_smoke_surface_ready
tire_smoke_default_surface:
        xor eax, eax
tire_smoke_surface_ready:
        cmp eax, 4
        je tire_smoke_speed_gate
        cmp eax, 14
        je tire_smoke_speed_gate
        cmp eax, 24
        jne tire_smoke_done
tire_smoke_speed_gate:
        fld qword ptr [ecx+0x118]
        fcomp g_raceSmokeMinimumSpeed
        fnstsw ax
        test ah, 41h
        jne tire_smoke_done
        xor edi, edi
        mov eax, [ecx+0x270]
        cmp eax, edi
        jne tire_smoke_done
        fld qword ptr [ecx+0x118]
        fmul qword ptr [ecx+0x118]
        fmul g_raceSmokeProbabilityScale
        fstp qword ptr [esp+8]
        call Random_GetUnitFloat
        fmul g_raceSmokeRandomRange
        fcomp qword ptr [esp+8]
        fnstsw ax
        test ah, 1
        je tire_smoke_done
        mov esi, [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        mov dword ptr [g_raceParticleScratch.type], 1
        lea ecx, [esi+esi*8]
        lea esi, [eax+ecx*2]
        mov eax, [g_pGameRacerStates]
        fld qword ptr [eax+esi*4+0x48]
        fmul g_raceSmokeFixedScale
        lea esi, [eax+esi*4]
        call _ftol
        mov [g_raceParticleScratch.pos_x], eax
        fld qword ptr [esi+8]
        fmul g_raceSmokeFixedScale
        call _ftol
        mov [g_raceParticleScratch.pos_y], eax
        fld qword ptr [esi+0x50]
        fmul g_raceSmokeFixedScale
        call _ftol
        mov [g_raceParticleScratch.pos_z], eax
        mov [g_raceParticleScratch.vel_x], edi
        call Random_GetUnitFloat
        fmul g_raceSmokeVerticalRange
        fsub g_raceSmokeVerticalBias
        fmul g_raceSmokeFixedScale
        call _ftol
        mov [g_raceParticleScratch.vel_y], eax
        mov [g_raceParticleScratch.vel_z], edi
        mov dword ptr [g_raceParticleScratch.drag], 1013
        mov dword ptr [g_raceParticleScratch.field_24], 4
        mov dword ptr [g_raceParticleScratch.field_28], 2048
        mov dword ptr [g_raceParticleScratch.field_2c], 61
        mov [g_raceParticleScratch.gravity], edi
        call Random_GetUnitFloat
        fmul g_raceSmokeSizeRange
        fadd g_raceSmokeSizeRange
        fmul g_raceSmokeFixedScale
        call _ftol
        mov [g_raceParticleScratch.rot_x], eax
        call Random_GetUnitFloat
        fmul g_raceSmokeGrowthRange
        fld qword ptr [esp+8]
        fmul g_raceSmokeGrowthScale
        faddp st(1),st(0)
        fmul g_raceSmokeFixedScale
        call _ftol
        mov [g_raceParticleScratch.rot_y], eax
        mov [g_raceParticleScratch.field_3c], edi
        mov [g_raceParticleScratch.field_40], edi
        mov [g_raceParticleScratch.field_44], edi
        mov [g_raceParticleScratch.field_48], edi
        mov [g_raceParticleScratch.field_4c], edi
        push offset g_raceParticleScratch
        mov [g_raceParticleScratch.life], edi
        mov dword ptr [g_raceParticleScratch.rot_z], offset g_raceSmokeFrames
        mov dword ptr [g_raceParticleScratch.field_58], 100
        mov [g_raceParticleScratch.field_54], edi
        call sub_00434380
        add esp, 4
tire_smoke_done:
        pop edi
        pop esi
        add esp, 8
        ret
    }
}


const volatile double g_raceSmokeMinimumSpeed = 20.0; /* VA0047A3E8 */
const volatile double g_raceSmokeProbabilityScale = 0.001; /* VA0047A3F0 */
const volatile double g_raceSmokeRandomRange = 70.0; /* VA0047A3F8 */
const volatile double g_raceSmokeFixedScale = 1024.0; /* VA0047A400 */
const volatile double g_raceSmokeVerticalRange = 0.5; /* VA0047A408 */
const volatile double g_raceSmokeVerticalBias = 1.0; /* VA0047A410 */
const volatile double g_raceSmokeSizeRange = 150.0; /* VA0047A418 */
const volatile double g_raceSmokeGrowthRange = 2.0; /* VA0047A420 */
const volatile double g_raceSmokeGrowthScale = 0.125; /* VA0047A428 */
const volatile double g_raceParticleFarTime = 120.0; /* VA0047A440 */

#include "race_ghost_motion.h"

/* These are byte/word views of authenticated native data, not inferred original
 * object boundaries. The surface view includes the eight bytes after tag31. */
volatile int32_t g_raceForceDirtDebris = 0; /* VA004949B0 */
extern int32_t g_skidMaterialAudioData[57];
#define g_raceDustSurfaceBytes (*(uint8_t (*)[40])&g_skidMaterialAudioData[30])
typedef char RaceDustSurfaceView40[(sizeof(g_raceDustSurfaceBytes) == 40) ? 1 : -1];
typedef char RaceParticlePlayerModelWord[(sizeof(int32_t) == 4) ? 1 : -1];
extern const volatile double g_raceDirtMinimumSpeed;
extern const volatile double g_raceDirtVelocityScale;
extern const volatile double g_raceDirtVerticalScale;
extern const volatile double g_raceDirtVerticalBias;
extern const volatile double g_raceDirtFixedScale;
extern const volatile double g_raceDirtNoiseRange;
extern const volatile double g_raceDirtNoiseBias;
extern const volatile double g_raceDirtRotationRange;
extern const volatile double g_raceLandingAngleOffset;
extern const volatile double g_raceLandingFixedScale;
extern const volatile double g_raceLandingNoiseRange;
extern const volatile double g_raceLandingNoiseBias;
extern const volatile double g_raceLandingSizeRange;

/* @original sub_004333E0 (IGN_WIN.EXE @ 0x004333E0, original source unknown) */
void sub_004333E0(void)
{
    uint32_t offset;
    uint32_t racer;
    uint32_t model;
    volatile uint32_t players;
    uint32_t player;
    int32_t surface;
    int32_t wheel;
    int32_t count;
    int32_t vertical;
    const volatile int32_t *wheel_x;
    const volatile int32_t *wheel_z;
    double offset_x;
    double offset_z;
    double velocity_x;
    double velocity_z;
    double noise_x;
    volatile uint32_t *output = (volatile uint32_t *)&g_raceParticleScratch;

    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (uint32_t)g_pGameRacerStates + offset;
    if (!(*(const volatile double *)(racer + 0x118u) > g_raceDirtMinimumSpeed)) return;
    if (*(const volatile int32_t *)(racer + 0x270u) != 0) return;
    for (wheel = 0; wheel < 4; ++wheel) {
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        racer = (uint32_t)g_pGameRacerStates + offset;
        *(volatile int32_t *)(racer + 0x360u) = 0;
        /* Native FCOS/FSIN and extended products precede the two binary64
         * contact-offset spills. C double trigonometry would spill too early. */
#define RACE_DIRT_CONTACT(SURFACE_OFFSET, WHEEL_WORD, WHEEL_NUMBER) \
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
        racer = (uint32_t)g_pGameRacerStates + offset; \
        surface = *(const volatile int32_t *)(racer + SURFACE_OFFSET); \
        if ((surface == 6 || surface == 16 || surface == 26 || g_raceForceDirtDebris == 1) && wheel == WHEEL_NUMBER) { \
            __asm { mov eax, racer } \
            __asm { fld qword ptr [eax + 0xf8] } \
            __asm { fcos } \
            players = (uint32_t)g_pGamePlayers; \
            player = (uint32_t)g_ActiveVehicleIndex * 76u; \
            model = *(const volatile uint32_t *)(players + player); \
            wheel_x = &g_ghostWheelOffsetX5533B0[model][WHEEL_WORD]; \
            wheel_z = &g_ghostWheelOffsetZ553300[model][WHEEL_WORD]; \
            __asm { mov eax, wheel_x } \
            __asm { fild dword ptr [eax] } \
            __asm { mov eax, wheel_z } \
            __asm { fild dword ptr [eax] } \
            __asm { mov eax, racer } \
            __asm { fld qword ptr [eax + 0xf8] } \
            __asm { fsin } \
            __asm { fld st(3) } \
            __asm { fmul st, st(3) } \
            __asm { fld st(1) } \
            __asm { fmul st, st(3) } \
            __asm { fxch st(2) } \
            __asm { fmul st, st(4) } \
            __asm { fxch st(2) } \
            __asm { fsubp st(1), st } \
            __asm { mov eax, racer } \
            __asm { mov dword ptr [eax + 0x360], 1 } \
            __asm { fxch st(3) } \
            __asm { fstp st(0) } \
            __asm { fxch st(2) } \
            __asm { fstp offset_x } \
            __asm { fld st(2) } \
            __asm { fmulp st(1), st } \
            __asm { fxch st(2) } \
            __asm { fstp st(0) } \
            __asm { faddp st(1), st } \
            __asm { fstp offset_z } \
        }
        RACE_DIRT_CONTACT(0x150u, 3, 0)
        RACE_DIRT_CONTACT(0x154u, 2, 1)
        RACE_DIRT_CONTACT(0x158u, 1, 2)
        RACE_DIRT_CONTACT(0x15cu, 0, 3)
#undef RACE_DIRT_CONTACT
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        racer = (uint32_t)g_pGameRacerStates + offset;
        if (*(const volatile int32_t *)(racer + 0x360u) == 1) {
            /* Preserve the native velocity spills and live extended vertical
             * expression at the private ST0 conversion boundary. */
            __asm {
                mov esi, racer
                fld qword ptr [esi + 0x18]
                fmul g_raceDirtVelocityScale
                fld qword ptr [esi + 0x118]
                fmul g_raceDirtVerticalScale
                fld qword ptr [esi + 0x28]
                fmul g_raceDirtVelocityScale
                fxch st(1)
                fadd g_raceDirtVerticalBias
                fxch st(2)
                fstp velocity_x
                fstp velocity_z
                fmul g_raceDirtFixedScale
                call _ftol
                mov vertical, eax
            }
            for (count = 0; count < 2; ++count) {
                noise_x = (double)Random_GetUnitFloat() * g_raceDirtNoiseRange - g_raceDirtNoiseBias;
                __asm call Random_GetUnitFloat
                __asm fmul g_raceDirtNoiseRange
                offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
                __asm fsub g_raceDirtNoiseBias
                output[0] = 8;
                racer = (uint32_t)g_pGameRacerStates + offset;
                /* The second noise sample remains live beneath three position
                 * conversions and the first velocity conversion. */
                __asm {
                    mov esi, racer
                    fld qword ptr [esi]
                    fadd offset_x
                    fmul g_raceDirtFixedScale
                    call _ftol
                    mov dword ptr [g_raceParticleScratch + 4], eax
                    fld qword ptr [esi + 8]
                    fmul g_raceDirtFixedScale
                    call _ftol
                    mov dword ptr [g_raceParticleScratch + 8], eax
                    fld qword ptr [esi + 16]
                    fadd offset_z
                    fmul g_raceDirtFixedScale
                    call _ftol
                    fld noise_x
                    fadd velocity_x
                    mov dword ptr [g_raceParticleScratch + 12], eax
                    fmul g_raceDirtFixedScale
                    call _ftol
                    fadd velocity_z
                    mov dword ptr [g_raceParticleScratch + 16], eax
                    mov eax, vertical
                    mov dword ptr [g_raceParticleScratch + 20], eax
                    fmul g_raceDirtFixedScale
                    call _ftol
                    mov dword ptr [g_raceParticleScratch + 24], eax
                }
                output[12] = 0;
                output[13] = 0;
                output[14] = 0;
                output[7] = 983;
                output[8] = (uint32_t)-153;
                output[9] = 125952;
                output[10] = (uint32_t)-32;
                output[11] = 1;
                output[15] = (uint32_t)(int32_t)((double)Random_GetUnitFloat() * g_raceDirtRotationRange);
                output[16] = (uint32_t)(int32_t)((double)Random_GetUnitFloat() * g_raceDirtRotationRange);
                output[17] = (uint32_t)(int32_t)((double)Random_GetUnitFloat() * g_raceDirtRotationRange);
                output[18] = 0;
                output[19] = 60;
                sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
            }
        }
    }
}

/* @original sub_004338D0 (IGN_WIN.EXE @ 0x004338D0, original source unknown) */
void sub_004338D0(void)
{
    uint32_t offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    uint32_t racer = (uint32_t)g_pGameRacerStates + offset;
    uint32_t player;
    volatile uint32_t players;
    uint32_t model;
    const volatile int32_t *radius;
    int32_t surface;
    volatile uint32_t *output = (volatile uint32_t *)&g_raceParticleScratch;
    if (*(const volatile int32_t *)(racer + 0x278u) != 1) return;
    surface = *(const volatile int32_t *)(racer + 0x158u);
    if (surface < 0 || surface > 39) {
        surface = *(const volatile int32_t *)(racer + 0x15cu);
        if (surface < 0 || surface > 39) surface = 0;
    }
    if (((volatile uint8_t *)g_raceDustSurfaceBytes)[surface] != 1) return;
    /* Position products remain extended across the first two _ftol calls.
     * Four expansions preserve the original per-puff state reloads and order. */
#define RACE_LANDING_PUFF(X_OFFSET, Z_OFFSET, X_ADD, Z_ADD, EARLY_ZERO, LATE_AGE, EARLY_INDEX) \
    if (EARLY_INDEX) player = (uint32_t)g_ActiveVehicleIndex * 76u; \
    __asm { mov esi, racer } \
    __asm { fld qword ptr [esi + 0xf8] } \
    __asm { fadd g_raceLandingAngleOffset } \
    if (!EARLY_INDEX) player = (uint32_t)g_ActiveVehicleIndex * 76u; \
    players = (uint32_t)g_pGamePlayers; \
    __asm { fld st(0) } \
    __asm { fcos } \
    model = *(const volatile uint32_t *)(players + player); \
    radius = &g_pRaceWheelModelGeometry563DA4[model * 4u].unclassified_08; \
    __asm { mov eax, radius } \
    __asm { fild dword ptr [eax] } \
    __asm { fxch st(2) } \
    __asm { fsin } \
    output[0] = 1; \
    __asm { fxch st(1) } \
    __asm { fmul st, st(2) } \
    __asm { fxch st(1) } \
    __asm { fmulp st(2), st } \
    __asm { X_ADD qword ptr [esi + X_OFFSET] } \
    __asm { fmul g_raceLandingFixedScale } \
    __asm { call _ftol } \
    __asm { mov dword ptr [g_raceParticleScratch + 4], eax } \
    __asm { fld qword ptr [esi + 8] } \
    __asm { fmul g_raceLandingFixedScale } \
    __asm { call _ftol } \
    __asm { mov dword ptr [g_raceParticleScratch + 8], eax } \
    __asm { Z_ADD qword ptr [esi + Z_OFFSET] } \
    __asm { fmul g_raceLandingFixedScale } \
    __asm { call _ftol } \
    __asm { mov dword ptr [g_raceParticleScratch + 12], eax } \
    output[4] = (uint32_t)(int32_t)(((double)Random_GetUnitFloat() * g_raceLandingNoiseRange - g_raceLandingNoiseBias) * g_raceLandingFixedScale); \
    output[5] = (uint32_t)-1024; \
    output[6] = (uint32_t)(int32_t)(((double)Random_GetUnitFloat() * g_raceLandingNoiseRange - g_raceLandingNoiseBias) * g_raceLandingFixedScale); \
    output[8] = 0; \
    if (EARLY_ZERO) output[10] = 0; \
    output[7] = 1024; \
    output[9] = 4; \
    output[11] = 204; \
    if (!EARLY_ZERO) output[10] = 0; \
    output[12] = (uint32_t)(int32_t)(((double)Random_GetUnitFloat() * g_raceLandingSizeRange + g_raceLandingSizeRange) * g_raceLandingFixedScale); \
    output[13] = (uint32_t)(int32_t)(((double)Random_GetUnitFloat() * g_raceLandingNoiseRange + g_raceLandingNoiseRange) * g_raceLandingFixedScale); \
    output[15] = 0; \
    output[16] = 0; \
    output[17] = 0; \
    output[18] = 0; \
    output[19] = 0; \
    output[20] = 0; \
    if (!LATE_AGE) output[21] = 0; \
    output[14] = (uint32_t)g_raceSmokeFrames; \
    output[22] = 40; \
    if (LATE_AGE) output[21] = 0; \
    sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
    RACE_LANDING_PUFF(0x68, 0x70, fadd, fadd, 0, 0, 0)
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (uint32_t)g_pGameRacerStates + offset;
    RACE_LANDING_PUFF(0x68, 0x70, fsubr, fsubr, 1, 1, 1)
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (uint32_t)g_pGameRacerStates + offset;
    RACE_LANDING_PUFF(0x48, 0x50, fadd, fadd, 0, 1, 1)
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (uint32_t)g_pGameRacerStates + offset;
    RACE_LANDING_PUFF(0x48, 0x50, fsubr, fsubr, 0, 1, 1)
#undef RACE_LANDING_PUFF
}

const volatile double g_raceDirtMinimumSpeed = 5.0; /* VA0047A380 */
const volatile double g_raceDirtVelocityScale = 1.0 / 3.5; /* VA0047A388 */
const volatile double g_raceDirtVerticalScale = 1.0 / 15.0; /* VA0047A390 */
const volatile double g_raceDirtVerticalBias = 1.0; /* VA0047A398 */
const volatile double g_raceDirtFixedScale = 1024.0; /* VA0047A3A0 */
const volatile double g_raceDirtNoiseRange = 4.0; /* VA0047A3A8 */
const volatile double g_raceDirtNoiseBias = 2.0; /* VA0047A3B0 */
const volatile double g_raceDirtRotationRange = 100.0; /* VA0047A3B8 */
const volatile double g_raceLandingAngleOffset = 1.5707963267949; /* VA0047A3C0 */
const volatile double g_raceLandingFixedScale = 1024.0; /* VA0047A3C8 */
const volatile double g_raceLandingNoiseRange = 2.0; /* VA0047A3D0 */
const volatile double g_raceLandingNoiseBias = 1.0; /* VA0047A3D8 */
const volatile double g_raceLandingSizeRange = 50.0; /* VA0047A3E0 */


/* Authenticated numeric views; original source object boundaries are unknown. */
extern const volatile double g_raceEffectPeriod;
extern const volatile double g_raceEffectChanceRange;
extern const volatile double g_raceEffectChanceScale;
extern const volatile double g_raceEffectFixedScale;
extern const volatile double g_raceEffectNoiseBias;
extern const volatile double g_raceEffectVelocityScale;
extern const volatile double g_raceEffectAngleScale;
extern int32_t g_raceEffectFrames498118[9][4];
typedef char RaceEffectFrameView144[(sizeof(g_raceEffectFrames498118) == 144) ? 1 : -1];

/* @original sub_00444450 (IGN_WIN.EXE @ 0x00444450, original source unknown)
 * Private x87 exception: preserve intrinsic remainder input order, unordered
 * probability acceptance and extended velocity arithmetic at the _ftol calls.
 */
/* Complete native schedule; see windows_vehicle_effects_native.md. */
__declspec(naked)
void sub_00444450(void)
{
    /* Borrowed native stack view; no C runtime storage is allocated. */
    typedef struct PeriodicEffectNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_ebx;
        void *return_address;
    } PeriodicEffectNativeFrame;
    enum {
        PE_WORD=sizeof(unsigned int),
        PE_FRAME_BYTES=offsetof(PeriodicEffectNativeFrame,return_address),
        PE_LOCAL_BYTES=PE_FRAME_BYTES-3*PE_WORD,
        PE_S_TYPE=offsetof(SceneryParticle,type),
        PE_S_POS_X=offsetof(SceneryParticle,pos_x),
        PE_S_POS_Y=offsetof(SceneryParticle,pos_y),
        PE_S_POS_Z=offsetof(SceneryParticle,pos_z),
        PE_S_VEL_X=offsetof(SceneryParticle,vel_x),
        PE_S_VEL_Y=offsetof(SceneryParticle,vel_y),
        PE_S_VEL_Z=offsetof(SceneryParticle,vel_z),
        PE_S_DRAG=offsetof(SceneryParticle,drag),
        PE_S_GRAVITY=offsetof(SceneryParticle,gravity),
        PE_S_FIELD_24=offsetof(SceneryParticle,field_24),
        PE_S_FIELD_28=offsetof(SceneryParticle,field_28),
        PE_S_FIELD_2C=offsetof(SceneryParticle,field_2c),
        PE_S_ROT_X=offsetof(SceneryParticle,rot_x),
        PE_S_ROT_Y=offsetof(SceneryParticle,rot_y),
        PE_S_ROT_Z=offsetof(SceneryParticle,rot_z),
        PE_S_FIELD_3C=offsetof(SceneryParticle,field_3c),
        PE_S_FIELD_40=offsetof(SceneryParticle,field_40),
        PE_S_FIELD_44=offsetof(SceneryParticle,field_44),
        PE_S_FIELD_48=offsetof(SceneryParticle,field_48),
        PE_S_FIELD_4C=offsetof(SceneryParticle,field_4c),
        PE_S_LIFE=offsetof(SceneryParticle,life),
        PE_S_FIELD_54=offsetof(SceneryParticle,field_54),
        PE_S_FIELD_58=offsetof(SceneryParticle,field_58)
    };
    typedef char PeriodicEffectNativeFrameSize[(sizeof(PeriodicEffectNativeFrame)==16)?1:-1];
    typedef char PeriodicEffectNativeFrameFrame[(PE_WORD==4 && PE_FRAME_BYTES==12 && PE_LOCAL_BYTES==0)?1:-1];
    typedef char PeriodicEffectNativeFrameParticle[(sizeof(SceneryParticle)==100 && sizeof(g_raceEffectFrames498118)==144 && PE_S_TYPE==0 && PE_S_POS_X==4 && PE_S_POS_Y==8 && PE_S_POS_Z==12 && PE_S_VEL_X==16 && PE_S_VEL_Y==20 && PE_S_VEL_Z==24 && PE_S_DRAG==28 && PE_S_GRAVITY==32 && PE_S_FIELD_24==36 && PE_S_FIELD_28==40 && PE_S_FIELD_2C==44 && PE_S_ROT_X==48 && PE_S_ROT_Y==52 && PE_S_ROT_Z==56 && PE_S_FIELD_3C==60 && PE_S_FIELD_40==64 && PE_S_FIELD_44==68 && PE_S_FIELD_48==72 && PE_S_FIELD_4C==76 && PE_S_LIFE==80 && PE_S_FIELD_54==84 && PE_S_FIELD_58==88)?1:-1];
    __asm {
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fld qword ptr [g_raceEffectPeriod]
        push ebx
        push edi
        push ebp
        call _CIfmod
        call _ftol
        mov edi, eax
        test edi, edi
        jne pe_return
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectChanceRange]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 3
        sub ecx, eax
        lea ecx, [eax + ecx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl ecx, 4
        fld qword ptr [ecx + eax + 0x98]
        fmul qword ptr [g_raceEffectChanceScale]
        fcompp
        fnstsw ax
        test ah, 1
        je pe_second_attempt
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ebx
        shl ebx, 8
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx*4 + 0x5a8]
        lea ebx, [eax + ebx*4]
        cmp edx, 1
        jne pe_second_attempt
        mov dword ptr [g_raceParticleScratch + PE_S_TYPE], 1
        fld qword ptr [ebx]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_X], eax
        fld qword ptr [ebx + 8]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_Y], eax
        fld qword ptr [ebx + 0x10]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_Z], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectFixedScale]
        fld qword ptr [ebx + 0x18]
        fmul qword ptr [g_raceEffectVelocityScale]
        fxch st(1)
        fsub qword ptr [g_raceEffectNoiseBias]
        mov ebx, 0x400
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_X], eax
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_Y], ebx
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectFixedScale]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        fsub qword ptr [g_raceEffectNoiseBias]
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebp, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebp*4 + 0x28]
        fmul qword ptr [g_raceEffectVelocityScale]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_Z], eax
        mov dword ptr [g_raceParticleScratch + PE_S_DRAG], ebx
        mov dword ptr [g_raceParticleScratch + PE_S_GRAVITY], 0
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_24], 5
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_2C], 0x3d
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_X], 0x19000
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_Z], offset g_raceEffectFrames498118
        mov eax, 0x1000
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_28], eax
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_Y], eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_3C], 0xffffffe7
        mov eax, ebx
        mov edx, dword ptr [g_pGameRacerStates]
        shl ebx, 8
        add ebx, eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_44], 0x16
        lea ecx, [ebx + ebx*8]
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_40], 0xffffffce
        lea ebx, [eax + ecx*2]
        fld qword ptr [edx + ebx*4 + 0x108]
        fmul qword ptr [g_raceEffectAngleScale]
        lea ebx, [edx + ebx*4]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_48], eax
        fld qword ptr [ebx + 0xf8]
        fmul qword ptr [g_raceEffectAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_4C], eax
        fld qword ptr [ebx + 0x110]
        fmul qword ptr [g_raceEffectAngleScale]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + PE_S_LIFE], eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_54], 0
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_58], 0x32
        call sub_00434380
        add esp, 4
pe_second_attempt:
        test edi, edi
        jne pe_return
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectChanceRange]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 3
        sub ecx, eax
        lea ecx, [eax + ecx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl ecx, 4
        fld qword ptr [ecx + eax + 0x98]
        fmul qword ptr [g_raceEffectChanceScale]
        fcompp
        fnstsw ax
        test ah, 1
        je pe_return
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edi
        shl edi, 8
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + edi*4 + 0x5a8]
        lea edi, [eax + edi*4]
        cmp edx, 1
        jne pe_return
        mov dword ptr [g_raceParticleScratch + PE_S_TYPE], 1
        fld qword ptr [edi]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_X], eax
        fld qword ptr [edi + 8]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_Y], eax
        fld qword ptr [edi + 0x10]
        fmul qword ptr [g_raceEffectFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_POS_Z], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectFixedScale]
        fld qword ptr [edi + 0x18]
        fmul qword ptr [g_raceEffectVelocityScale]
        fxch st(1)
        fsub qword ptr [g_raceEffectNoiseBias]
        mov edi, 0x400
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_X], eax
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_Y], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEffectFixedScale]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        fsub qword ptr [g_raceEffectNoiseBias]
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x28]
        fmul qword ptr [g_raceEffectVelocityScale]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_VEL_Z], eax
        mov dword ptr [g_raceParticleScratch + PE_S_DRAG], edi
        mov dword ptr [g_raceParticleScratch + PE_S_GRAVITY], 0
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_24], 5
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_2C], 0x3d
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_X], 0x19000
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_Z], offset g_raceEffectFrames498118
        mov eax, 0x1000
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_28], eax
        mov dword ptr [g_raceParticleScratch + PE_S_ROT_Y], eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_3C], 0xffffffe7
        mov eax, edi
        mov edx, dword ptr [g_pGameRacerStates]
        shl edi, 8
        add edi, eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_44], 0xffffffea
        lea ecx, [edi + edi*8]
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_40], 0xffffffce
        lea edi, [eax + ecx*2]
        fld qword ptr [edx + edi*4 + 0x108]
        fmul qword ptr [g_raceEffectAngleScale]
        lea edi, [edx + edi*4]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_48], eax
        fld qword ptr [edi + 0xf8]
        fmul qword ptr [g_raceEffectAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_4C], eax
        fld qword ptr [edi + 0x110]
        fmul qword ptr [g_raceEffectAngleScale]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + PE_S_LIFE], eax
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_54], 0
        mov dword ptr [g_raceParticleScratch + PE_S_FIELD_58], 0x32
        call sub_00434380
        add esp, 4
pe_return:
        pop ebp
        pop edi
        pop ebx
        ret
    }
}

const volatile double g_raceEffectPeriod = 3.0; /* VA0047ABB0 */
const volatile double g_raceEffectChanceRange = 160.0; /* VA0047ABB8 */
const volatile double g_raceEffectChanceScale = 3.6; /* VA0047ABC0 */
const volatile double g_raceEffectFixedScale = 1024.0; /* VA0047ABC8 */
const volatile double g_raceEffectNoiseBias = 512.0; /* VA0047ABD0 */
const volatile double g_raceEffectVelocityScale = 921.6; /* VA0047ABD8 */
const volatile double g_raceEffectAngleScale = 572.957795130822; /* VA0047ABE0 */

/* Opt-in declarations follow existing definitions for VC4.2 symbol stability. */
#include "race_immediate_raster.h"

/* @original Race_DrawImmediateFlatLine (IGN_WIN.EXE @ 0x00445E20, original source unknown)
 * @fidelity EXACT
 * The original clears trailing+36, leaving the consumed shading word+32 stale.
 */
void Race_DrawImmediateFlatLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color)
{
    uint32_t list_word = (uint32_t)(uintptr_t)g_lisaRasterPacketStorage;
    ((volatile uint32_t *)g_lisaDrawCommands)[0] = list_word;
    list_word = 0;
    ((volatile uint32_t *)g_lisaDrawCommands)[1] = list_word;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.opcode = 11;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.endpoints[0].x8_8 = (uint32_t)x1 << 8;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.endpoints[0].y8_8 = (uint32_t)y1 << 8;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.endpoints[1].x8_8 = (uint32_t)x2 << 8;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.endpoints[1].y8_8 = (uint32_t)y2 << 8;
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->line.color_index_word = color;
    /* Reuse the list terminator when clearing the trailing packet word. */
    ((volatile RaceImmediateLinePacket *)g_lisaRasterPacketStorage)->trailing_word = list_word;
    (void)Race_ExecuteRasterCommands(&g_menuRasterContext);
}

/* @original Race_DrawImmediatePoint (IGN_WIN.EXE @ 0x00445EB0, original source unknown)
 * @fidelity EXACT
 */
void Race_DrawImmediatePoint(int32_t x, int32_t y, uint32_t color)
{
    uint32_t storage_address = (uint32_t)(uintptr_t)g_lisaRasterPacketStorage;
    ((volatile uint32_t *)g_lisaDrawCommands)[0] = storage_address;
    ((volatile uint32_t *)g_lisaDrawCommands)[1] = 0;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->opcode = 1;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->x8_8 = (uint32_t)x << 8;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->y8_8 = (uint32_t)y << 8;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->opaque_word = 0;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->color_index_word = color;
    ((volatile LisaRasterPointCommand *)g_lisaRasterPacketStorage)->shading_word = 0;
    (void)Race_ExecuteRasterCommands(&g_menuRasterContext);
}

/* Opt-in controls follow established definitions for VC4.2 symbol stability. */
#include "race_vehicle_control.h"
const volatile double g_raceControlBurstFixedScale = 1024.0; /* VA0047AB10 */
const volatile double g_raceControlBurstSpread = 4.0; /* VA0047AB18 */
const volatile double g_raceControlBurstBias = 2.0; /* VA0047AB20 */
const volatile double g_raceControlBurstSizeRange = 20.0; /* VA0047AB28 */
const volatile double g_raceControlBurstAngleRange = 60.0; /* VA0047AB30 */
const volatile double g_raceControlBurstAngleBias = 30.0; /* VA0047AB38 */

/* @original sub_00443320 (IGN_WIN.EXE @ 0x00443320, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_attached_burst_voice_native.md. */
__declspec(naked)
void sub_00443320(void)
{
    /* Borrowed native stack and outgoing-call view; no C storage is allocated. */
    typedef struct ControlBurstSoundArguments {
        int32_t unused, group, sample, loop;
        uint32_t volume;
        int32_t frequency, pan;
        float x, z;
    } ControlBurstSoundArguments;
    typedef struct ControlBurstNativeFrame {
        ControlBurstSoundArguments outgoing;
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t converted;
        void *return_address;
    } ControlBurstNativeFrame;
    enum {
        CB_WORD=sizeof(unsigned int),
        CB_BASE=offsetof(ControlBurstNativeFrame,saved_ebp),
        CB_FRAME_BYTES=offsetof(ControlBurstNativeFrame,return_address)-CB_BASE,
        CB_LOCAL_BYTES=CB_FRAME_BYTES-4*CB_WORD,
        CB_SOUND_X=(int32_t)(offsetof(ControlBurstNativeFrame,outgoing)+offsetof(ControlBurstSoundArguments,x))-(int32_t)CB_BASE,
        CB_SOUND_Z=(int32_t)(offsetof(ControlBurstNativeFrame,outgoing)+offsetof(ControlBurstSoundArguments,z))-(int32_t)CB_BASE,
        CB_CONVERTED=offsetof(ControlBurstNativeFrame,converted)-CB_BASE,
        CB_S_TYPE=offsetof(SceneryParticle,type),
        CB_S_POS_X=offsetof(SceneryParticle,pos_x),
        CB_S_POS_Y=offsetof(SceneryParticle,pos_y),
        CB_S_POS_Z=offsetof(SceneryParticle,pos_z),
        CB_S_VEL_X=offsetof(SceneryParticle,vel_x),
        CB_S_VEL_Y=offsetof(SceneryParticle,vel_y),
        CB_S_VEL_Z=offsetof(SceneryParticle,vel_z),
        CB_S_DRAG=offsetof(SceneryParticle,drag),
        CB_S_GRAVITY=offsetof(SceneryParticle,gravity),
        CB_S_FIELD_24=offsetof(SceneryParticle,field_24),
        CB_S_FIELD_28=offsetof(SceneryParticle,field_28),
        CB_S_FIELD_2C=offsetof(SceneryParticle,field_2c),
        CB_S_ROT_X=offsetof(SceneryParticle,rot_x),
        CB_S_ROT_Y=offsetof(SceneryParticle,rot_y),
        CB_S_ROT_Z=offsetof(SceneryParticle,rot_z),
        CB_S_FIELD_3C=offsetof(SceneryParticle,field_3c),
        CB_S_FIELD_40=offsetof(SceneryParticle,field_40),
        CB_S_FIELD_44=offsetof(SceneryParticle,field_44),
        CB_S_FIELD_48=offsetof(SceneryParticle,field_48),
        CB_S_FIELD_4C=offsetof(SceneryParticle,field_4c),
        CB_S_LIFE=offsetof(SceneryParticle,life),
        CB_S_FIELD_54=offsetof(SceneryParticle,field_54),
        CB_S_FIELD_58=offsetof(SceneryParticle,field_58),
        CB_SMOKE_ROW9=9*sizeof(g_raceSmokeFrames[0])
    };
    typedef char ControlBurstNativeFrameSize[(sizeof(ControlBurstNativeFrame)==60)?1:-1];
    typedef char ControlBurstNativeFrameFrame[(CB_WORD==4 && CB_FRAME_BYTES==20 && CB_LOCAL_BYTES==4)?1:-1];
    typedef char ControlBurstNativeFrameFields[(CB_SOUND_X==-8 && CB_SOUND_Z==-4 && CB_CONVERTED==16)?1:-1];
    typedef char ControlBurstNativeFrameOutgoing[(CB_BASE==36 && sizeof(ControlBurstSoundArguments)==36 && offsetof(ControlBurstSoundArguments,x)==28 && offsetof(ControlBurstSoundArguments,z)==32 && sizeof(float)==4)?1:-1];
    typedef char ControlBurstNativeFrameSmoke[(sizeof(g_raceSmokeFrames)==288 && CB_SMOKE_ROW9==144)?1:-1];
    typedef char ControlBurstNativeFrameParticle[(sizeof(SceneryParticle)==100 && CB_S_TYPE==0 && CB_S_POS_X==4 && CB_S_POS_Y==8 && CB_S_POS_Z==12 && CB_S_VEL_X==16 && CB_S_VEL_Y==20 && CB_S_VEL_Z==24 && CB_S_DRAG==28 && CB_S_GRAVITY==32 && CB_S_FIELD_24==36 && CB_S_FIELD_28==40 && CB_S_FIELD_2C==44 && CB_S_ROT_X==48 && CB_S_ROT_Y==52 && CB_S_ROT_Z==56 && CB_S_FIELD_3C==60 && CB_S_FIELD_40==64 && CB_S_FIELD_44==68 && CB_S_FIELD_48==72 && CB_S_FIELD_4C==76 && CB_S_LIFE==80 && CB_S_FIELD_54==84 && CB_S_FIELD_58==88)?1:-1];
    __asm {
        sub esp, CB_LOCAL_BYTES
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        push ebp
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x50]
        lea esi, [eax + esi*4]
        call _ftol
        mov dword ptr [esp + CB_CONVERTED], eax
        sub esp, 4
        fld qword ptr [esi + 0x48]
        fild dword ptr [esp + CB_CONVERTED + CB_WORD]
        fstp dword ptr [esp + CB_SOUND_Z + CB_WORD]
        call _ftol
        mov dword ptr [esp + CB_CONVERTED + CB_WORD], eax
        sub esp, 4
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        fild dword ptr [esp + CB_CONVERTED + 2*CB_WORD]
        push 0
        lea edx, [ecx + ecx*8]
        push 0x55f0
        mov eax, dword ptr [g_pGamePlayers]
        push 0x10000
        lea ecx, [ecx + edx*2]
        fstp dword ptr [esp + CB_SOUND_X + 5*CB_WORD]
        push 0
        mov eax, dword ptr [eax + ecx*4]
        add eax, 4
        push eax
        push 3
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx*4 + 0x5c4]
        push ecx
        call Audio_ResolveVoiceHandle
        add esp, 4
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov ecx, dword ptr [g_pGamePlayers]
        lea ebx, [edx + edx*8]
        lea edx, [edx + ebx*2]
        cmp dword ptr [ecx + edx*4], 3
        jne short control_burst_particles
        test eax, eax
        jne short control_burst_particles
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x10]
        lea esi, [eax + esi*4]
        call _ftol
        mov dword ptr [esp + CB_CONVERTED], eax
        sub esp, 4
        fld qword ptr [esi]
        fild dword ptr [esp + CB_CONVERTED + CB_WORD]
        fstp dword ptr [esp + CB_SOUND_Z + CB_WORD]
        call _ftol
        mov dword ptr [esp + CB_CONVERTED + CB_WORD], eax
        sub esp, 4
        fild dword ptr [esp + CB_CONVERTED + 2*CB_WORD]
        push 0
        push 0
        push 0xe000
        push 1
        push 3
        push 3
        fstp dword ptr [esp + CB_SOUND_X + 8*CB_WORD]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        mov dword ptr [esi + 0x5c4], eax
control_burst_particles:
        mov esi, 0xa
        xor edi, edi
        mov ebx, 1
control_burst_publish_loop:
        mov ebp, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch + CB_S_TYPE], ebx
        mov eax, ebp
        shl ebp, 8
        add ebp, eax
        lea ecx, [ebp + ebp*8]
        lea ebp, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebp*4]
        fmul qword ptr [g_raceControlBurstFixedScale]
        lea ebp, [eax + ebp*4]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_POS_X], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_POS_Y], eax
        fld qword ptr [ebp + 0x10]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_POS_Z], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceControlBurstSpread]
        fsub qword ptr [g_raceControlBurstBias]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_VEL_X], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_VEL_Y], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceControlBurstSpread]
        fsub qword ptr [g_raceControlBurstBias]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_VEL_Z], eax
        mov dword ptr [g_raceParticleScratch + CB_S_GRAVITY], edi
        mov dword ptr [g_raceParticleScratch + CB_S_DRAG], 0x400
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_24], 4
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_2C], 0x99
        mov dword ptr [g_raceParticleScratch + CB_S_ROT_X], 0x32000
        mov dword ptr [g_raceParticleScratch + CB_S_ROT_Y], 0x800
        mov dword ptr [g_raceParticleScratch + CB_S_ROT_Z], offset g_raceSmokeFrames + CB_SMOKE_ROW9
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_28], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceControlBurstSizeRange]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebp, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + ebp*4 + 0x5b8]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_3C], eax
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_40], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceControlBurstAngleRange]
        fsub qword ptr [g_raceControlBurstAngleBias]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_44], eax
        mov ebp, dword ptr [g_ActiveVehicleIndex]
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, ebp
        shl ebp, 8
        add ebp, eax
        lea ecx, [ebp + ebp*8]
        lea ebp, [eax + ecx*2]
        fld qword ptr [edx + ebp*4 + 0x108]
        fmul qword ptr [g_raceControlBurstFixedScale]
        lea ebp, [edx + ebp*4]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_48], eax
        fld qword ptr [ebp + 0xf8]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_4C], eax
        fld qword ptr [ebp + 0x110]
        fmul qword ptr [g_raceControlBurstFixedScale]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + CB_S_LIFE], eax
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_58], 0x32
        mov dword ptr [g_raceParticleScratch + CB_S_FIELD_54], edi
        call sub_00434380
        add esp, 4
        dec esi
        jne control_burst_publish_loop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CB_LOCAL_BYTES
        ret
    }
}

/* Keep these additions after established definitions for VC4.2 stability. */
#include "race_vehicle_transition.h"
const volatile double g_raceTransitionFixed = 1024.0; /* VA0047AB40 */
const volatile double g_raceTransitionBias = 512.0; /* VA0047AB48 */
const volatile double g_raceTransitionSizeRange = 10.0; /* VA0047AB50 */
const volatile double g_raceTransitionAngleRange = 30.0; /* VA0047AB58 */
const volatile double g_raceTransitionAngleBias = 15.0; /* VA0047AB60 */
const volatile double g_raceTransitionAngleScale = 572.957795130822; /* VA0047AB68 */
const volatile double g_raceTransitionBurstSpread = 4.0; /* VA0047AB70 */
const volatile double g_raceTransitionBurstBias = 2.0; /* VA0047AB78 */
const volatile double g_raceTransitionBurstSize = 20.0; /* VA0047AB80 */
const volatile double g_raceTransitionBurstAngle = 60.0; /* VA0047AB88 */
const volatile double g_raceTransitionFramePeriod = 8.0; /* VA0047AB90 */
const volatile double g_raceTransitionFrameScale = 0.5; /* VA0047AB98 */
const volatile double g_raceTransitionChanceRange = 100.0; /* VA0047ABA0 */
const volatile double g_raceTransitionVelocityScale = 921.6; /* VA0047ABA8 */

/* These are consumed coordinate views, not inferred whole asset boundaries. */
extern int32_t g_raceTransitionFramesA[4][4]; /* VA004983A8 */
extern int32_t g_raceTransitionFramesB[4][4]; /* VA004983E8 */
extern int32_t g_raceTransitionBaseFrame[4]; /* VA00498438 */
typedef char RaceTransitionFrameView64[(sizeof(g_raceTransitionFramesA) == 64) ? 1 : -1];
typedef char RaceTransitionFrameRow16[(sizeof(g_raceTransitionBaseFrame) == 16) ? 1 : -1];

/* All state addresses are unsigned32 modular views of the canonical backing. */
#define TRANSITION_SELECT_RACER() \
    racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset)
#define TRANSITION_SELECT_AFTER_TYPE() \
    racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    output[0] = 1; \
    racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset)
#define TRANSITION_POSITION() \
    output[1] = (uint32_t)(int32_t)(*(const volatile double *)racer * g_raceTransitionFixed); \
    output[2] = (uint32_t)(int32_t)(*(const volatile double *)(racer + 8u) * g_raceTransitionFixed); \
    output[3] = (uint32_t)(int32_t)(*(const volatile double *)(racer + 0x10u) * g_raceTransitionFixed)
#define TRANSITION_ROTATION() \
    output[18] = (uint32_t)(int32_t)(*(const volatile double *)(racer + 0x108u) * g_raceTransitionAngleScale); \
    output[19] = (uint32_t)(int32_t)(*(const volatile double *)(racer + 0xf8u) * g_raceTransitionAngleScale); \
    output[20] = (uint32_t)(int32_t)(*(const volatile double *)(racer + 0x110u) * g_raceTransitionAngleScale)
#define TRANSITION_NOISE_X(SCALE) \
    random_value = Random_GetUnitFloat() * g_raceTransitionFixed; \
    value = *(const volatile double *)(racer + 0x18u) * (SCALE); \
    random_value -= g_raceTransitionBias; \
    output[4] = (uint32_t)(int32_t)(value + random_value)
#define TRANSITION_NOISE_Z(SCALE) \
    random_value = Random_GetUnitFloat() * g_raceTransitionFixed; \
    racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    random_value -= g_raceTransitionBias; \
    racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset); \
    value = *(const volatile double *)(racer + 0x28u) * (SCALE); \
    output[6] = (uint32_t)(int32_t)(random_value + value)
#define TRANSITION_THRUST(ANGLE) \
    random_value = Random_GetUnitFloat() * g_raceTransitionChanceRange; \
    TRANSITION_SELECT_RACER(); \
    if (!(random_value >= *(const volatile double *)(racer + 0x534u))) { \
        TRANSITION_SELECT_AFTER_TYPE(); \
        TRANSITION_POSITION(); \
        TRANSITION_NOISE_X(g_raceTransitionVelocityScale); \
        output[5] = 0x400; \
        TRANSITION_NOISE_Z(g_raceTransitionVelocityScale); \
        output[7] = 0x400; \
        output[8] = 0; \
        output[10] = 0x1000; \
        output[13] = 0x1000; \
        output[9] = 5; \
        output[11] = 0x3d; \
        output[12] = 0x19000; \
        output[14] = (uint32_t)g_raceEffectFrames498118; \
        output[15] = (uint32_t)-25; \
        output[16] = (uint32_t)-50; \
        output[17] = (uint32_t)(ANGLE); \
        TRANSITION_SELECT_RACER(); \
        TRANSITION_ROTATION(); \
        output[22] = 50; \
        output[21] = 0; \
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch); \
    }

/* @original sub_00443640 (IGN_WIN.EXE @ 0x00443640, original source unknown)
 * @fidelity EXACT
 */
void sub_00443640(void)
{
    const volatile uint8_t *racer;
    volatile uint32_t *output = (volatile uint32_t *)&g_raceParticleScratch;
    volatile uint32_t *counter_cell;
    uint32_t racer_offset, player_offset, frame_address;
    volatile uint32_t counter;
    uint8_t frame_side;
    int32_t count, frame, angle;
    double random_value, value, period;

    count = 2;
    do {
        TRANSITION_SELECT_AFTER_TYPE();
        TRANSITION_POSITION();
        TRANSITION_NOISE_X(g_raceTransitionBias);
        output[5] = 0x400;
        TRANSITION_NOISE_Z(g_raceTransitionBias);
        output[7] = 0x400;
        output[8] = 0;
        output[10] = 0;
        output[11] = 0;
        output[13] = 0x400;
        output[9] = 2;
        output[12] = 0x25800;
        output[14] = (uint32_t)g_raceTransitionBaseFrame;
        random_value = Random_GetUnitFloat() * g_raceTransitionSizeRange;
        TRANSITION_SELECT_RACER();
        output[15] = (uint32_t)(int32_t)(random_value + (double)*(const volatile int32_t *)(racer + 0x5b8u));
        output[16] = 0;
        angle = (int32_t)(Random_GetUnitFloat() * g_raceTransitionAngleRange - g_raceTransitionAngleBias);
        racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset);
        output[17] = (uint32_t)angle;
        TRANSITION_ROTATION();
        output[22] = 26;
        output[21] = 0;
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
    } while (--count);

    TRANSITION_SELECT_RACER();
    counter_cell = (volatile uint32_t *)(racer + 0x54cu);
    *counter_cell = *counter_cell + 1u;
    TRANSITION_SELECT_RACER();
    if (*(const volatile int32_t *)(racer + 0x53cu) == 2 &&
        ((uint8_t)*(const volatile uint32_t *)(racer + 0x54cu) & 10u) == 10u) {
        count = 10;
        do {
            TRANSITION_SELECT_AFTER_TYPE();
            TRANSITION_POSITION();
            output[4] = (uint32_t)(int32_t)((Random_GetUnitFloat() * g_raceTransitionBurstSpread - g_raceTransitionBurstBias) * g_raceTransitionFixed);
            output[5] = (uint32_t)(int32_t)(Random_GetUnitFloat() * g_raceTransitionFixed);
            output[6] = (uint32_t)(int32_t)((Random_GetUnitFloat() * g_raceTransitionBurstSpread - g_raceTransitionBurstBias) * g_raceTransitionFixed);
            output[8] = 0;
            output[7] = 0x400;
            output[9] = 4;
            output[11] = 0x99;
            output[12] = 0x32000;
            output[13] = 0x800;
            output[14] = (uint32_t)&g_raceSmokeFrames[9];
            output[10] = 0;
            random_value = Random_GetUnitFloat() * g_raceTransitionBurstSize;
            TRANSITION_SELECT_RACER();
            output[15] = (uint32_t)(int32_t)(random_value + (double)*(const volatile int32_t *)(racer + 0x5b8u));
            output[16] = 0;
            output[17] = (uint32_t)(int32_t)(Random_GetUnitFloat() * g_raceTransitionBurstAngle - g_raceTransitionAngleRange);
            TRANSITION_SELECT_RACER();
            TRANSITION_ROTATION();
            output[22] = 50;
            output[21] = 0;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--count);
    }
    player_offset = (uint32_t)g_ActiveVehicleIndex * 76u;
    if (*(const volatile int32_t *)((uint32_t)g_pGamePlayers + player_offset) == 3) {
        racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        period = g_raceTransitionFramePeriod;
        racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset);
        counter = *(const volatile uint32_t *)(racer + 0x54cu);
        frame_side = *(const volatile uint8_t *)(racer + 0x54cu);
        frame = (int32_t)(fmod((double)(int32_t)counter, period) * g_raceTransitionFrameScale);
        output[0] = 1;
        TRANSITION_POSITION();
        output[4] = 0;
        output[5] = 0;
        output[6] = 0;
        output[8] = 0;
        output[9] = 2;
        output[10] = 0;
        frame_address = (uint32_t)((frame_side & 8u) ? g_raceTransitionFramesB : g_raceTransitionFramesA);
        frame_address += (uint32_t)frame * 16u;
        output[11] = 0;
        output[13] = 0;
        output[14] = frame_address;
        output[7] = 0x400;
        output[12] = 0x4b000;
        output[16] = (uint32_t)-25;
        output[17] = (frame_side & 8u) ? 12u : (uint32_t)-12;
        output[15] = 0;
        TRANSITION_ROTATION();
        output[21] = 0;
        output[22] = 2;
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
    }
    player_offset = (uint32_t)g_ActiveVehicleIndex * 76u;
    if (*(const volatile int32_t *)((uint32_t)g_pGamePlayers + player_offset) == 8) {
        TRANSITION_THRUST(22);
        TRANSITION_THRUST(-22);
        TRANSITION_THRUST(22);
        TRANSITION_THRUST(-22);
    }
}
#undef TRANSITION_SELECT_RACER
#undef TRANSITION_SELECT_AFTER_TYPE
#undef TRANSITION_POSITION
#undef TRANSITION_ROTATION
#undef TRANSITION_NOISE_X
#undef TRANSITION_NOISE_Z
#undef TRANSITION_THRUST

#include "race_vehicle_transition_parent.h"
const volatile double g_raceTransitionDecay = 2.5; /* VA0047AAD0 */
const volatile double g_raceTransitionCameraLimit = 20.0; /* VA0047AAE0 */
const volatile double g_raceTransitionCameraScale = 10000.0; /* VA0047AAE8 */
const volatile float g_raceTransitionCameraFloor = 0.0f; /* VA0047AAF0 */
const volatile double g_raceTransitionForwardScale = 20000.0; /* VA0047AAF8 */
const volatile double g_raceTransitionLateralScale = 0.01; /* VA0047AB00 */
const volatile double g_raceTransitionEnergyLimit = 100.0; /* VA0047AB08 */
int32_t g_raceTransitionModelForces[12] = {
    110,250,125,280,220,210,370,200,190,375,380,145
}; /* VA004923E8: the AI override is integer element11, not binary32. */
double g_raceTransitionRecovery[12] = {
    0.55,0.4,0.6,0.4,0.45,0.4,0.4,0.5,0.55,0.4,0.4,0.4
}; /* VA00492508: consumed twelve-model view, unchecked indexing retained. */
typedef char RaceTransitionForceView48[(sizeof(g_raceTransitionModelForces) == 48) ? 1 : -1];
typedef char RaceTransitionRecoveryView96[(sizeof(g_raceTransitionRecovery) == 96) ? 1 : -1];

#define TRANSITION_PARENT_RACER() \
    racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset)
/* Same native live-X / converted-Z private _ftol contract as43320. */
#define TRANSITION_PARENT_SOUND(SAMPLE,VOLUME) \
    converted = (int32_t)*(const volatile double *)(racer + 0x50u); \
    __asm { mov ecx, racer } \
    __asm { fld qword ptr [ecx + 0x48] } \
    __asm { fild converted } \
    __asm { fstp source_z } \
    converted = (int32_t)_ftol(); \
    __asm { fild converted } \
    __asm { fstp source_x } \
    handle = Race_PlaySpatialSound(0,3,(SAMPLE),0,(VOLUME),22000,0,source_x,source_z); \
    *(volatile int32_t *)(racer + 0x544u) = handle

/* @original sub_00442EC0 (IGN_WIN.EXE @ 0x00442EC0, original source unknown)
 * @fidelity EXACT
 */
void sub_00442EC0(void)
{
    volatile uint8_t *racer, *camera;
    const volatile uint8_t *player;
    volatile uint32_t *energy_words;
    uint32_t racer_offset, camera_offset, player_offset;
    int32_t state, model, force, converted, handle;
    SoundVoice *voice;
    float source_x, source_z, correction;
    double value;

    TRANSITION_PARENT_RACER();
    if (*(const volatile int32_t *)(racer + 0x550u) == 1) {
        sub_00443320();
        TRANSITION_PARENT_RACER();
        handle = *(const volatile int32_t *)(racer + 0x544u);
        if (handle != 0) {
            voice = Audio_ResolveVoiceHandle(handle);
            if (voice != NULL) voice->frequency = 0;
        }
        TRANSITION_PARENT_RACER();
        TRANSITION_PARENT_SOUND(0,0xa000);
        TRANSITION_PARENT_RACER();
        *(volatile uint32_t *)(racer + 0x550u) = 0;
    }
    TRANSITION_PARENT_RACER();
    state = *(const volatile int32_t *)(racer + 0x53cu);
    if (state != 0) {
        *(volatile double *)(racer + 0x534u) = *(const volatile double *)(racer + 0x534u) - g_raceTransitionDecay;
        TRANSITION_PARENT_RACER();
        if (*(const volatile double *)(racer + 0x534u) <= 0.0) {
            energy_words = (volatile uint32_t *)(racer + 0x534u);
            energy_words[0] = 0;
            energy_words[1] = 0;
            TRANSITION_PARENT_RACER();
            *(volatile uint32_t *)(racer + 0x53cu) = 0;
            TRANSITION_PARENT_RACER();
            *(volatile uint32_t *)(racer + 0x54cu) = 0;
        }
        camera_offset = (uint32_t)g_ActiveVehicleIndex * 0x1d0u;
        value = g_raceTransitionCameraLimit;
        camera = (volatile uint8_t *)((uint32_t)g_pVehicleCameraStates + camera_offset);
        value = (value - *(const volatile double *)(camera + 0x98u)) * g_raceTransitionCameraScale;
        correction = (float)value;
        if (!(value >= (double)g_raceTransitionCameraFloor)) correction = 0.0f;
        TRANSITION_PARENT_RACER();
        state = *(const volatile int32_t *)(racer + 0x53cu);
        if (state == 1) {
            player_offset = (uint32_t)g_ActiveVehicleIndex * 76u;
            player = (const volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset);
            if (*(const volatile int32_t *)(player + 4u) == 1) {
                force = ((const volatile int32_t *)g_raceTransitionModelForces)[11];
            } else {
                model = *(const volatile int32_t *)player;
                force = *(const volatile int32_t *)((uint32_t)g_raceTransitionModelForces + (uint32_t)model * 4u);
            }
            *(volatile double *)(camera + 0xd8u) = (double)force * *(const volatile double *)(racer + 0x534u) +
                *(const volatile double *)(camera + 0xd8u) + (double)correction;
        } else if (state == 2) {
            *(volatile double *)(camera + 0xd8u) = *(const volatile double *)(racer + 0x534u) * g_raceTransitionForwardScale +
                *(const volatile double *)(camera + 0xd8u) + (double)correction;
            camera_offset = (uint32_t)g_ActiveVehicleIndex * 0x1d0u;
            camera = (volatile uint8_t *)((uint32_t)g_pVehicleCameraStates + camera_offset + 0x78u);
            TRANSITION_PARENT_RACER();
            *(volatile double *)camera = cos(*(const volatile double *)(racer + 0xf8u)) *
                *(const volatile double *)(racer + 0x534u) * g_raceTransitionLateralScale + *(const volatile double *)camera;
            camera_offset = (uint32_t)g_ActiveVehicleIndex * 0x1d0u;
            camera = (volatile uint8_t *)((uint32_t)g_pVehicleCameraStates + camera_offset + 0x80u);
            TRANSITION_PARENT_RACER();
            *(volatile double *)camera = sin(*(const volatile double *)(racer + 0xf8u)) *
                *(const volatile double *)(racer + 0x534u) * g_raceTransitionLateralScale + *(const volatile double *)camera;
        }
    } else {
        if (!(*(const volatile double *)(racer + 0x534u) >= g_raceTransitionEnergyLimit)) {
            player_offset = (uint32_t)g_ActiveVehicleIndex * 76u;
            player = (const volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset);
            model = *(const volatile int32_t *)player;
            value = *(const volatile double *)((uint32_t)g_raceTransitionRecovery + (uint32_t)model * 8u);
            *(volatile double *)(racer + 0x534u) = value + *(const volatile double *)(racer + 0x534u);
        } else if (*(const volatile double *)(racer + 0x534u) > g_raceTransitionEnergyLimit) {
            if (g_ActiveVehicleIndex == 0 || (g_IsSplitScreen == 1 && g_ActiveVehicleIndex == 1)) {
                TRANSITION_PARENT_SOUND(2,0x10000);
            }
            TRANSITION_PARENT_RACER();
            energy_words = (volatile uint32_t *)(racer + 0x534u);
            energy_words[0] = 0;
            energy_words[1] = 0x40590000u;
        }
    }
    TRANSITION_PARENT_RACER();
    if (*(const volatile int32_t *)(racer + 0x53cu) > 0) sub_00443640();
}
#undef TRANSITION_PARENT_RACER
#undef TRANSITION_PARENT_SOUND

#include "race_gear_selection.h"
const volatile double g_raceGearSpeedScale = 3.6; /* VA0047AC68 */
const volatile double g_raceGearAngleLow = -1.5707963267949; /* VA0047AC70 */
const volatile double g_raceGearAngleMiddle = 1.5707963267949; /* VA0047AC78 */
const volatile double g_raceGearAngleHigh = 4.7123889803847; /* VA0047AC80 */
/* Eleven producer slots, three 200-short rows per slot; see torque storage evidence. */
extern int16_t g_raceTorqueCurves[11][3][200]; /* VA0054F9F0, loader-zeroed */
typedef char RaceGearCurveView400[(sizeof(g_raceGearCurveOne) == 400) ? 1 : -1];
typedef char RaceTorqueModel1200[(sizeof(g_raceTorqueCurves[0]) == 1200) ? 1 : -1];
typedef char RaceTorqueView13200[(sizeof(g_raceTorqueCurves) == 13200) ? 1 : -1];

/* @original sub_00444E20 (IGN_WIN.EXE @ 0x00444E20, original source unknown)
 * @fidelity EXACT
 */
/* The previous complete-owner C body emitted 405 bytes. Keep its typed
 * locals and preserve the native private conversion/sound schedule; see
 * windows_vehicle_control_leaf.md for the assembly exception. */
__declspec(naked)
void sub_00444E20(int32_t player_index)
{
    volatile uint8_t *racer, *player;
    const volatile double *angle;
    uint32_t racer_offset, player_offset, sign, counter;
    int32_t index, gear, limit, converted;
    int32_t previous_gear;
    volatile int32_t count;
    int16_t second_curve;
    float source_x, source_z;

    __asm {
        sub esp, 4
        push ebx
        push esi
        mov esi, [esp + 0x10]
        push edi
        push ebp
        mov ecx, g_pVehicleCameraStates
        lea eax, [esi*8]
        sub eax, esi
        lea eax, [esi + eax*4]
        shl eax, 4
        fld qword ptr [eax + ecx + 0x98]
        fmul qword ptr g_raceGearSpeedScale
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 199
        jle gear_curve_index
        mov eax, 199
    gear_curve_index:
        mov cx, word ptr [g_raceTorqueCurves + eax*2 + 800]
        cmp word ptr [g_raceTorqueCurves + eax*2 + 400], cx
        jg gear_choose_first
        mov eax, esi
        shl eax, 8
        add eax, esi
        lea ecx, [eax + eax*8]
        mov eax, g_pGameRacerStates
        lea edx, [esi + ecx*2]
        fld qword ptr [eax + edx*4 + 0x90]
        fcomp qword ptr g_raceGearAngleLow
        lea ecx, [eax + edx*4 + 0x90]
        fnstsw ax
        test ah, 0x41
        jne gear_high_angle
        fld qword ptr [ecx]
        fcomp qword ptr g_raceGearAngleMiddle
        fnstsw ax
        test ah, 1
        jne gear_choose_second
    gear_high_angle:
        fld qword ptr [ecx]
        fcomp qword ptr g_raceGearAngleHigh
        fnstsw ax
        test ah, 0x41
        jne gear_choose_first
    gear_choose_second:
        mov ebx, 2
        jmp gear_compare_previous
    gear_choose_first:
        mov ebx, 1
    gear_compare_previous:
        mov eax, esi
        shl eax, 8
        add eax, esi
        lea ecx, [eax + eax*8]
        mov eax, g_pGameRacerStates
        lea edx, [esi + ecx*2]
        mov ebp, [eax + edx*4 + 0x27c]
        lea edi, [edx*4]
        lea eax, [esi + esi*8]
        cmp ebp, ebx
        lea edx, [esi + eax*2]
        mov eax, g_pGamePlayers
        lea ecx, [edx*4]
        je gear_reset_counter
        mov ebp, [eax + ecx + 0x10]
        inc ebp
        mov [eax + ecx + 0x10], ebp
        jmp gear_counter_limit
    gear_reset_counter:
        mov dword ptr [eax + ecx + 0x10], 0
    gear_counter_limit:
        add ecx, g_pGamePlayers
        mov edx, [ecx + 0x10]
        mov ebp, [ecx + 0x14]
        cmp ebp, edx
        jge gear_done
        mov esi, g_pGameRacerStates
        add esi, edi
        cmp [esi + 0x27c], ebx
        je gear_publish
        mov eax, [ecx + 4]
        cmp eax, 1
        je gear_publish
        fld qword ptr [esi + 0x50]
        call _ftol
        fld qword ptr [esi + 0x48]
        mov [esp + 0x10], eax
        sub esp, 4
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        call _ftol
        mov [esp + 0x14], eax
        sub esp, 4
        fild dword ptr [esp + 0x18]
        push 0
        push 22000
        push 0xd000
        push 0
        push 2
        push 4
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    gear_publish:
        mov eax, g_pGameRacerStates
        mov [eax + edi + 0x27c], ebx
    gear_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

#include "race_surface_voice.h"
const volatile double g_raceSurfaceVoiceCinematicTime = 120.0; /* VA0047AC88 */
const volatile double g_raceSurfaceVoiceDistanceScale = 0.8; /* VA0047AC90 */
const volatile double g_raceSurfaceVoiceRadius = 1500.0; /* VA0047AC98 */
const volatile double g_raceSurfaceVoiceAttenuationScale = 0.0006666666666666666; /* VA0047ACA0 */
const volatile double g_raceSurfaceVoiceSelectorPeriod = 10.0; /* VA0047ACA8 */
const volatile double g_raceSurfaceVoicePitchScale = 100.0; /* VA0047ACB0 */
const volatile double g_raceSurfaceVoiceVolumeScale = 0.01; /* VA0047ACB8 */
extern int32_t g_raceSurfaceVoiceRates[9];
typedef char RaceSurfaceVoiceRateView36[(sizeof(g_raceSurfaceVoiceRates) == 36) ? 1 : -1];

/* @original sub_00444FA0 (IGN_WIN.EXE @ 0x00444FA0, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_attached_burst_voice_native.md. */
__declspec(naked)
void sub_00444FA0(void)
{
    /* Borrowed native stack and outgoing-call view; no C storage is allocated. */
    typedef struct SurfaceVoiceNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t converted;
        void *return_address;
    } SurfaceVoiceNativeFrame;
    enum {
        SV_WORD=sizeof(unsigned int),
        SV_BASE=0,
        SV_FRAME_BYTES=offsetof(SurfaceVoiceNativeFrame,return_address)-SV_BASE,
        SV_LOCAL_BYTES=SV_FRAME_BYTES-4*SV_WORD,
        SV_CONVERTED=offsetof(SurfaceVoiceNativeFrame,converted),
        SV_CAMERA_Z=2*sizeof(float),
        SV_VOLUME=offsetof(SoundVoice,volume),
        SV_FREQUENCY=offsetof(SoundVoice,frequency)
    };
    typedef char SurfaceVoiceNativeFrameSize[(sizeof(SurfaceVoiceNativeFrame)==24)?1:-1];
    typedef char SurfaceVoiceNativeFrameFrame[(SV_WORD==4 && SV_FRAME_BYTES==20 && SV_LOCAL_BYTES==4)?1:-1];
    typedef char SurfaceVoiceNativeFrameFields[(SV_CONVERTED==16)?1:-1];
    typedef char SurfaceVoiceNativeFrameVoice[(SV_CAMERA_Z==8 && sizeof(g_TrackFlybyCameras)==420 && SV_VOLUME==12 && SV_FREQUENCY==16 && sizeof(SoundVoice)==36)?1:-1];
    __asm {
        sub esp, SV_LOCAL_BYTES
        push ebx
        push esi
        push edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        push ebp
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + esi*4 + 0x354]
        lea esi, [eax + esi*4]
        test edx, edx
        jne surface_mute_voices
        mov eax, dword ptr [esi + 0x358]
        test eax, eax
        jne surface_mute_voices
        mov eax, dword ptr [esi + 0x35c]
        test eax, eax
        jne surface_mute_voices
        mov eax, dword ptr [esi + 0x270]
        test eax, eax
        jne surface_mute_voices
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_raceSurfaceVoiceCinematicTime]
        fnstsw ax
        test ah, 1
        jne surface_follow_listener
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short surface_split_finish
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        je short surface_cinematic_gate
surface_split_finish:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short surface_follow_listener
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne short surface_follow_listener
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne short surface_follow_listener
surface_cinematic_gate:
        mov eax, dword ptr [g_CinematicCameraAngleState]
        cmp eax, 3
        je short surface_follow_listener
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x604]
        cmp ecx, 1
        je short surface_follow_listener
        fld qword ptr [esi]
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov ecx, dword ptr [g_CinematicCameraAngleState]
        lea eax, [eax + eax*2]
        add eax, ecx
        shl eax, 2
        fsub dword ptr [g_TrackFlybyCameras + eax + eax*4]
        lea edi, [eax + eax*4]
        fabs
        call _ftol
        fld qword ptr [esi + 0x10]
        fsub dword ptr [g_TrackFlybyCameras + SV_CAMERA_Z + edi]
        mov ebx, eax
        jmp short surface_finish_difference
surface_follow_listener:
        mov edi, dword ptr [g_leaderVehicle4949A4]
        mov eax, edi
        fld qword ptr [esi]
        shl edi, 8
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fsub qword ptr [eax + edi*4]
        lea edi, [eax + edi*4]
        fabs
        call _ftol
        fld qword ptr [esi + 0x10]
        fsub qword ptr [edi + 0x10]
        mov ebx, eax
surface_finish_difference:
        fabs
        call _ftol
        mov edi, eax
        test ebx, ebx
        jne short surface_scale_differences
        test edi, edi
        je short surface_square_distance
surface_scale_differences:
        mov dword ptr [esp + SV_CONVERTED], ebx
        fild dword ptr [esp + SV_CONVERTED]
        fmul qword ptr [g_raceSurfaceVoiceDistanceScale]
        call _ftol
        mov ebx, eax
        mov dword ptr [esp + SV_CONVERTED], edi
        fild dword ptr [esp + SV_CONVERTED]
        fmul qword ptr [g_raceSurfaceVoiceDistanceScale]
        call _ftol
        mov edi, eax
surface_square_distance:
        imul edi, edi
        imul ebx, ebx
        lea ecx, [ebx + edi]
        test ecx, ecx
        je short surface_first_zero
        mov dword ptr [esp + SV_CONVERTED], ecx
        fild dword ptr [esp + SV_CONVERTED]
        fsqrt
        fsubr qword ptr [g_raceSurfaceVoiceRadius]
        fmul qword ptr [g_raceSurfaceVoiceAttenuationScale]
        call _ftol
        jmp short surface_clamp_first
surface_first_zero:
        mov eax, 0x5dc
        sub eax, ecx
        mov ecx, 0x5dc
        cdq
        idiv ecx
surface_clamp_first:
        mov ebp, eax
        test ebp, ebp
        jge short surface_second_listener
        xor ebp, ebp
surface_second_listener:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short surface_select_rate
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne short surface_select_rate
        fld qword ptr [esi]
        mov eax, dword ptr [g_pGameRacerStates]
        fsub qword ptr [eax + 0x484c]
        fabs
        call _ftol
        imul eax, eax
        lea ecx, [eax*2]
        test ecx, ecx
        je short surface_second_zero
        mov dword ptr [esp + SV_CONVERTED], ecx
        fild dword ptr [esp + SV_CONVERTED]
        fsqrt
        fsubr qword ptr [g_raceSurfaceVoiceRadius]
        fmul qword ptr [g_raceSurfaceVoiceAttenuationScale]
        call _ftol
        jmp short surface_compare_listeners
surface_second_zero:
        mov eax, 0x5dc
        sub eax, ecx
        mov ecx, 0x5dc
        cdq
        idiv ecx
surface_compare_listeners:
        cmp ebp, eax
        jge short surface_select_rate
        mov ebp, eax
surface_select_rate:
        fild dword ptr [esi + 0x158]
        fld qword ptr [g_raceSurfaceVoiceSelectorPeriod]
        call _CIfmod
        call _ftol
        cmp eax, 9
        mov ebx, eax
        jne short surface_rate_ready
        mov ebx, 4
surface_rate_ready:
        fild dword ptr [g_raceSurfaceVoiceRates + ebx*4]
        fld qword ptr [esi + 0x118]
        fmul qword ptr [g_raceSurfaceVoicePitchScale]
        faddp st(1), st(0)
        call _ftol
        imul ebp, dword ptr [g_raceSurfaceVoiceRates + ebx*4]
        mov edi, eax
        mov dword ptr [esp + SV_CONVERTED], ebp
        fild dword ptr [esp + SV_CONVERTED]
        fmul qword ptr [esi + 0x118]
        fmul qword ptr [g_raceSurfaceVoiceVolumeScale]
        call _ftol
        cmp eax, 0x10000
        mov esi, eax
        jle short surface_volume_ready
        mov esi, 0x10000
surface_volume_ready:
        xor ebp, ebp
surface_voice_loop:
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        add ecx, ebp
        mov edx, dword ptr [eax + ecx*4 + 0x978]
        push edx
        call Audio_ResolveVoiceHandle
        add esp, 4
        test eax, eax
        je short surface_advance_voice
        mov dword ptr [eax + SV_FREQUENCY], edi
        cmp ebx, ebp
        mov dword ptr [eax + SV_VOLUME], esi
        je short surface_advance_voice
        mov dword ptr [eax + SV_VOLUME], 0
surface_advance_voice:
        inc ebp
        cmp ebp, 2
        jl short surface_voice_loop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, SV_LOCAL_BYTES
        ret
surface_mute_voices:
        xor esi, esi
        mov edi, 0x3e8
        xor ebx, ebx
surface_mute_loop:
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov edx, dword ptr [eax + ecx*4 + 0x978]
        push edx
        call Audio_ResolveVoiceHandle
        add esp, 4
        test eax, eax
        je short surface_advance_mute
        mov dword ptr [eax + SV_FREQUENCY], edi
        mov dword ptr [eax + SV_VOLUME], ebx
surface_advance_mute:
        inc esi
        cmp esi, 2
        jl short surface_mute_loop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, SV_LOCAL_BYTES
        ret
    }
}

#include "race_engine_voice.h"
const volatile double g_raceEngineVoiceCinematicTime = 120.0; /* VA0047ACC0 */
const volatile double g_raceEngineVoiceDistanceScale = 0.8; /* VA0047ACD0 */
const volatile double g_raceEngineVoiceRadius = 1500.0; /* VA0047ACD8 */
const volatile double g_raceEngineVoiceAttenuationScale = 0.0006666666666666666; /* VA0047ACE0 */
const volatile double g_raceEngineVoiceVolumeScale = 650.0; /* VA0047ACF0 */
const volatile double g_raceEngineVoiceGhostVolumeScale = 35000.0; /* VA0047ACF8 */

/* Convert the live squared distance before the original signed square root.
 * The secondary zero branch retains its integer quotient and FILD lifetime. */
#define ENGINE_VOICE_FACTOR(DEST, INTEGER_ZERO) do { \
    converted = (int32_t)_ftol(); \
    if (converted != 0) { \
        delta_x.integer = converted; \
        __asm { \
            __asm fild delta_x.integer \
            __asm fsqrt \
            __asm fsubr g_raceEngineVoiceRadius \
            __asm fmul g_raceEngineVoiceAttenuationScale \
            __asm fstp qword ptr DEST \
        } \
    } else if (INTEGER_ZERO) { \
        converted = (1500 - converted) / 1500; \
        delta_x.integer = converted; \
        __asm { \
            __asm fild delta_x.integer \
            __asm fstp qword ptr DEST \
        } \
    } else { \
        (DEST).words[0] = 0; \
        (DEST).words[1] = 0x3ff00000u; \
    } \
} while (0)
/* Keep the original hardware status in AX, without a separate C spill. */
#define ENGINE_VOICE_CLAMP(TAG) do { \
    __asm { \
        __asm fldz \
        __asm fcomp qword ptr factor \
        __asm fnstsw ax \
        __asm test ah, 41h \
        __asm jnz TAG##_keep \
        __asm xor eax, eax \
        __asm mov dword ptr factor, eax \
        __asm mov dword ptr factor+4, eax \
        __asm TAG##_keep: \
    } \
} while (0)
#define ENGINE_VOICE_MAXIMUM(TAG) do { \
    __asm { \
        __asm fld qword ptr factor \
        __asm fcomp qword ptr other_factor \
        __asm fnstsw ax \
        __asm test ah, 1 \
        __asm jz TAG##_keep \
        __asm mov eax, dword ptr other_factor+4 \
        __asm mov ecx, dword ptr other_factor \
        __asm mov dword ptr factor+4, eax \
        __asm mov dword ptr factor, ecx \
        __asm TAG##_keep: \
    } \
} while (0)

/* Original FP scratch lifetimes: X becomes the second factor, Z the first. */
#define factor delta_z
#define other_factor delta_x
/* @original sub_004452C0 (IGN_WIN.EXE @ 0x004452C0, original source unknown)
 * @fidelity EXACT
 */
void sub_004452C0(void)
{
    const volatile uint8_t *racer, *base;
    volatile SoundVoice *voice;
    volatile RaceEngineDouble delta_x, delta_z;
    uint32_t offset, low, high;
    int32_t converted, index, pitch, amplitude, frequency, handle;

    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
    if (*(const volatile int32_t *)(racer + 0x354u) != 0 ||
        *(const volatile int32_t *)(racer + 0x358u) != 0 ||
        *(const volatile int32_t *)(racer + 0x35cu) != 0) goto engine_disabled;
    __asm {
        fld g_RaceTimer
        fcomp g_raceEngineVoiceCinematicTime
        fnstsw ax
        test ah, 1
        jnz engine_follow
    }
    if (g_IsSplitScreen == 0) {
        base = g_pGameRacerStates;
        if (*(const volatile int32_t *)(base + 0x528u) == 1) goto engine_cinematic;
    }
    if (g_IsSplitScreen != 1) goto engine_follow;
    base = g_pGameRacerStates;
    if (*(const volatile int32_t *)(base + 0x528u) != 1 ||
        *(const volatile int32_t *)(base + 0x4d74u) != 1) goto engine_follow;
engine_cinematic:
    if (*(const volatile int32_t *)&g_CinematicCameraAngleState == 3) goto engine_follow;
    base = g_pGameRacerStates;
    if (*(const volatile int32_t *)(base + 0x604u) == 1) goto engine_follow;
    __asm {
        mov edx, racer
        fld qword ptr [edx]
        mov eax, g_CurrentTrackIndex
        mov ecx, g_CinematicCameraAngleState
        lea eax, [eax+eax*2]
        fld qword ptr [edx+10h]
        add eax, ecx
        shl eax, 2
        fsub dword ptr [g_TrackFlybyCameras+eax+eax*4+8]
        fxch st(1)
        fsub dword ptr [g_TrackFlybyCameras+eax+eax*4]
        fabs
        fstp qword ptr delta_x
        fabs
        fstp qword ptr delta_z
    }
    goto engine_distance;
engine_follow:
    __asm {
        mov ecx, g_leaderVehicle4949A4
        mov edx, racer
        fld qword ptr [edx]
        imul ecx, 484ch
        fld qword ptr [edx+10h]
        mov eax, g_pGameRacerStates
        fsub qword ptr [eax+ecx+10h]
        fxch st(1)
        fsub qword ptr [eax+ecx]
        fabs
        fstp qword ptr delta_x
        fabs
        fstp qword ptr delta_z
    }
engine_distance:
    high = delta_x.words[1]; low = delta_x.words[0];
    if (((high & 0x7fffffffu) | low) != 0) goto engine_scale;
    high = delta_z.words[1]; low = delta_z.words[0];
    if (((high & 0x7fffffffu) | low) == 0) goto engine_square;
engine_scale:
    __asm {
        fld qword ptr delta_x
        fmul g_raceEngineVoiceDistanceScale
        fld qword ptr delta_z
        fmul g_raceEngineVoiceDistanceScale
        fxch st(1)
        fstp qword ptr delta_x
        fstp qword ptr delta_z
    }
engine_square:
    __asm {
        fld qword ptr delta_x
        fmul qword ptr delta_x
        fld qword ptr delta_z
        fmul qword ptr delta_z
        faddp st(1), st(0)
    }
    ENGINE_VOICE_FACTOR(factor, 0);
    ENGINE_VOICE_CLAMP(engine_primary);
    if (g_IsSplitScreen == 1 && g_SplitScreenMode == 0) {
        __asm {
            mov edx, racer
            fld qword ptr [edx]
            fld qword ptr [edx+10h]
            mov eax, g_pGameRacerStates
            fsub qword ptr [eax+485ch]
            fxch st(1)
            fsub qword ptr [eax+484ch]
            fxch st(1)
            fabs
            fmul st(0), st(0)
            fxch st(1)
            fabs
            fmul st(0), st(0)
            faddp st(1), st(0)
        }
        ENGINE_VOICE_FACTOR(other_factor, 1);
        ENGINE_VOICE_MAXIMUM(engine_primary_max);
    }
    converted = (int32_t)*(const volatile double *)(racer + 0x288u);
    index = (int32_t)((uint32_t)converted * 2u);
    if (index > 199) index = 199;
    if (index < 1) index = 1;
    base = g_pGameRacerStates;
    pitch = *(const volatile int8_t *)((uint32_t)base + offset + (uint32_t)index + 0x658u);
    handle = *(const volatile int32_t *)(racer + 0x650u);
    frequency = pitch * 600 + 20000;
    voice = Audio_ResolveVoiceHandle(handle);
    if (voice != NULL) {
        voice->frequency = frequency;
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        base = g_pGameRacerStates;
        amplitude = *(const volatile int8_t *)((uint32_t)base + offset + (uint32_t)index + 0x71fu);
        delta_x.integer = amplitude;
        __asm {fild delta_x.integer}
        __asm {fmul qword ptr factor}
        __asm {fmul g_raceEngineVoiceVolumeScale}
        converted = (int32_t)_ftol();
        voice->volume = converted;
    }
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    base = g_pGameRacerStates;
    pitch = *(const volatile int8_t *)((uint32_t)base + offset + (uint32_t)index + 0x7e8u);
    frequency = pitch * 600 + 20000;
    base = g_pGameRacerStates;
    handle = *(const volatile int32_t *)((uint32_t)base + offset + 0x654u);
    voice = Audio_ResolveVoiceHandle(handle);
    if (voice != NULL) {
        voice->frequency = frequency;
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        base = g_pGameRacerStates;
        amplitude = *(const volatile int8_t *)((uint32_t)base + offset + (uint32_t)index + 0x8afu);
        delta_x.integer = amplitude;
        __asm {fild delta_x.integer}
        __asm {fmul qword ptr factor}
        __asm {fmul g_raceEngineVoiceVolumeScale}
        converted = (int32_t)_ftol();
        voice->volume = converted;
    }
    goto optional_engine;
engine_disabled:
    handle = *(const volatile int32_t *)(racer + 0x650u);
    voice = Audio_ResolveVoiceHandle(handle);
    if (voice != NULL) voice->volume = 0;
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    base = g_pGameRacerStates;
    handle = *(const volatile int32_t *)((uint32_t)base + offset + 0x654u);
    voice = Audio_ResolveVoiceHandle(handle);
    if (voice != NULL) voice->volume = 0;
optional_engine:
    if (g_raceOrderingModeFlag553068 != 1 || g_gameMode527F6C != 2) return;
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    racer = (const volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
    if (*(const volatile int32_t *)(racer + 0x354u) != 0 ||
        *(const volatile int32_t *)(racer + 0x358u) != 0 ||
        *(const volatile int32_t *)(racer + 0x35cu) != 0) goto optional_disabled;
    __asm {
        fld g_RaceTimer
        fcomp g_raceEngineVoiceCinematicTime
        fnstsw ax
        test ah, 1
        jnz optional_follow
    }
    if (g_IsSplitScreen == 0) {
        base = g_pGameRacerStates;
        if (*(const volatile int32_t *)(base + 0x528u) == 1) goto optional_cinematic;
    }
    if (g_IsSplitScreen != 1) goto optional_follow;
    base = g_pGameRacerStates;
    if (*(const volatile int32_t *)(base + 0x528u) != 1 ||
        *(const volatile int32_t *)(base + 0x4d74u) != 1) goto optional_follow;
optional_cinematic:
    /* The optional voice deliberately omits the angle3 and +604 exclusions. */
    __asm {
        mov eax, g_CurrentTrackIndex
        mov ecx, g_CinematicCameraAngleState
        mov edx, g_ghostDescriptors525E40
        lea eax, [eax+eax*2]
        fild dword ptr [edx+4]
        fild dword ptr [edx+0ch]
        add eax, ecx
        shl eax, 2
        fsub dword ptr [g_TrackFlybyCameras+eax+eax*4+8]
        fxch st(1)
        fsub dword ptr [g_TrackFlybyCameras+eax+eax*4]
        fabs
        fstp qword ptr delta_x
        fabs
        fstp qword ptr delta_z
    }
    goto optional_square;
optional_follow:
    __asm {
        mov ecx, g_leaderVehicle4949A4
        imul ecx, 484ch
        mov eax, g_pGameRacerStates
        add eax, ecx
        mov edx, g_ghostDescriptors525E40
        fild dword ptr [edx+4]
        fild dword ptr [edx+0ch]
        fxch st(1)
        fsub qword ptr [eax]
        fxch st(1)
        fsub qword ptr [eax+10h]
        fxch st(1)
        fabs
        fstp qword ptr delta_x
        fabs
        fstp qword ptr delta_z
    }
optional_square:
    __asm {
        fld qword ptr delta_x
        fmul qword ptr delta_x
        fld qword ptr delta_z
        fmul qword ptr delta_z
        faddp st(1), st(0)
    }
    ENGINE_VOICE_FACTOR(factor, 0);
    ENGINE_VOICE_CLAMP(engine_optional);
    if (g_IsSplitScreen == 1) {
        __asm {
            mov eax, g_ghostDescriptors525E40
            mov edx, g_pGameRacerStates
            fild dword ptr [eax+4]
            fild dword ptr [eax+0ch]
            fxch st(1)
            fsub qword ptr [edx+484ch]
            fxch st(1)
            fsub qword ptr [edx+485ch]
            fxch st(1)
            fabs
            fmul st(0), st(0)
            fxch st(1)
            fabs
            fmul st(0), st(0)
            faddp st(1), st(0)
        }
        ENGINE_VOICE_FACTOR(other_factor, 1);
        ENGINE_VOICE_MAXIMUM(engine_optional_max);
    }
    voice = Audio_ResolveVoiceHandle(g_raceOptionalVoice603AD8);
    if (voice != NULL) {
        __asm {fld qword ptr factor}
        __asm {fmul g_raceEngineVoiceGhostVolumeScale}
        converted = (int32_t)_ftol();
        voice->volume = converted;
    }
    return;
optional_disabled:
    /* The original repeats the same optional lookup and zero-volume write. */
    voice = Audio_ResolveVoiceHandle(g_raceOptionalVoice603AD8);
    if (voice != NULL) voice->volume = 0;
    voice = Audio_ResolveVoiceHandle(g_raceOptionalVoice603AD8);
    if (voice != NULL) voice->volume = 0;
}
#undef ENGINE_VOICE_FACTOR
#undef ENGINE_VOICE_CLAMP
#undef ENGINE_VOICE_MAXIMUM

#undef factor
#undef other_factor

#include "race_powertrain.h"
const volatile double g_racePowertrainSpeedScale = 3.6; /* VA0047AA28 */
const volatile double g_racePowertrainFinishDelay = 0.4; /* VA0047AA30 */
const volatile double g_racePowertrainAngleLow = 1.5707963267949; /* VA0047AA38 */
const volatile double g_racePowertrainAngleHigh = 4.7123889803847; /* VA0047AA40 */
const volatile double g_racePowertrainSlipSpeed = 2.0; /* VA0047AA48 */
const volatile double g_racePowertrainBoostInterval = 182.0; /* VA0047AA50 */
const volatile double g_racePowertrainRpmLimit = 1.5; /* VA0047AA58 */
const volatile double g_racePowertrainForceScale = 1000.0; /* VA0047AA70 */
const volatile double g_racePowertrainThrottleScale = 0.01; /* VA0047AA78 */
const volatile double g_racePowertrainForceBlend = 0.2; /* VA0047AA80 */
const volatile double g_racePowertrainCoastScale = 500.0; /* VA0047AA88 */
const volatile double g_racePowertrainTimerSentinel = -1.0; /* VA0047AA90 */
const volatile double g_racePowertrainRpmScale = 66.0; /* VA0047AA98 */
const volatile double g_racePowertrainRpmBlend = 0.16666666666666666; /* VA0047AAA0 */
const volatile double g_racePowertrainRpmSpeed = 60.0; /* VA0047AAA8 */
const volatile double g_racePowertrainRpmTarget = 100.0; /* VA0047AAB0 */
int32_t g_racePowertrainParameters[12][3][8] = {
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 30, 50, 60, 90, 0, 199, -50},
        {0, 15, 80, 50, 131, 0, 199, -34},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 20, 50, 45, 100, 0, 199, -50},
        {0, 5, 90, 50, 135, 0, 199, -30},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 35, 50, 50, 85, 0, 199, -50},
        {0, 20, 80, 40, 122, 0, 199, -30},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 15, 60, 50, 105, 0, 199, -50},
        {0, 5, 100, 50, 130, 0, 199, -40},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 25, 50, 50, 95, 0, 199, -50},
        {0, 5, 90, 50, 131, 0, 199, -37},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 95, 50, 80, 90, 0, 199, -50},
        {0, 60, 90, 60, 129, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 80, 60, 60, 100, 0, 199, -50},
        {0, 30, 90, 60, 136, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 20, 60, 40, 100, 0, 199, -50},
        {0, 10, 100, 50, 126, 0, 199, -35},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 110, 50, 85, 95, 0, 199, -50},
        {0, 60, 80, 50, 124, 0, 199, -40},
    },
    {
        {0, 10, 30, 20, 50, 0, 199, -50},
        {0, 30, 50, 50, 105, 0, 199, -50},
        {0, 5, 90, 50, 137, 0, 199, -30},
    },
    {
        {0, 10, 30, 20, 50, 0, 199, -50},
        {0, 60, 70, 80, 110, 0, 199, -50},
        {0, 50, 90, 90, 140, 0, 199, -25},
    },
    {
        {0, 30, 30, 30, 60, 0, 199, -50},
        {0, 70, 60, 50, 100, 0, 199, -50},
        {0, 30, 90, 60, 135, 0, 199, -40},
    },
}; /* VA00492568; eleven models and the three alternate driver curves */
double g_racePowertrainStyleDivisors[4] = {1.0, 1.15, 1.3, 1.3}; /* VA004929E8 */
volatile int32_t g_racePowertrainBoostEnabled = 1; /* VA004949C0 */
typedef char RacePowertrainRow32[(sizeof(g_racePowertrainParameters[0][0]) == 32) ? 1 : -1];
typedef char RacePowertrainParameters1152[(sizeof(g_racePowertrainParameters) == 1152) ? 1 : -1];
typedef char RacePowertrainDivisors32[(sizeof(g_racePowertrainStyleDivisors) == 32) ? 1 : -1];

#define POWERTRAIN_RACER() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset); \
} while (0)
#define POWERTRAIN_PLAYER() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 76u; \
    player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + offset); \
} while (0)
#define POWERTRAIN_CAMERA() do { \
    offset = (uint32_t)g_ActiveVehicleIndex * 0x1d0u; \
    camera = (volatile uint8_t *)((uint32_t)g_pVehicleCameraStates + offset); \
} while (0)
#define POWERTRAIN_WORD(p, n) (*(volatile int32_t *)((p) + (n)))

/* @original sub_00442670 (IGN_WIN.EXE @ 0x00442670, original source unknown)
 * @fidelity EXACT
 */
void sub_00442670(int32_t throttle, int32_t mode)
{
    volatile uint8_t *racer, *player, *camera;
    const volatile int16_t *curve;
    const volatile int32_t *parameter;
    uint32_t offset, player_offset, racer_offset, model, sign;
    int32_t converted, index, temporary, limit, gear, torque;
    volatile int32_t count;
    uint16_t status;
    RacePowertrainValue scratch;

    racer_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
    player_offset = (uint32_t)g_ActiveVehicleIndex * 76u;
    player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset);
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset);
    model = (uint32_t)POWERTRAIN_WORD(player, 0);
    gear = POWERTRAIN_WORD(racer, 0x27c);
    curve = (const volatile int16_t *)((uint32_t)g_raceTorqueCurves +
        (model * 3u + (uint32_t)gear) * 400u);
    POWERTRAIN_CAMERA();
    __asm {
        mov eax, camera
        fld qword ptr [eax + 0x98]
        fmul qword ptr g_racePowertrainSpeedScale
    }
    converted = (int32_t)_ftol();
    sign = 0u - ((uint32_t)converted >> 31);
    converted = (int32_t)(((uint32_t)converted ^ sign) - sign);
    if (POWERTRAIN_WORD(player, 8) == 2 && mode == 1) {
        if (throttle < 50) throttle = 0;
        else throttle = (int32_t)((uint32_t)throttle * 2u - 50u);
    }
    if (POWERTRAIN_WORD(racer, 0x528) == 1 && POWERTRAIN_WORD(racer, 0x604) == 0) {
        temporary = (int32_t)((uint32_t)*(const volatile int32_t *)&g_NumRacers -
            (uint32_t)POWERTRAIN_WORD(racer, 0x3a0));
        __asm {
            mov eax, racer
            fild temporary
            fmul qword ptr g_racePowertrainFinishDelay
            fadd qword ptr [eax + 0x3a4]
            fcomp qword ptr g_raceTime553090
            fnstsw status
        }
        if (status & 0x100) throttle = 0;
    }
    offset = (uint32_t)g_raceTrackStyle563CE8 * 8u;
    parameter = (const volatile int32_t *)((uint32_t)g_racePowertrainStyleDivisors + offset);
    __asm {
        mov eax, parameter
        fild converted
        fdiv qword ptr [eax]
    }
    index = (int32_t)_ftol();
    if (index > 199) index = 199;
    __asm {
        mov eax, racer
        fld qword ptr [eax + 0x90]
        fcomp qword ptr g_racePowertrainAngleLow
        fnstsw status
    }
    if (!(status & 0x4100)) {
        __asm {
            mov eax, racer
            fld qword ptr [eax + 0x90]
            fcomp qword ptr g_racePowertrainAngleHigh
            fnstsw status
        }
        if (status & 0x100) {
            __asm {
                mov eax, racer
                fld qword ptr [eax + 0x118]
                fcomp qword ptr g_racePowertrainSlipSpeed
                fnstsw status
            }
            if (!(status & 0x4100) && throttle > 0) {
                POWERTRAIN_WORD(racer, 0x2f8) = 10;
                index = 0;
            }
        }
    }
    torque = *(const volatile int16_t *)((uint32_t)curve + (uint32_t)index * 2u);
    if (torque <= 3) {
        POWERTRAIN_RACER();
        POWERTRAIN_WORD(racer, 0x520) = (int32_t)((uint32_t)POWERTRAIN_WORD(racer, 0x520) + 1u);
        POWERTRAIN_RACER();
        count = POWERTRAIN_WORD(racer, 0x520);
        limit = POWERTRAIN_WORD(racer, 0x51c);
        if (!((int32_t)((uint32_t)limit * 8u + 15u) > count)) {
            POWERTRAIN_WORD(racer, 0x51c) = (int32_t)((uint32_t)limit + 1u);
            POWERTRAIN_RACER();
            POWERTRAIN_WORD(racer, 0x520) = 0;
        }
    } else {
        POWERTRAIN_RACER();
        count = POWERTRAIN_WORD(racer, 0x51c);
        if (count > 0) POWERTRAIN_WORD(racer, 0x51c) = count / 2;
    }
    if (g_racePowertrainBoostEnabled == 1) {
        POWERTRAIN_PLAYER();
        if (POWERTRAIN_WORD(player, 4) == 0 && g_gameMode527F6C != 2) {
            POWERTRAIN_RACER();
            __asm {
                mov eax, racer
                fld qword ptr [eax + 0x59c]
                fadd qword ptr g_racePowertrainBoostInterval
                fcomp qword ptr g_raceOrderingElapsedTime5285D8
                fnstsw status
            }
            if (status & 0x100) {
                temporary = (int32_t)((uint32_t)POWERTRAIN_WORD(racer, 0x39c) - 1u);
                __asm {
                    mov eax, racer
                    fild temporary
                    fmul qword ptr g_racePowertrainRpmLimit
                    fstp qword ptr [eax + 0x594]
                }
                POWERTRAIN_RACER();
                POWERTRAIN_WORD(racer, 0x5a0) = *(const volatile int32_t *)((uint32_t)&g_raceOrderingElapsedTime5285D8 + 4u);
                POWERTRAIN_WORD(racer, 0x59c) = *(const volatile int32_t *)&g_raceOrderingElapsedTime5285D8;
            }
        } else {
            POWERTRAIN_RACER();
            POWERTRAIN_WORD(racer, 0x594) = 0;
            POWERTRAIN_WORD(racer, 0x598) = 0;
        }
    }
    POWERTRAIN_CAMERA();
    __asm {
        mov eax, camera
        fldz
        fcomp qword ptr [eax + 0x98]
        fnstsw status
    }
    if (status & 0x100) {
        POWERTRAIN_RACER();
        if (POWERTRAIN_WORD(racer, 0x27c) == 0) {
            scratch.words[0] = 0;
            scratch.words[1] = 0xc0d86a00u;
            goto powertrain_force_ready;
        }
    }
    POWERTRAIN_RACER();
    torque = *(const volatile int16_t *)((uint32_t)curve + (uint32_t)index * 2u);
    __asm {
        mov eax, racer
        fild dword ptr [eax + 0x524]
    }
    temporary = (int32_t)((uint32_t)POWERTRAIN_WORD(racer, 0x51c) + (uint32_t)torque);
    __asm {
        mov eax, racer
        fild temporary
        fild throttle
        fxch st(2)
        faddp st(1), st(0)
        fxch st(1)
        fmul qword ptr g_racePowertrainThrottleScale
        fxch st(1)
        fadd qword ptr [eax + 0x594]
        fmul qword ptr g_racePowertrainForceScale
        fmulp st(1), st(0)
        fstp scratch.value
    }
powertrain_force_ready:
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
    POWERTRAIN_WORD(racer, 0x5a8) = (throttle > 50) ? 1 : 0;
    __asm {
        fldz
        fcomp qword ptr g_RaceTimer_P2
        fnstsw status
    }
    if (!(status & 0x4100)) {
        POWERTRAIN_CAMERA();
        __asm {
            mov eax, camera
            fld scratch.value
            fsub qword ptr [eax + 0xd8]
            fmul qword ptr g_racePowertrainForceBlend
            fadd qword ptr [eax + 0xd8]
            fstp qword ptr [eax + 0xd8]
        }
    }
    if (throttle == 0) {
        POWERTRAIN_CAMERA();
        __asm {
            mov eax, camera
            fld qword ptr [eax + 0x98]
            fmul qword ptr g_racePowertrainCoastScale
            fchs
            fstp qword ptr [eax + 0xd8]
        }
    }
    POWERTRAIN_CAMERA();
    if (POWERTRAIN_WORD(camera, 0xa8) == 1) {
        POWERTRAIN_RACER();
        if (POWERTRAIN_WORD(racer, 0x270) == 0) POWERTRAIN_WORD(racer, 0x2f8) = 30;
    }
    POWERTRAIN_PLAYER();
    count = POWERTRAIN_WORD(player, 4);
    if (count != 1) {
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        __asm { fild index }
        model = (uint32_t)POWERTRAIN_WORD(player, 0);
        racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
        gear = POWERTRAIN_WORD(racer, 0x27c);
        parameter = (const volatile int32_t *)((uint32_t)g_racePowertrainParameters +
            (model * 3u + (uint32_t)gear) * 32u + 16u);
    } else {
        offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu;
        __asm { fild index }
        racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
        gear = POWERTRAIN_WORD(racer, 0x27c);
        parameter = (const volatile int32_t *)((uint32_t)g_racePowertrainParameters +
            11u * 96u + (uint32_t)gear * 32u + 16u);
    }
    __asm {
        mov eax, parameter
        fild dword ptr [eax]
        fdivp st(1), st(0)
        fcom qword ptr g_racePowertrainRpmLimit
        fstp scratch.value
        fnstsw status
    }
    if (count != 1) {
        if (status & 0x4100) {
            if (POWERTRAIN_WORD(racer, 0x270) != 1) {
                __asm {
                    fld qword ptr g_RaceTimer_P2
                    fcomp qword ptr g_racePowertrainTimerSentinel
                    fnstsw status
                }
                if (status & 0x4000) {
                    __asm {
                        mov eax, racer
                        fld scratch.value
                        fmul qword ptr g_racePowertrainRpmScale
                        fstp qword ptr [eax + 0x288]
                    }
                    goto powertrain_local_rpm_ready;
                }
            }
            sign = 0u - ((uint32_t)throttle >> 31);
            temporary = (int32_t)(((uint32_t)throttle ^ sign) - sign);
            __asm {
                mov eax, racer
                fild temporary
                fsub qword ptr [eax + 0x288]
                fmul qword ptr g_racePowertrainRpmBlend
                fadd qword ptr [eax + 0x288]
                fstp qword ptr [eax + 0x288]
            }
        }
powertrain_local_rpm_ready:
        POWERTRAIN_RACER();
        if (POWERTRAIN_WORD(racer, 0x298) == 1) {
            __asm {
                mov eax, racer
                fld qword ptr [eax + 0x118]
                fcomp qword ptr g_racePowertrainRpmSpeed
                fnstsw status
            }
            if (status & 0x100) {
                __asm {
                    mov eax, racer
                    fld qword ptr g_racePowertrainRpmTarget
                    fsub qword ptr [eax + 0x288]
                    fmul qword ptr g_racePowertrainRpmBlend
                    fadd qword ptr [eax + 0x288]
                    fstp qword ptr [eax + 0x288]
                }
            }
        }
        POWERTRAIN_RACER();
        if (POWERTRAIN_WORD(racer, 0x528) == 1) {
            __asm {
                mov eax, racer
                fld qword ptr [eax + 0x288]
                fchs
                fmul qword ptr g_racePowertrainRpmBlend
                fadd qword ptr [eax + 0x288]
                fstp qword ptr [eax + 0x288]
            }
        }
    } else {
        if (status & 0x4100) {
            if (POWERTRAIN_WORD(racer, 0x270) == 1 && throttle > 80) {
                __asm {
                    mov eax, racer
                    fild throttle
                    fsub qword ptr [eax + 0x288]
                    fmul qword ptr g_racePowertrainRpmBlend
                    fadd qword ptr [eax + 0x288]
                    fstp qword ptr [eax + 0x288]
                }
            } else {
                __asm {
                    mov eax, racer
                    fld scratch.value
                    fmul qword ptr g_racePowertrainRpmScale
                    fstp qword ptr [eax + 0x288]
                }
            }
        }
        POWERTRAIN_RACER();
        if (POWERTRAIN_WORD(racer, 0x298) == 1) {
            __asm {
                mov eax, racer
                fld qword ptr [eax + 0x118]
                fcomp qword ptr g_racePowertrainRpmSpeed
                fnstsw status
            }
            if (status & 0x100) {
                __asm {
                    mov eax, racer
                    fld qword ptr g_racePowertrainRpmTarget
                    fsub qword ptr [eax + 0x288]
                    fmul qword ptr g_racePowertrainRpmBlend
                    fadd qword ptr [eax + 0x288]
                    fstp qword ptr [eax + 0x288]
                }
            }
        }
    }
}
#undef POWERTRAIN_RACER
#undef POWERTRAIN_PLAYER
#undef POWERTRAIN_CAMERA
#undef POWERTRAIN_WORD

#include "race_vehicle_control_sink.h"
const volatile double g_raceControlAngleLow = -1.5707963267949; /* VA0047A9F0 */
const volatile double g_raceControlAngleMiddle = 1.5707963267949; /* VA0047A9F8 */
const volatile double g_raceControlAngleHigh = 4.7123889803847; /* VA0047AA00 */
const volatile double g_raceControlSpeedLimit = 2.0; /* VA0047AA08 */
const volatile double g_raceControlEnergyLimit = 100.0; /* VA0047AA10 */
const volatile double g_raceControlWarningLimit = 20.0; /* VA0047AA20 */
extern volatile uint32_t g_raceControlRawFirst; /* VA00563D58 */
extern volatile uint32_t g_raceControlRawSecond; /* VA00563D5C */
typedef char RaceControlCache176[(sizeof(g_variable5531D0) == 176) ? 1 : -1];
#define CONTROL_RACER() do { \
    control_offset = (uint32_t)g_ActiveVehicleIndex * 0x484cu; \
    racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + control_offset); \
} while (0)
#define CONTROL_PLAYER() do { \
    control_offset = (uint32_t)g_ActiveVehicleIndex * 76u; \
    player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + control_offset); \
} while (0)
#define CONTROL_WORD(p, n) (*(volatile int32_t *)((p) + (n)))
/* Build the native nine-slot sound call without permanent float argument locals. */
#define CONTROL_PLAY_SOUND(GROUP, SAMPLE, VOLUME) \
    __asm { mov ecx, racer } \
    __asm { fld qword ptr [ecx + 0x50] } \
    __asm { call _ftol } \
    __asm { mov ecx, racer } \
    __asm { fld qword ptr [ecx + 0x48] } \
    __asm { push eax } \
    __asm { fild dword ptr [esp] } \
    __asm { fstp dword ptr [esp] } \
    __asm { call _ftol } \
    __asm { push eax } \
    __asm { fild dword ptr [esp] } \
    __asm { fstp dword ptr [esp] } \
    __asm { push 0 } \
    __asm { push 22000 } \
    __asm { push VOLUME } \
    __asm { push 0 } \
    __asm { push SAMPLE } \
    __asm { push GROUP } \
    __asm { push 0 } \
    __asm { call Race_PlaySpatialSound } \
    __asm { add esp, 36 }

/* @original sub_00442030 (IGN_WIN.EXE @ 0x00442030, original source unknown)
 * @fidelity EXACT
 */
void sub_00442030(uint32_t first, uint32_t second, int32_t steering, int32_t action)
{
    volatile uint8_t *racer, *player;
    volatile uint32_t *cache;
    volatile SoundVoice *voice;
    uint32_t control_offset;
    int32_t converted, gear;

    control_offset = (uint32_t)g_ActiveVehicleIndex * 16u;
    g_raceControlRawFirst = first;
    g_raceControlRawSecond = second;
    cache = (volatile uint32_t *)((uint32_t)g_variable5531D0 + control_offset);
    if (first == 0x1f02u) {
        first = cache[0];
        second = cache[1];
        steering = (int32_t)cache[2];
        action = (int32_t)cache[3];
    } else {
        cache[0] = first;
        cache[1] = second;
        cache[2] = (uint32_t)steering;
        cache[3] = (uint32_t)action;
    }
    CONTROL_RACER();
    if (CONTROL_WORD(racer, 0x27c) > 0) {
        sub_00442670((int32_t)first, 1);
    } else {
        CONTROL_PLAYER();
        if (CONTROL_WORD(player, 12) == 0) converted = (int32_t)(0u - first);
        else converted = (int32_t)(0u - second);
        sub_00442670(converted, 0);
    }
    sub_00442EC0();
    CONTROL_PLAYER();
    if (CONTROL_WORD(player, 0) == 8) sub_00444450();
    sub_00444FA0();
    sub_004452C0();
    CONTROL_PLAYER();
    if (CONTROL_WORD(player, 12) == 0) {
        Race_UpdateVehicleCamera((int32_t)second);
    } else {
        Race_UpdateVehicleCamera(0);
        CONTROL_RACER();
        __asm {
            mov ecx, racer
            fld qword ptr [ecx + 0x90]
            fcomp qword ptr g_raceControlAngleLow
            fnstsw ax
            test ah, 0x41
            jnz control_high_check
            fld qword ptr [ecx + 0x90]
            fcomp qword ptr g_raceControlAngleMiddle
            fnstsw ax
            test ah, 1
            jnz control_speed_check
        }
control_high_check:
        __asm {
            mov ecx, racer
            fld qword ptr [ecx + 0x90]
            fcomp qword ptr g_raceControlAngleHigh
            fnstsw ax
            test ah, 0x41
            jnz control_braking
        }
control_speed_check:
        __asm {
            mov eax, dword ptr g_ActiveVehicleIndex
            imul eax, eax, 0x1d0
            mov ecx, dword ptr g_pVehicleCameraStates
            add ecx, eax
            fld qword ptr [ecx + 0x98]
            fcomp qword ptr g_raceControlSpeedLimit
            fnstsw ax
            test ah, 0x41
            jnz control_braking
        }
        Race_UpdateVehicleCamera((int32_t)second);
        goto control_acceleration;
control_braking:
        if ((int32_t)second > 5) {
            if (CONTROL_WORD(racer, 0x27c) != 0) {
                CONTROL_PLAYER();
                if (CONTROL_WORD(player, 4) != 1) {
                    CONTROL_PLAY_SOUND(4, 2, 0xd000);
                }
            }
            CONTROL_RACER();
            CONTROL_WORD(racer, 0x27c) = 0;
        }
control_acceleration:
        if ((int32_t)first > 50) {
            CONTROL_RACER();
            gear = CONTROL_WORD(racer, 0x27c);
            if (gear == 0) {
                /* The original redundant gear!=1 test follows the zero test. */
                if (gear != 1) {
                    CONTROL_PLAYER();
                    if (CONTROL_WORD(player, 4) != 1) {
                        CONTROL_PLAY_SOUND(4, 2, 0xd000);
                    }
                }
                CONTROL_RACER();
                CONTROL_WORD(racer, 0x27c) = 1;
            }
        }
    }
    Race_UpdateCameraSmoothing(steering);
    if (action == 1) {
        CONTROL_RACER();
        __asm {
            mov ecx, racer
            fld qword ptr [ecx + 0x534]
            fcomp qword ptr g_raceControlEnergyLimit
            fnstsw ax
            test ah, 1
            jnz control_warning
        }
        if (CONTROL_WORD(racer, 0x53c) != 0) goto control_warning;
        __asm {
            fldz
            fcomp qword ptr g_RaceTimer_P2
            fnstsw ax
            test ah, 0x41
            jnz control_warning
        }
        if (CONTROL_WORD(racer, 0x528) != 0) goto control_warning;
        CONTROL_WORD(racer, 0x53c) = 1;
        CONTROL_RACER();
        CONTROL_WORD(racer, 0x548) = 0;
        sub_00443320();
        CONTROL_RACER();
        converted = CONTROL_WORD(racer, 0x544);
        if (converted != 0) {
            voice = Audio_ResolveVoiceHandle(converted);
            if (voice != NULL) voice->frequency = 0;
        }
        CONTROL_RACER();
        CONTROL_PLAY_SOUND(3, 0, 0xa000);
        __asm {
            mov ecx, racer
            mov dword ptr [ecx + 0x544], eax
        }
        goto control_cooldown;
control_warning:
        if (CONTROL_WORD(racer, 0x53c) != 0) goto control_cooldown;
        if (CONTROL_WORD(racer, 0x548) > 0) goto control_cooldown;
        __asm {
            mov ecx, racer
            fld qword ptr [ecx + 0x534]
            fcomp qword ptr g_raceControlWarningLimit
            fnstsw ax
            test ah, 0x41
            jnz control_cooldown
        }
        CONTROL_PLAYER();
        if (CONTROL_WORD(player, 4) == 1) goto control_cooldown;
        CONTROL_PLAY_SOUND(3, 1, 0x5000);
        __asm {
            mov ecx, racer
            mov dword ptr [ecx + 0x544], eax
        }
        CONTROL_RACER();
        CONTROL_WORD(racer, 0x548) = 30;
control_cooldown:
        CONTROL_RACER();
        converted = CONTROL_WORD(racer, 0x548);
        if (converted > 0) CONTROL_WORD(racer, 0x548) = (int32_t)((uint32_t)converted - 1u);
    } else if (action == 2) {
        CONTROL_RACER();
        CONTROL_WORD(racer, 0x53c) = 2;
        CONTROL_RACER();
        CONTROL_WORD(racer, 0x548) = 0;
        sub_00443320();
        CONTROL_RACER();
        converted = CONTROL_WORD(racer, 0x544);
        if (converted != 0) {
            voice = Audio_ResolveVoiceHandle(converted);
            if (voice != NULL) voice->frequency = 0;
        }
        CONTROL_RACER();
        CONTROL_PLAY_SOUND(3, 15, 0x10000);
        __asm {
            mov ecx, racer
            mov dword ptr [ecx + 0x544], eax
        }
    }
}
#undef CONTROL_PLAY_SOUND
#undef CONTROL_RACER
#undef CONTROL_PLAYER
#undef CONTROL_WORD
const volatile double g_raceCameraFinishDelay = 0.4; /* VA0047AAB8 */
const volatile double g_raceCameraTimerSentinel = -1.0; /* VA0047AAC0 */
const volatile double g_raceCameraSpeedLimit = 2.0; /* VA0047AAC8 */
const volatile double g_raceSmoothingTimeScale = 0.01; /* VA0047AC30 */
const volatile double g_raceSmoothingResponse = 4.0; /* VA0047AC38 */
const volatile double g_raceSmoothingBlend = 0.1; /* VA0047AC40 */
const volatile double g_raceSmoothingBase = 0.3; /* VA0047AC48 */
const volatile double g_raceSmoothingNumerator = 5.0; /* VA0047AC50 */
const volatile double g_raceSmoothingZero = 0.0; /* VA0047AC58 */
const volatile double g_raceSmoothingHalf = 0.5; /* VA0047AC60 */

#include "race_particle_integrators.h"
const volatile double g_racePointParticleScale = 0.0009765625; /* VA0047A0F0 */
/* Original writable particle movement diagnostics at VA 0x004993B4. */
typedef struct RaceParticleErrorText {
    char sprite[35];
    uint8_t sprite_zeros[1];
    char point[35];
    uint8_t point_zeros[1];
    char billboard_point[34];
    uint8_t billboard_point_zeros[2];
    char flying_parts[36];
    char lightning[34];
    uint8_t lightning_zeros[2];
    char water_splash[36];
    char weather[31];
    uint8_t weather_zeros[1];
} RaceParticleErrorText;
RaceParticleErrorText g_raceParticleErrors = {
    "FEL VID LI_MOVEOBJECT TRAN SPRITE\n",
    {0},
    "FEL VID LI_MOVEOBJECT HANDLE PLOT\n",
    {0},
    "FEL VID LI_MOVEOBJECT SUPER PLOT\n",
    {0},
    "FEL VID LI_MOVEOBJECT FLYING PARTS\n",
    "FEL VID LI_MOVEOBJECT LIGHTENING\n",
    {0},
    "FEL VID LI_MOVEOBJECT WATER SPLASH\n",
    "FEL VID LI_MOVEOBJECT WEATHER\n",
    {0}
};
enum {
    PARTICLE_ERROR_SPRITE = offsetof(RaceParticleErrorText, sprite),
    PARTICLE_ERROR_POINT = offsetof(RaceParticleErrorText, point),
    PARTICLE_ERROR_BILLBOARD_POINT = offsetof(RaceParticleErrorText, billboard_point),
    PARTICLE_ERROR_WATER_SPLASH = offsetof(RaceParticleErrorText, water_splash)
};
typedef char RaceParticleErrorLayout[(sizeof(RaceParticleErrorText) == 248 &&
    offsetof(RaceParticleErrorText, sprite) == 0x0 &&
    offsetof(RaceParticleErrorText, point) == 0x24 &&
    offsetof(RaceParticleErrorText, billboard_point) == 0x48 &&
    offsetof(RaceParticleErrorText, flying_parts) == 0x6c &&
    offsetof(RaceParticleErrorText, lightning) == 0x90 &&
    offsetof(RaceParticleErrorText, water_splash) == 0xb4 &&
    offsetof(RaceParticleErrorText, weather) == 0xd8) ? 1 : -1];

/* @original sub_0042E860 (IGN_WIN.EXE @ 0x0042E860, original source unknown)
 * @fidelity EXACT
 */
/* Complete native register/frame/publication schedule after whole-owner C
 * controls remain different; see windows_particle_ghost_hud_native.md. */
__declspec(naked)
void sub_0042E860(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native save/local/caller view; no storage is allocated by C. */
    typedef struct PointParticleNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t cached_z, growth;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } PointParticleNativeFrame;
    enum {
        PP_LOCAL_BYTES = offsetof(PointParticleNativeFrame,return_address)-offsetof(PointParticleNativeFrame,cached_z),
        PP_CACHED_Z = offsetof(PointParticleNativeFrame,cached_z),
        PP_GROWTH = offsetof(PointParticleNativeFrame,growth),
        PP_PARTICLE = offsetof(PointParticleNativeFrame,particle),
        PP_SLOT = offsetof(PointParticleNativeFrame,slot),
        PP_X = offsetof(SceneryParticle,pos_x), PP_Y = offsetof(SceneryParticle,pos_y),
        PP_Z = offsetof(SceneryParticle,pos_z), PP_VX = offsetof(SceneryParticle,vel_x),
        PP_VY = offsetof(SceneryParticle,vel_y), PP_VZ = offsetof(SceneryParticle,vel_z),
        PP_DRAG = offsetof(SceneryParticle,drag), PP_GRAVITY = offsetof(SceneryParticle,gravity),
        PP_SIZE = offsetof(SceneryParticle,field_24), PP_VARIANT = offsetof(SceneryParticle,field_2c),
        PP_SIZE_GROWTH = offsetof(SceneryParticle,field_28), PP_AGE = offsetof(SceneryParticle,rot_x),
        PP_LIFETIME = offsetof(SceneryParticle,rot_y),
        PP_MESH_POLYGONS = offsetof(RacePointParticleMesh,polygon_count),
        PP_MESH_VERTEX = offsetof(RacePointParticleMesh,vertex),
        PP_MESH_STYLE = offsetof(RacePointParticleMesh,field_14),
        PP_MESH_OPAQUE = offsetof(RacePointParticleMesh,field_18),
        PP_MESH_SIZE = offsetof(RacePointParticleMesh,size)
    };
    typedef char PointParticleFrame36[(sizeof(PointParticleNativeFrame)==36)?1:-1];
    typedef char PointParticleLocals[(PP_LOCAL_BYTES==8 && PP_CACHED_Z==16 && PP_GROWTH==20)?1:-1];
    typedef char PointParticleArguments[(PP_PARTICLE==28 && PP_SLOT==32)?1:-1];
    __asm {
        sub esp, PP_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push ebp
        mov edi, dword ptr [esp + PP_PARTICLE]
        mov esi, dword ptr [edi + PP_SIZE]
        mov eax, dword ptr [edi + PP_SIZE_GROWTH]
        mov dword ptr [esp + PP_GROWTH], eax
        mov eax, dword ptr [edi + PP_VARIANT]
        test eax, eax
        jl short point_variant_zero
        cmp eax, 1
        jle short point_variant_ready
point_variant_zero:
        xor eax, eax
point_variant_ready:
        xor ebx, ebx
        mov ecx, dword ptr [edi + PP_AGE]
        mov ebp, dword ptr [esp + PP_SLOT]
        cmp ecx, ebx
        jne short point_update_descriptor
        lea ecx, [ebp + ebp*4]
        lea ecx, [ecx + ecx*4]
        inc eax
        shl ecx, 5
        mov dword ptr [g_sceneryGeometryRecords + ecx], 1
        mov dword ptr [g_sceneryGeometryRecords + 4 + ecx], 1
        mov dword ptr [g_sceneryGeometryRecords + 8 + ecx], ebx
        mov dword ptr [g_sceneryGeometryRecords + 12 + ecx], ebx
        mov dword ptr [g_sceneryGeometryRecords + 16 + ecx], ebx
        mov dword ptr [g_sceneryGeometryRecords + 20 + ecx], eax
        mov eax, esi
        push ebx
        mov dword ptr [g_sceneryGeometryRecords + 24 + ecx], ebx
        cdq
        and edx, 0x3ff
        push ebx
        add eax, edx
        push ebx
        sar eax, 0xa
        push 0xc8
        push ebx
        mov edx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [g_sceneryGeometryRecords + 28 + ecx], eax
        add ecx, offset g_sceneryGeometryRecords
        push ecx
        mov eax, ebp
        shl eax, 5
        add eax, edx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
point_update_descriptor:
        mov ebx, ebp
        mov eax, dword ptr [edi + PP_X]
        shl ebx, 5
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebx + ecx + 4], eax
        mov eax, dword ptr [edi + PP_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebx + ecx + 8], eax
        mov eax, dword ptr [edi + PP_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebx + ecx + 0xc], eax
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        xor ecx, ecx
        mov dword ptr [ebx + eax + 0x10], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebx + eax + 0x14], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebx + eax + 0x18], ecx
        mov eax, esi
        cdq
        and edx, 0x3ff
        add eax, edx
        lea edx, [ebp + ebp*4]
        lea edx, [edx + edx*4]
        shl edx, 5
        sar eax, 0xa
        mov ebp, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [g_sceneryGeometryRecords + 28 + edx], eax
        mov edx, dword ptr [ebp + ebx + 0x1c]
        lea eax, [ebp + ebx]
        cmp edx, ecx
        push eax
        je short point_move_descriptor
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short point_integrate
        push offset g_raceParticleErrors + PARTICLE_ERROR_POINT
        call Log_Printf
        jmp short point_renderer_cleanup
point_move_descriptor:
        call Lisa_MoveDynamicObject
point_renderer_cleanup:
        add esp, 4
point_integrate:
        mov eax, dword ptr [edi + PP_X]
        mov edx, dword ptr [edi + PP_VY]
        add eax, dword ptr [edi + PP_VX]
        mov ebp, dword ptr [edi + PP_Y]
        add ebp, edx
        mov dword ptr [edi + PP_X], eax
        fild dword ptr [edi + PP_DRAG]
        fild dword ptr [edi + PP_VX]
        mov eax, dword ptr [edi + PP_Z]
        mov dword ptr [edi + PP_Y], ebp
        mov ebp, dword ptr [edi + PP_VZ]
        fmul st(0), st(1)
        add eax, ebp
        mov dword ptr [edi + PP_Z], eax
        fmul qword ptr [g_racePointParticleScale]
        call _ftol
        mov ecx, dword ptr [edi + PP_VY]
        mov dword ptr [edi + PP_VX], eax
        mov eax, dword ptr [edi + PP_GRAVITY]
        mov dword ptr [esp + PP_CACHED_Z], ebp
        fild dword ptr [esp + PP_CACHED_Z]
        add eax, ecx
        mov dword ptr [edi + PP_VY], eax
        fmulp st(1), st(0)
        fmul qword ptr [g_racePointParticleScale]
        call _ftol
        mov ecx, dword ptr [esp + PP_GROWTH]
        mov edx, dword ptr [edi + PP_LIFETIME]
        add esi, ecx
        mov dword ptr [edi + PP_VZ], eax
        mov eax, dword ptr [edi + PP_AGE]
        inc eax
        mov dword ptr [edi + PP_AGE], eax
        cmp edx, eax
        jg short point_publish_size
        add ebx, dword ptr [g_pSceneryObjectDescriptors]
        push ebx
        call sub_00447150
        add esp, 4
        mov dword ptr [edi], 0
point_publish_size:
        pop ebp
        mov dword ptr [edi + PP_SIZE], esi
        pop edi
        pop esi
        pop ebx
        add esp, PP_LOCAL_BYTES
        ret
    }
}

#include "race_particle_shapes.h"
const volatile double g_raceSpriteParticleScale = 0.0009765625; /* VA0047A0E8 */
/* @original sub_0042E2E0 (IGN_WIN.EXE @ 0x0042E2E0, original source unknown)
 * @fidelity EXACT
 */
/* Native register/publication/x87 schedule; see windows_particle_integrators_native.md. */
__declspec(naked)
void sub_0042E2E0(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native stack view; these types allocate no runtime storage. */
    typedef struct IntegerSpriteNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } IntegerSpriteNativeFrame;
    enum {
        IS_POS_X=offsetof(SceneryParticle,pos_x),
        IS_POS_Y=offsetof(SceneryParticle,pos_y),
        IS_WORD=sizeof(unsigned int),
        IS_PARTICLE=offsetof(IntegerSpriteNativeFrame,particle),
        IS_SLOT=offsetof(IntegerSpriteNativeFrame,slot),
        IS_RETURN=offsetof(IntegerSpriteNativeFrame,return_address),
        IS_LOCAL_BYTES=IS_RETURN-4*IS_WORD,
        IS_TYPE=offsetof(SceneryParticle,type),
        IS_POS_Z=offsetof(SceneryParticle,pos_z),
        IS_VEL_X=offsetof(SceneryParticle,vel_x),
        IS_VEL_Y=offsetof(SceneryParticle,vel_y),
        IS_VEL_Z=offsetof(SceneryParticle,vel_z),
        IS_DRAG=offsetof(SceneryParticle,drag),
        IS_GRAVITY=offsetof(SceneryParticle,gravity),
        IS_FIELD_24=offsetof(SceneryParticle,field_24),
        IS_FIELD_28=offsetof(SceneryParticle,field_28),
        IS_FIELD_2C=offsetof(SceneryParticle,field_2c),
        IS_ROT_X=offsetof(SceneryParticle,rot_x),
        IS_ROT_Y=offsetof(SceneryParticle,rot_y),
        IS_ROT_Z=offsetof(SceneryParticle,rot_z),
        IS_FIELD_3C=offsetof(SceneryParticle,field_3c),
        IS_FIELD_40=offsetof(SceneryParticle,field_40),
        IS_FIELD_44=offsetof(SceneryParticle,field_44),
        IS_FIELD_48=offsetof(SceneryParticle,field_48),
        IS_FIELD_4C=offsetof(SceneryParticle,field_4c),
        IS_LIFE=offsetof(SceneryParticle,life),
        IS_FIELD_54=offsetof(SceneryParticle,field_54),
        IS_FIELD_58=offsetof(SceneryParticle,field_58)
    };
    typedef char IntegerSpriteNativeFrameSize[(sizeof(IntegerSpriteNativeFrame)==28)?1:-1];
    typedef char IntegerSpriteNativeFrameArguments[(IS_WORD==4 && IS_PARTICLE==20 && IS_SLOT==24)?1:-1];
    typedef char IntegerSpriteNativeFrameLocals[(IS_LOCAL_BYTES==0)?1:-1];
    typedef char IntegerSpriteNativeFrameParticleFields[(IS_POS_Y==8 && IS_POS_X==4 && IS_TYPE==0 && IS_POS_Z==12 && IS_VEL_X==16 && IS_VEL_Y==20 && IS_VEL_Z==24 && IS_DRAG==28 && IS_GRAVITY==32 && IS_FIELD_24==36 && IS_FIELD_28==40 && IS_FIELD_2C==44 && IS_ROT_X==48 && IS_ROT_Y==52 && IS_ROT_Z==56 && IS_FIELD_3C==60 && IS_FIELD_40==64 && IS_FIELD_44==68 && IS_FIELD_48==72 && IS_FIELD_4C==76 && IS_LIFE==80 && IS_FIELD_54==84 && IS_FIELD_58==88)?1:-1];
    __asm {
        push ebx
        push esi
        push edi
        xor ebx, ebx
        mov edi, dword ptr [esp + IS_PARTICLE-IS_WORD]
        push ebp
        mov esi, dword ptr [esp + IS_SLOT]
        mov eax, dword ptr [edi + IS_FIELD_54]
        cmp eax, ebx
        jne integer_sprite_update
        lea ecx, [esi + esi*4]
        lea ecx, [ecx + ecx*4]
        shl ecx, 5
        lea edx, [g_sceneryGeometryRecords + ecx]
        mov dword ptr [edx], 1
        mov dword ptr [g_sceneryGeometryRecords + 4 + ecx], 1
        mov eax, dword ptr [edi + IS_FIELD_3C]
        mov dword ptr [g_sceneryGeometryRecords + 8 + ecx], eax
        mov ebp, dword ptr [edi + IS_FIELD_40]
        mov dword ptr [g_sceneryGeometryRecords + 12 + ecx], ebp
        mov eax, dword ptr [edi + IS_FIELD_44]
        mov dword ptr [g_sceneryGeometryRecords + 16 + ecx], eax
        mov dword ptr [g_sceneryGeometryRecords + 20 + ecx], 7
        mov dword ptr [g_sceneryGeometryRecords + 24 + ecx], ebx
        mov dword ptr [g_sceneryGeometryRecords + 28 + ecx], ebx
        push ebx
        push 0x14
        mov dword ptr [g_sceneryGeometryRecords + 32 + ecx], ebx
        push ebx
        mov dword ptr [g_sceneryGeometryRecords + 36 + ecx], ebx
        push 0xc8
        mov dword ptr [g_sceneryGeometryRecords + 40 + ecx], ebx
        mov eax, esi
        mov dword ptr [g_sceneryGeometryRecords + 44 + ecx], ebx
        shl eax, 5
        mov dword ptr [g_sceneryGeometryRecords + 48 + ecx], ebx
        mov dword ptr [g_sceneryGeometryRecords + 52 + ecx], ebx
        mov ecx, dword ptr [edi + IS_FIELD_24]
        push ecx
        push edx
        add eax, dword ptr [g_pSceneryObjectDescriptors]
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
integer_sprite_update:
        lea ecx, [esi + esi*4]
        mov eax, dword ptr [edi + IS_FIELD_28]
        cdq
        lea ecx, [ecx + ecx*4]
        and edx, 0x3ff
        shl ecx, 5
        add eax, edx
        sar eax, 0xa
        mov edx, dword ptr [edi + IS_ROT_Z]
        shl eax, 4
        mov eax, dword ptr [eax + edx]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 28 + ecx], eax
        mov eax, dword ptr [edi + IS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [edi + IS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 4]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 32 + ecx], eax
        mov eax, dword ptr [edi + IS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [edi + IS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 8]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 36 + ecx], eax
        mov eax, dword ptr [edi + IS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [edi + IS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 0xc]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 40 + ecx], eax
        mov eax, dword ptr [edi + IS_ROT_X]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        mov ebx, eax
        mov eax, dword ptr [g_raceProjectionWidth552D80]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        imul ebx, eax
        mov dword ptr [g_sceneryGeometryRecords + 48 + ecx], ebx
        mov eax, dword ptr [edi + IS_ROT_X]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        mov ebx, eax
        mov eax, dword ptr [g_raceProjectionHeight552F5C]
        cdq
        shl esi, 5
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        imul ebx, eax
        mov dword ptr [g_sceneryGeometryRecords + 52 + ecx], ebx
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov eax, dword ptr [edi + IS_POS_X]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [esi + ecx + 4], eax
        mov eax, dword ptr [edi + IS_POS_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [esi + ecx + 8], eax
        mov eax, dword ptr [edi + IS_POS_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [esi + ecx + 0xc], eax
        mov eax, dword ptr [edi + IS_FIELD_48]
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [esi + ecx + 0x10], eax
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov edx, dword ptr [edi + IS_FIELD_4C]
        mov dword ptr [esi + ecx + 0x14], edx
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov ebx, dword ptr [edi + IS_LIFE]
        mov dword ptr [esi + ecx + 0x18], ebx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        add eax, esi
        push eax
        mov ebp, dword ptr [eax + 0x1c]
        test ebp, ebp
        je short integer_sprite_move
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short integer_sprite_integrate
        push offset g_raceParticleErrors + PARTICLE_ERROR_SPRITE
        call Log_Printf
        jmp short integer_sprite_cleanup
integer_sprite_move:
        call Lisa_MoveDynamicObject
integer_sprite_cleanup:
        add esp, 4
integer_sprite_integrate:
        mov edx, dword ptr [edi + IS_VEL_X]
        mov eax, dword ptr [edi + IS_POS_X]
        add eax, edx
        mov ebx, dword ptr [edi + IS_VEL_Y]
        mov ecx, dword ptr [edi + IS_POS_Y]
        mov ebp, dword ptr [edi + IS_POS_Z]
        add ecx, ebx
        mov dword ptr [edi + IS_POS_X], eax
        mov dword ptr [edi + IS_POS_Y], ecx
        mov ecx, dword ptr [edi + IS_VEL_Z]
        add ebp, ecx
        mov dword ptr [edi + IS_POS_Z], ebp
        mov ebp, dword ptr [edi + IS_DRAG]
        mov eax, ebp
        imul eax, edx
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [edi + IS_VEL_X], eax
        mov eax, dword ptr [edi + IS_GRAVITY]
        add eax, ebx
        mov dword ptr [edi + IS_VEL_Y], eax
        mov eax, ecx
        imul eax, ebp
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [edi + IS_FIELD_2C]
        add eax, edx
        mov edx, dword ptr [edi + IS_ROT_Y]
        sar eax, 0xa
        mov dword ptr [edi + IS_VEL_Z], eax
        mov eax, dword ptr [edi + IS_FIELD_28]
        add eax, ecx
        mov dword ptr [edi + IS_FIELD_28], eax
        mov eax, dword ptr [edi + IS_ROT_X]
        add eax, edx
        mov ecx, dword ptr [edi + IS_FIELD_58]
        mov dword ptr [edi + IS_ROT_X], eax
        mov eax, dword ptr [edi + IS_FIELD_54]
        inc eax
        mov dword ptr [edi + IS_FIELD_54], eax
        cmp ecx, eax
        jg short integer_sprite_done
        add esi, dword ptr [g_pSceneryObjectDescriptors]
        push esi
        call sub_00447150
        add esp, 4
        mov dword ptr [edi + IS_TYPE], 0
integer_sprite_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original sub_0042E5A0 (IGN_WIN.EXE @ 0x0042E5A0, original source unknown)
 * @fidelity EXACT
 */
/* Native register/publication/x87 schedule; see windows_particle_integrators_native.md. */
__declspec(naked)
void sub_0042E5A0(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native stack view; these types allocate no runtime storage. */
    typedef struct FloatingSpriteNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t cached_z;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } FloatingSpriteNativeFrame;
    enum {
        FS_POS_X=offsetof(SceneryParticle,pos_x),
        FS_POS_Y=offsetof(SceneryParticle,pos_y),
        FS_WORD=sizeof(unsigned int),
        FS_PARTICLE=offsetof(FloatingSpriteNativeFrame,particle),
        FS_SLOT=offsetof(FloatingSpriteNativeFrame,slot),
        FS_RETURN=offsetof(FloatingSpriteNativeFrame,return_address),
        FS_LOCAL_BYTES=FS_RETURN-4*FS_WORD,
        FS_CACHED_Z=offsetof(FloatingSpriteNativeFrame,cached_z),
        FS_TYPE=offsetof(SceneryParticle,type),
        FS_POS_Z=offsetof(SceneryParticle,pos_z),
        FS_VEL_X=offsetof(SceneryParticle,vel_x),
        FS_VEL_Y=offsetof(SceneryParticle,vel_y),
        FS_VEL_Z=offsetof(SceneryParticle,vel_z),
        FS_DRAG=offsetof(SceneryParticle,drag),
        FS_GRAVITY=offsetof(SceneryParticle,gravity),
        FS_FIELD_24=offsetof(SceneryParticle,field_24),
        FS_FIELD_28=offsetof(SceneryParticle,field_28),
        FS_FIELD_2C=offsetof(SceneryParticle,field_2c),
        FS_ROT_X=offsetof(SceneryParticle,rot_x),
        FS_ROT_Y=offsetof(SceneryParticle,rot_y),
        FS_ROT_Z=offsetof(SceneryParticle,rot_z),
        FS_FIELD_3C=offsetof(SceneryParticle,field_3c),
        FS_FIELD_40=offsetof(SceneryParticle,field_40)
    };
    typedef char FloatingSpriteNativeFrameSize[(sizeof(FloatingSpriteNativeFrame)==32)?1:-1];
    typedef char FloatingSpriteNativeFrameArguments[(FS_WORD==4 && FS_PARTICLE==24 && FS_SLOT==28)?1:-1];
    typedef char FloatingSpriteNativeFrameLocals[(FS_LOCAL_BYTES==4)?1:-1];
    typedef char FloatingSpriteNativeFrameScratch[(FS_CACHED_Z==16)?1:-1];
    typedef char FloatingSpriteNativeFrameParticleFields[(FS_POS_Y==8 && FS_POS_X==4 && FS_TYPE==0 && FS_POS_Z==12 && FS_VEL_X==16 && FS_VEL_Y==20 && FS_VEL_Z==24 && FS_DRAG==28 && FS_GRAVITY==32 && FS_FIELD_24==36 && FS_FIELD_28==40 && FS_FIELD_2C==44 && FS_ROT_X==48 && FS_ROT_Y==52 && FS_ROT_Z==56 && FS_FIELD_3C==60 && FS_FIELD_40==64)?1:-1];
    __asm {
        sub esp, FS_LOCAL_BYTES
        xor ecx, ecx
        push ebx
        push esi
        mov esi, dword ptr [esp + FS_PARTICLE-2*FS_WORD]
        push edi
        mov edi, dword ptr [esp + FS_SLOT-FS_WORD]
        push ebp
        cmp dword ptr [esi + FS_FIELD_3C], ecx
        jne floating_sprite_update
        lea eax, [edi + edi*4]
        lea eax, [eax + eax*4]
        shl eax, 5
        lea edx, [g_sceneryGeometryRecords + eax]
        mov dword ptr [edx], 1
        mov dword ptr [g_sceneryGeometryRecords + 4 + eax], 1
        mov dword ptr [g_sceneryGeometryRecords + 8 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 12 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 16 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 20 + eax], 7
        mov dword ptr [g_sceneryGeometryRecords + 24 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 28 + eax], ecx
        push ecx
        push 0x14
        mov dword ptr [g_sceneryGeometryRecords + 32 + eax], ecx
        push ecx
        mov dword ptr [g_sceneryGeometryRecords + 36 + eax], ecx
        push 0xc8
        mov dword ptr [g_sceneryGeometryRecords + 40 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 44 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 48 + eax], ecx
        mov ebx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [g_sceneryGeometryRecords + 52 + eax], ecx
        mov ecx, dword ptr [esi + FS_FIELD_24]
        push ecx
        mov eax, edi
        shl eax, 5
        push edx
        add eax, ebx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
floating_sprite_update:
        lea ecx, [edi + edi*4]
        mov eax, dword ptr [esi + FS_FIELD_28]
        cdq
        lea ecx, [ecx + ecx*4]
        and edx, 0x3ff
        shl ecx, 5
        add eax, edx
        sar eax, 0xa
        mov edx, dword ptr [esi + FS_ROT_Z]
        shl eax, 4
        mov eax, dword ptr [eax + edx]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 28 + ecx], eax
        mov eax, dword ptr [esi + FS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [esi + FS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 4]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 32 + ecx], eax
        mov eax, dword ptr [esi + FS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [esi + FS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 8]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 36 + ecx], eax
        mov eax, dword ptr [esi + FS_FIELD_28]
        cdq
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [esi + FS_ROT_Z]
        sar eax, 0xa
        shl eax, 4
        mov eax, dword ptr [eax + edx + 0xc]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 40 + ecx], eax
        mov eax, dword ptr [esi + FS_ROT_X]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        mov ebx, eax
        mov eax, dword ptr [g_raceProjectionWidth552D80]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        imul ebx, eax
        mov dword ptr [g_sceneryGeometryRecords + 48 + ecx], ebx
        mov eax, dword ptr [esi + FS_ROT_X]
        cdq
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        mov ebx, eax
        mov eax, dword ptr [g_raceProjectionHeight552F5C]
        cdq
        shl edi, 5
        and edx, 0x1f
        add eax, edx
        sar eax, 5
        imul ebx, eax
        mov dword ptr [g_sceneryGeometryRecords + 52 + ecx], ebx
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov eax, dword ptr [esi + FS_POS_X]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [edi + ecx + 4], eax
        mov eax, dword ptr [esi + FS_POS_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [edi + ecx + 8], eax
        mov eax, dword ptr [esi + FS_POS_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [edi + ecx + 0xc], eax
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        xor ecx, ecx
        mov dword ptr [edi + eax + 0x10], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [edi + eax + 0x14], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [edi + eax + 0x18], ecx
        mov ebp, dword ptr [g_pSceneryObjectDescriptors]
        mov edx, dword ptr [ebp + edi + 0x1c]
        lea eax, [ebp + edi]
        push eax
        cmp edx, ecx
        je short floating_sprite_move
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short floating_sprite_integrate
        push offset g_raceParticleErrors + PARTICLE_ERROR_SPRITE
        call Log_Printf
        jmp short floating_sprite_cleanup
floating_sprite_move:
        call Lisa_MoveDynamicObject
floating_sprite_cleanup:
        add esp, 4
floating_sprite_integrate:
        mov ecx, dword ptr [esi + FS_POS_X]
        mov ebx, dword ptr [esi + FS_VEL_Y]
        add ecx, dword ptr [esi + FS_VEL_X]
        mov edx, dword ptr [esi + FS_POS_Y]
        add edx, ebx
        mov ebp, dword ptr [esi + FS_VEL_Z]
        fild dword ptr [esi + FS_DRAG]
        fild dword ptr [esi + FS_VEL_X]
        mov dword ptr [esi + FS_POS_X], ecx
        mov dword ptr [esi + FS_POS_Y], edx
        mov ecx, dword ptr [esi + FS_POS_Z]
        fmul st(0), st(1)
        add ecx, ebp
        mov dword ptr [esi + FS_POS_Z], ecx
        fmul qword ptr [g_raceSpriteParticleScale]
        call _ftol
        mov dword ptr [esi + FS_VEL_X], eax
        mov dword ptr [esp + FS_CACHED_Z], ebp
        fild dword ptr [esp + FS_CACHED_Z]
        mov eax, dword ptr [esi + FS_GRAVITY]
        add eax, ebx
        fmulp st(1), st(0)
        mov dword ptr [esi + FS_VEL_Y], eax
        fmul qword ptr [g_raceSpriteParticleScale]
        call _ftol
        mov ecx, dword ptr [esi + FS_FIELD_2C]
        mov edx, dword ptr [esi + FS_FIELD_28]
        add edx, ecx
        mov dword ptr [esi + FS_VEL_Z], eax
        mov eax, dword ptr [esi + FS_ROT_Y]
        mov ecx, dword ptr [esi + FS_ROT_X]
        add ecx, eax
        mov dword ptr [esi + FS_FIELD_28], edx
        mov eax, dword ptr [esi + FS_FIELD_3C]
        mov dword ptr [esi + FS_ROT_X], ecx
        inc eax
        mov ecx, dword ptr [esi + FS_FIELD_40]
        mov dword ptr [esi + FS_FIELD_3C], eax
        cmp ecx, eax
        jg short floating_sprite_done
        add edi, dword ptr [g_pSceneryObjectDescriptors]
        push edi
        call sub_00447150
        add esp, 4
        mov dword ptr [esi + FS_TYPE], 0
floating_sprite_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FS_LOCAL_BYTES
        ret
    }
}

#include "race_particle_billboards.h"
const volatile double g_raceBillboardPointScale = 0.0009765625; /* VA0047A0F8 */

/* @original sub_0042EA60 (IGN_WIN.EXE @ 0x0042EA60, original source unknown)
 * @fidelity EXACT
 */
/* Native register/publication/x87 schedule; see windows_particle_integrators_native.md. */
__declspec(naked)
void sub_0042EA60(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native stack view; these types allocate no runtime storage. */
    typedef struct BillboardPointNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t cached_z, angular_x, angular_y, angular_z, growth;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } BillboardPointNativeFrame;
    enum {
        BP_POS_X=offsetof(SceneryParticle,pos_x),
        BP_POS_Y=offsetof(SceneryParticle,pos_y),
        BP_WORD=sizeof(unsigned int),
        BP_PARTICLE=offsetof(BillboardPointNativeFrame,particle),
        BP_SLOT=offsetof(BillboardPointNativeFrame,slot),
        BP_RETURN=offsetof(BillboardPointNativeFrame,return_address),
        BP_LOCAL_BYTES=BP_RETURN-4*BP_WORD,
        BP_CACHED_Z=offsetof(BillboardPointNativeFrame,cached_z),
        BP_ANGULAR_X=offsetof(BillboardPointNativeFrame,angular_x),
        BP_ANGULAR_Y=offsetof(BillboardPointNativeFrame,angular_y),
        BP_ANGULAR_Z=offsetof(BillboardPointNativeFrame,angular_z),
        BP_GROWTH=offsetof(BillboardPointNativeFrame,growth),
        BP_TYPE=offsetof(SceneryParticle,type),
        BP_POS_Z=offsetof(SceneryParticle,pos_z),
        BP_VEL_X=offsetof(SceneryParticle,vel_x),
        BP_VEL_Y=offsetof(SceneryParticle,vel_y),
        BP_VEL_Z=offsetof(SceneryParticle,vel_z),
        BP_DRAG=offsetof(SceneryParticle,drag),
        BP_GRAVITY=offsetof(SceneryParticle,gravity),
        BP_FIELD_24=offsetof(SceneryParticle,field_24),
        BP_FIELD_28=offsetof(SceneryParticle,field_28),
        BP_FIELD_2C=offsetof(SceneryParticle,field_2c),
        BP_ROT_X=offsetof(SceneryParticle,rot_x),
        BP_ROT_Y=offsetof(SceneryParticle,rot_y),
        BP_ROT_Z=offsetof(SceneryParticle,rot_z),
        BP_FIELD_3C=offsetof(SceneryParticle,field_3c),
        BP_FIELD_40=offsetof(SceneryParticle,field_40),
        BP_FIELD_44=offsetof(SceneryParticle,field_44),
        BP_FIELD_48=offsetof(SceneryParticle,field_48),
        BP_FIELD_4C=offsetof(SceneryParticle,field_4c)
    };
    typedef char BillboardPointNativeFrameSize[(sizeof(BillboardPointNativeFrame)==48)?1:-1];
    typedef char BillboardPointNativeFrameArguments[(BP_WORD==4 && BP_PARTICLE==40 && BP_SLOT==44)?1:-1];
    typedef char BillboardPointNativeFrameLocals[(BP_LOCAL_BYTES==20)?1:-1];
    typedef char BillboardPointNativeFrameScratch[(BP_CACHED_Z==16 && BP_ANGULAR_X==20 && BP_ANGULAR_Y==24 && BP_ANGULAR_Z==28 && BP_GROWTH==32)?1:-1];
    typedef char BillboardPointNativeFrameParticleFields[(BP_POS_Y==8 && BP_POS_X==4 && BP_TYPE==0 && BP_POS_Z==12 && BP_VEL_X==16 && BP_VEL_Y==20 && BP_VEL_Z==24 && BP_DRAG==28 && BP_GRAVITY==32 && BP_FIELD_24==36 && BP_FIELD_28==40 && BP_FIELD_2C==44 && BP_ROT_X==48 && BP_ROT_Y==52 && BP_ROT_Z==56 && BP_FIELD_3C==60 && BP_FIELD_40==64 && BP_FIELD_44==68 && BP_FIELD_48==72 && BP_FIELD_4C==76)?1:-1];
    __asm {
        sub esp, BP_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push ebp
        mov edi, dword ptr [esp + BP_PARTICLE]
        mov esi, dword ptr [edi + BP_FIELD_24]
        mov eax, dword ptr [edi + BP_FIELD_28]
        mov ecx, dword ptr [edi + BP_FIELD_2C]
        mov edx, dword ptr [edi + BP_FIELD_3C]
        mov ebx, dword ptr [edi + BP_FIELD_44]
        mov dword ptr [esp + BP_GROWTH], eax
        mov eax, dword ptr [edi + BP_FIELD_40]
        mov dword ptr [esp + BP_ANGULAR_X], edx
        mov dword ptr [esp + BP_ANGULAR_Y], eax
        mov dword ptr [esp + BP_ANGULAR_Z], ebx
        test ecx, ecx
        jl short billboard_variant_zero
        cmp ecx, 1
        jle short billboard_variant_ready
billboard_variant_zero:
        xor ecx, ecx
billboard_variant_ready:
        mov eax, dword ptr [edi + BP_FIELD_48]
        mov ebx, dword ptr [esp + BP_SLOT]
        test eax, eax
        jne billboard_update_descriptor
        lea ebp, [ebx + ebx*4]
        mov eax, 0xa
        lea ebp, [ebp + ebp*4]
        mov edx, 0xfffffff6
        shl ebp, 5
        mov dword ptr [g_sceneryGeometryRecords + ebp], 4
        mov dword ptr [g_sceneryGeometryRecords + 4 + ebp], 4
        mov dword ptr [g_sceneryGeometryRecords + 8 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 12 + ebp], 0
        mov dword ptr [g_sceneryGeometryRecords + 16 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 20 + ebp], edx
        mov dword ptr [g_sceneryGeometryRecords + 24 + ebp], 0
        mov dword ptr [g_sceneryGeometryRecords + 28 + ebp], eax
        inc ecx
        mov dword ptr [g_sceneryGeometryRecords + 32 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 36 + ebp], 0
        mov eax, esi
        mov dword ptr [g_sceneryGeometryRecords + 40 + ebp], edx
        mov dword ptr [g_sceneryGeometryRecords + 44 + ebp], edx
        mov dword ptr [g_sceneryGeometryRecords + 48 + ebp], 0
        mov dword ptr [g_sceneryGeometryRecords + 52 + ebp], edx
        cdq
        and edx, 0x3ff
        mov dword ptr [g_sceneryGeometryRecords + 56 + ebp], ecx
        mov dword ptr [g_sceneryGeometryRecords + 60 + ebp], 0
        add eax, edx
        sar eax, 0xa
        mov dword ptr [g_sceneryGeometryRecords + 64 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 68 + ebp], ecx
        mov dword ptr [g_sceneryGeometryRecords + 72 + ebp], 1
        mov dword ptr [g_sceneryGeometryRecords + 76 + ebp], eax
        push 0
        push 0
        mov dword ptr [g_sceneryGeometryRecords + 80 + ebp], ecx
        mov dword ptr [g_sceneryGeometryRecords + 84 + ebp], 2
        push 0
        mov dword ptr [g_sceneryGeometryRecords + 88 + ebp], eax
        push 0xc8
        mov dword ptr [g_sceneryGeometryRecords + 92 + ebp], ecx
        mov dword ptr [g_sceneryGeometryRecords + 96 + ebp], 3
        push 0
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [g_sceneryGeometryRecords + 100 + ebp], eax
        add ebp, offset g_sceneryGeometryRecords
        push ebp
        mov eax, ebx
        shl eax, 5
        add eax, ecx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
billboard_update_descriptor:
        mov ebp, ebx
        mov eax, dword ptr [edi + BP_POS_X]
        shl ebp, 5
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 4], eax
        mov eax, dword ptr [edi + BP_POS_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 8], eax
        mov eax, dword ptr [edi + BP_POS_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0xc], eax
        mov eax, dword ptr [edi + BP_ROT_X]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x10], eax
        mov eax, dword ptr [edi + BP_ROT_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x14], eax
        mov eax, dword ptr [edi + BP_ROT_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x18], eax
        lea eax, [ebx + ebx*4]
        lea ecx, [eax + eax*4]
        mov eax, esi
        cdq
        shl ecx, 5
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [g_sceneryGeometryRecords + 64 + ecx], eax
        mov dword ptr [g_sceneryGeometryRecords + 76 + ecx], eax
        mov dword ptr [g_sceneryGeometryRecords + 88 + ecx], eax
        mov dword ptr [g_sceneryGeometryRecords + 100 + ecx], eax
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        add eax, ebp
        push eax
        mov ebx, dword ptr [eax + 0x1c]
        test ebx, ebx
        je short billboard_move_descriptor
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short billboard_integrate
        push offset g_raceParticleErrors + PARTICLE_ERROR_BILLBOARD_POINT
        call Log_Printf
        jmp short billboard_renderer_cleanup
billboard_move_descriptor:
        call Lisa_MoveDynamicObject
billboard_renderer_cleanup:
        add esp, 4
billboard_integrate:
        mov eax, dword ptr [edi + BP_POS_X]
        mov edx, dword ptr [edi + BP_VEL_Y]
        add eax, dword ptr [edi + BP_VEL_X]
        mov ebx, dword ptr [edi + BP_POS_Y]
        add ebx, edx
        mov dword ptr [edi + BP_POS_X], eax
        fild dword ptr [edi + BP_DRAG]
        fild dword ptr [edi + BP_VEL_X]
        mov eax, dword ptr [edi + BP_POS_Z]
        mov dword ptr [edi + BP_POS_Y], ebx
        mov ebx, dword ptr [edi + BP_VEL_Z]
        fmul st(0), st(1)
        add eax, ebx
        mov dword ptr [edi + BP_POS_Z], eax
        fmul qword ptr [g_raceBillboardPointScale]
        call _ftol
        mov ecx, dword ptr [edi + BP_VEL_Y]
        mov dword ptr [edi + BP_VEL_X], eax
        mov eax, dword ptr [edi + BP_GRAVITY]
        mov dword ptr [esp + BP_CACHED_Z], ebx
        fild dword ptr [esp + BP_CACHED_Z]
        add eax, ecx
        mov dword ptr [edi + BP_VEL_Y], eax
        fmulp st(1), st(0)
        fmul qword ptr [g_raceBillboardPointScale]
        call _ftol
        mov ecx, dword ptr [esp + BP_ANGULAR_X]
        mov edx, dword ptr [edi + BP_ROT_X]
        add edx, ecx
        mov dword ptr [edi + BP_VEL_Z], eax
        mov eax, dword ptr [esp + BP_ANGULAR_Y]
        mov ecx, dword ptr [edi + BP_ROT_Y]
        add ecx, eax
        mov dword ptr [edi + BP_ROT_X], edx
        mov edx, dword ptr [esp + BP_ANGULAR_Z]
        mov eax, dword ptr [edi + BP_ROT_Z]
        add eax, edx
        mov dword ptr [edi + BP_ROT_Y], ecx
        mov ecx, dword ptr [edi + BP_FIELD_4C]
        mov dword ptr [edi + BP_ROT_Z], eax
        add esi, dword ptr [esp + BP_GROWTH]
        mov eax, dword ptr [edi + BP_FIELD_48]
        inc eax
        mov dword ptr [edi + BP_FIELD_48], eax
        cmp ecx, eax
        jg short billboard_publish_size
        add ebp, dword ptr [g_pSceneryObjectDescriptors]
        push ebp
        call sub_00447150
        add esp, 4
        mov dword ptr [edi + BP_TYPE], 0
billboard_publish_size:
        pop ebp
        mov dword ptr [edi + BP_FIELD_24], esi
        pop edi
        pop esi
        pop ebx
        add esp, BP_LOCAL_BYTES
        ret
    }
}

/* @original sub_00431D00 (IGN_WIN.EXE @ 0x00431D00, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_race_native_effects.md. */
__declspec(naked)
void sub_00431D00(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native save/local/caller view; no C storage is allocated. */
    typedef struct BillboardQuadNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t frame;
        LisaObjectVertex vertices[3];
        int32_t vertex3_x, vertex3_y;
        LisaObjectVertex anchor;
        int32_t step;
        const int32_t *frames;
        int32_t lifetime;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } BillboardQuadNativeFrame;
    enum {
        BQ_WORD=sizeof(unsigned int),
        BQ_FRAME_BYTES=offsetof(BillboardQuadNativeFrame,return_address),
        BQ_LOCAL_BYTES=BQ_FRAME_BYTES-4*BQ_WORD,
        BQ_FRAME=offsetof(BillboardQuadNativeFrame,frame),
        BQ_V0_X=offsetof(BillboardQuadNativeFrame,vertices)+0*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,x),
        BQ_V0_Y=offsetof(BillboardQuadNativeFrame,vertices)+0*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,y),
        BQ_V0_Z=offsetof(BillboardQuadNativeFrame,vertices)+0*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,z),
        BQ_V1_X=offsetof(BillboardQuadNativeFrame,vertices)+1*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,x),
        BQ_V1_Y=offsetof(BillboardQuadNativeFrame,vertices)+1*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,y),
        BQ_V1_Z=offsetof(BillboardQuadNativeFrame,vertices)+1*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,z),
        BQ_V2_X=offsetof(BillboardQuadNativeFrame,vertices)+2*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,x),
        BQ_V2_Y=offsetof(BillboardQuadNativeFrame,vertices)+2*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,y),
        BQ_V2_Z=offsetof(BillboardQuadNativeFrame,vertices)+2*sizeof(LisaObjectVertex)+offsetof(LisaObjectVertex,z),
        BQ_V3_X=offsetof(BillboardQuadNativeFrame,vertex3_x),
        BQ_V3_Y=offsetof(BillboardQuadNativeFrame,vertex3_y),
        BQ_ANCHOR_X=offsetof(BillboardQuadNativeFrame,anchor)+offsetof(LisaObjectVertex,x),
        BQ_ANCHOR_Y=offsetof(BillboardQuadNativeFrame,anchor)+offsetof(LisaObjectVertex,y),
        BQ_ANCHOR_Z=offsetof(BillboardQuadNativeFrame,anchor)+offsetof(LisaObjectVertex,z),
        BQ_STEP=offsetof(BillboardQuadNativeFrame,step),
        BQ_FRAMES=offsetof(BillboardQuadNativeFrame,frames),
        BQ_LIFETIME=offsetof(BillboardQuadNativeFrame,lifetime),
        BQ_PARTICLE=offsetof(BillboardQuadNativeFrame,particle),
        BQ_SLOT=offsetof(BillboardQuadNativeFrame,slot),
        BQ_P_TYPE=offsetof(SceneryParticle,type),
        BQ_P_POS_X=offsetof(SceneryParticle,pos_x),
        BQ_P_POS_Y=offsetof(SceneryParticle,pos_y),
        BQ_P_POS_Z=offsetof(SceneryParticle,pos_z),
        BQ_P_VEL_X=offsetof(SceneryParticle,vel_x),
        BQ_P_VEL_Y=offsetof(SceneryParticle,vel_y),
        BQ_P_VEL_Z=offsetof(SceneryParticle,vel_z),
        BQ_P_DRAG=offsetof(SceneryParticle,drag),
        BQ_P_GRAVITY=offsetof(SceneryParticle,gravity),
        BQ_P_FIELD_24=offsetof(SceneryParticle,field_24),
        BQ_P_FIELD_28=offsetof(SceneryParticle,field_28),
        BQ_P_FIELD_2C=offsetof(SceneryParticle,field_2c),
        BQ_P_ROT_X=offsetof(SceneryParticle,rot_x),
        BQ_P_ROT_Y=offsetof(SceneryParticle,rot_y),
        BQ_P_ROT_Z=offsetof(SceneryParticle,rot_z),
        BQ_P_FIELD_3C=offsetof(SceneryParticle,field_3c),
        BQ_P_FIELD_40=offsetof(SceneryParticle,field_40),
        BQ_P_FIELD_44=offsetof(SceneryParticle,field_44),
        BQ_P_FIELD_48=offsetof(SceneryParticle,field_48),
        BQ_P_FIELD_4C=offsetof(SceneryParticle,field_4c),
        BQ_P_LIFE=offsetof(SceneryParticle,life),
        BQ_P_FIELD_54=offsetof(SceneryParticle,field_54)
    };
    typedef char BillboardQuadNativeFrameSize[(sizeof(BillboardQuadNativeFrame)==100)?1:-1];
    typedef char BillboardQuadNativeFrameFrame[(BQ_WORD==4 && BQ_FRAME_BYTES==88 && BQ_LOCAL_BYTES==72)?1:-1];
    typedef char BillboardQuadNativeFrameFields[(BQ_FRAME==16 && BQ_V0_X==20 && BQ_V0_Y==24 && BQ_V0_Z==28 && BQ_V1_X==32 && BQ_V1_Y==36 && BQ_V1_Z==40 && BQ_V2_X==44 && BQ_V2_Y==48 && BQ_V2_Z==52 && BQ_V3_X==56 && BQ_V3_Y==60 && BQ_ANCHOR_X==64 && BQ_ANCHOR_Y==68 && BQ_ANCHOR_Z==72 && BQ_STEP==76 && BQ_FRAMES==80 && BQ_LIFETIME==84 && BQ_PARTICLE==92 && BQ_SLOT==96)?1:-1];
    typedef char BillboardQuadNativeFrameParticle[(sizeof(SceneryParticle)==100 && BQ_P_TYPE==0 && BQ_P_POS_X==4 && BQ_P_POS_Y==8 && BQ_P_POS_Z==12 && BQ_P_VEL_X==16 && BQ_P_VEL_Y==20 && BQ_P_VEL_Z==24 && BQ_P_DRAG==28 && BQ_P_GRAVITY==32 && BQ_P_FIELD_24==36 && BQ_P_FIELD_28==40 && BQ_P_FIELD_2C==44 && BQ_P_ROT_X==48 && BQ_P_ROT_Y==52 && BQ_P_ROT_Z==56 && BQ_P_FIELD_3C==60 && BQ_P_FIELD_40==64 && BQ_P_FIELD_44==68 && BQ_P_FIELD_48==72 && BQ_P_FIELD_4C==76 && BQ_P_LIFE==80 && BQ_P_FIELD_54==84)?1:-1];
    __asm {
        sub esp, BQ_LOCAL_BYTES
        push ebx
        push esi
        mov esi, dword ptr [esp + BQ_PARTICLE - 2*BQ_WORD]
        push edi
        push ebp
        nop
        mov ecx, dword ptr [esi + BQ_P_POS_Y]
        mov eax, dword ptr [esi + BQ_P_POS_X]
        mov edx, dword ptr [esi + BQ_P_POS_Z]
        mov dword ptr [esp + BQ_V0_X], eax
        mov eax, dword ptr [esi + BQ_P_VEL_X]
        mov dword ptr [esp + BQ_V0_Y], ecx
        mov ecx, dword ptr [esi + BQ_P_VEL_Y]
        mov dword ptr [esp + BQ_V0_Z], edx
        mov edx, dword ptr [esi + BQ_P_VEL_Z]
        mov dword ptr [esp + BQ_V1_X], eax
        mov eax, dword ptr [esi + BQ_P_DRAG]
        mov dword ptr [esp + BQ_V1_Y], ecx
        mov ecx, dword ptr [esi + BQ_P_GRAVITY]
        mov dword ptr [esp + BQ_V1_Z], edx
        mov edx, dword ptr [esi + BQ_P_FIELD_24]
        mov dword ptr [esp + BQ_V2_X], eax
        mov eax, dword ptr [esi + BQ_P_FIELD_28]
        mov dword ptr [esp + BQ_V2_Y], ecx
        mov ecx, dword ptr [esi + BQ_P_FIELD_2C]
        mov edi, dword ptr [esi + BQ_P_ROT_Y]
        mov dword ptr [esp + BQ_V2_Z], edx
        mov dword ptr [esp + BQ_V3_X], eax
        mov edx, dword ptr [esi + BQ_P_ROT_X]
        mov eax, dword ptr [esi + BQ_P_FIELD_3C]
        mov ebx, dword ptr [esi + BQ_P_FIELD_40]
        mov ebp, dword ptr [esi + BQ_P_FIELD_44]
        mov dword ptr [esp + BQ_V3_Y], ecx
        mov dword ptr [esp + BQ_FRAMES], edi
        mov ecx, dword ptr [esi + BQ_P_ROT_Z]
        mov dword ptr [esp + BQ_ANCHOR_X], eax
        mov eax, dword ptr [esi + BQ_P_FIELD_48]
        mov dword ptr [esp + BQ_ANCHOR_Y], ebx
        mov ebx, dword ptr [esi + BQ_P_FIELD_4C]
        mov dword ptr [esp + BQ_ANCHOR_Z], ebp
        mov edi, dword ptr [esp + BQ_SLOT]
        mov dword ptr [esp + BQ_FRAME], eax
        mov eax, dword ptr [esi + BQ_P_FIELD_54]
        mov dword ptr [esp + BQ_STEP], ebx
        mov ebx, dword ptr [esi + BQ_P_LIFE]
        mov dword ptr [esp + BQ_LIFETIME], eax
        test ebx, ebx
        jne quad_publish_descriptor
        lea ebp, [edi + edi*4]
        mov eax, dword ptr [esp + BQ_V0_X]
        lea ebp, [ebp + ebp*4]
        shl ebp, 5
        mov dword ptr [g_sceneryGeometryRecords + ebp], 4
        mov dword ptr [g_sceneryGeometryRecords + 4 + ebp], 2
        mov dword ptr [g_sceneryGeometryRecords + 8 + ebp], eax
        mov eax, dword ptr [esp + BQ_V0_Y]
        mov dword ptr [g_sceneryGeometryRecords + 12 + ebp], eax
        mov eax, dword ptr [esp + BQ_V0_Z]
        mov dword ptr [g_sceneryGeometryRecords + 16 + ebp], eax
        mov eax, dword ptr [esp + BQ_V1_X]
        mov dword ptr [g_sceneryGeometryRecords + 20 + ebp], eax
        mov eax, dword ptr [esp + BQ_V1_Y]
        mov dword ptr [g_sceneryGeometryRecords + 24 + ebp], eax
        mov eax, dword ptr [esp + BQ_V1_Z]
        mov dword ptr [g_sceneryGeometryRecords + 28 + ebp], eax
        mov eax, dword ptr [esp + BQ_V2_X]
        mov dword ptr [g_sceneryGeometryRecords + 32 + ebp], eax
        mov eax, dword ptr [esp + BQ_V2_Y]
        mov dword ptr [g_sceneryGeometryRecords + 36 + ebp], eax
        mov eax, dword ptr [esp + BQ_V2_Z]
        mov dword ptr [g_sceneryGeometryRecords + 40 + ebp], eax
        mov eax, dword ptr [esp + BQ_V3_X]
        mov dword ptr [g_sceneryGeometryRecords + 44 + ebp], eax
        mov eax, dword ptr [esp + BQ_V3_Y]
        mov dword ptr [g_sceneryGeometryRecords + 48 + ebp], eax
        mov eax, 0x13
        mov dword ptr [g_sceneryGeometryRecords + 52 + ebp], edx
        mov dword ptr [g_sceneryGeometryRecords + 56 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 60 + ebp], 0
        mov dword ptr [g_sceneryGeometryRecords + 64 + ebp], 1
        mov dword ptr [g_sceneryGeometryRecords + 68 + ebp], 2
        push 0
        mov dword ptr [g_sceneryGeometryRecords + 96 + ebp], ecx
        push 0x14
        mov dword ptr [g_sceneryGeometryRecords + 100 + ebp], eax
        mov dword ptr [g_sceneryGeometryRecords + 104 + ebp], 0
        mov dword ptr [g_sceneryGeometryRecords + 108 + ebp], 2
        mov dword ptr [g_sceneryGeometryRecords + 112 + ebp], 3
        push 0
        mov eax, edi
        shl eax, 5
        push 0xc8
        push ecx
        mov dword ptr [g_sceneryGeometryRecords + 140 + ebp], ecx
        add ebp, offset g_sceneryGeometryRecords
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        push ebp
        add eax, ecx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
quad_publish_descriptor:
        mov ebp, edi
        mov eax, dword ptr [esp + BQ_ANCHOR_X]
        shl ebp, 5
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 4], eax
        mov eax, dword ptr [esp + BQ_ANCHOR_Y]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 8], eax
        mov eax, dword ptr [esp + BQ_ANCHOR_Z]
        cdq
        and edx, 0x3ff
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0xc], eax
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        xor ecx, ecx
        mov dword ptr [ebp + eax + 0x10], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebp + eax + 0x14], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebp + eax + 0x18], ecx
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        add eax, ebp
        push eax
        mov edx, dword ptr [eax + 0x1c]
        cmp edx, ecx
        jne short quad_update_descriptor
        call Lisa_MoveDynamicObject
        jmp short quad_renderer_cleanup
quad_update_descriptor:
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short quad_advance_frame
        push offset g_raceParticleErrors + PARTICLE_ERROR_WATER_SPLASH
        call Log_Printf
quad_renderer_cleanup:
        add esp, 4
quad_advance_frame:
        mov eax, dword ptr [esp + BQ_STEP]
        mov ecx, dword ptr [esp + BQ_FRAME]
        add ecx, eax
        lea edx, [edi + edi*4]
        mov dword ptr [esp + BQ_FRAME], ecx
        mov eax, dword ptr [esp + BQ_FRAME]
        lea ecx, [edx + edx*4]
        cdq
        shl ecx, 5
        and edx, 0x3ff
        add eax, edx
        mov edx, dword ptr [esp + BQ_FRAMES]
        sar eax, 0xa
        shl eax, 4
        add edx, eax
        mov eax, dword ptr [edx]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 72 + ecx], eax
        mov eax, dword ptr [edx + 0xc]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 76 + ecx], eax
        mov eax, dword ptr [edx]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 80 + ecx], eax
        mov eax, dword ptr [edx + 4]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 84 + ecx], eax
        mov eax, dword ptr [edx + 8]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 88 + ecx], eax
        mov eax, dword ptr [edx + 4]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 92 + ecx], eax
        mov eax, dword ptr [edx]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 116 + ecx], eax
        mov eax, dword ptr [edx + 0xc]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 120 + ecx], eax
        mov eax, dword ptr [edx + 8]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 124 + ecx], eax
        mov eax, dword ptr [edx + 4]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 128 + ecx], eax
        mov eax, dword ptr [edx + 8]
        shl eax, 8
        inc ebx
        mov dword ptr [g_sceneryGeometryRecords + 132 + ecx], eax
        mov eax, dword ptr [edx + 0xc]
        shl eax, 8
        mov dword ptr [g_sceneryGeometryRecords + 136 + ecx], eax
        mov eax, dword ptr [esp + BQ_LIFETIME]
        cmp ebx, eax
        jl short quad_publish_age_frame
        add ebp, dword ptr [g_pSceneryObjectDescriptors]
        push ebp
        call sub_00447150
        add esp, 4
        mov dword ptr [esi + BQ_P_TYPE], 0
quad_publish_age_frame:
        mov eax, dword ptr [esp + BQ_FRAME]
        mov dword ptr [esi + BQ_P_LIFE], ebx
        pop ebp
        mov dword ptr [esi + BQ_P_FIELD_48], eax
        pop edi
        pop esi
        pop ebx
        add esp, BQ_LOCAL_BYTES
        ret
    }
}

#include "race_particle_fading_quad.h"
/* @original sub_00432BB0 (IGN_WIN.EXE @ 0x00432BB0, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_attached_burst_voice_native.md. */
__declspec(naked)
void sub_00432BB0(SceneryParticle *particle, int32_t slot)
{
    /* Borrowed native stack and outgoing-call view; no C storage is allocated. */
    typedef struct AttachedParticleNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t angle_x;
        union { int32_t index; uint32_t byte_offset; } racer;
        int32_t age, step_x, step_y, step_z, lifetime;
        void *return_address;
        SceneryParticle *particle;
        int32_t slot;
    } AttachedParticleNativeFrame;
    enum {
        AP_WORD=sizeof(unsigned int),
        AP_BASE=0,
        AP_FRAME_BYTES=offsetof(AttachedParticleNativeFrame,return_address)-AP_BASE,
        AP_LOCAL_BYTES=AP_FRAME_BYTES-4*AP_WORD,
        AP_ANGLE_X=offsetof(AttachedParticleNativeFrame,angle_x),
        AP_RACER=offsetof(AttachedParticleNativeFrame,racer),
        AP_AGE=offsetof(AttachedParticleNativeFrame,age),
        AP_STEP_X=offsetof(AttachedParticleNativeFrame,step_x),
        AP_STEP_Y=offsetof(AttachedParticleNativeFrame,step_y),
        AP_STEP_Z=offsetof(AttachedParticleNativeFrame,step_z),
        AP_LIFETIME=offsetof(AttachedParticleNativeFrame,lifetime),
        AP_PARTICLE=offsetof(AttachedParticleNativeFrame,particle),
        AP_SLOT=offsetof(AttachedParticleNativeFrame,slot),
        AP_P_TYPE=offsetof(SceneryParticle,type),
        AP_P_POS_X=offsetof(SceneryParticle,pos_x),
        AP_P_POS_Y=offsetof(SceneryParticle,pos_y),
        AP_P_POS_Z=offsetof(SceneryParticle,pos_z),
        AP_P_VEL_X=offsetof(SceneryParticle,vel_x),
        AP_P_VEL_Y=offsetof(SceneryParticle,vel_y),
        AP_P_VEL_Z=offsetof(SceneryParticle,vel_z),
        AP_P_DRAG=offsetof(SceneryParticle,drag),
        AP_P_GRAVITY=offsetof(SceneryParticle,gravity),
        AP_P_FIELD_24=offsetof(SceneryParticle,field_24)
    };
    typedef char AttachedParticleNativeFrameSize[(sizeof(AttachedParticleNativeFrame)==56)?1:-1];
    typedef char AttachedParticleNativeFrameFrame[(AP_WORD==4 && AP_FRAME_BYTES==44 && AP_LOCAL_BYTES==28)?1:-1];
    typedef char AttachedParticleNativeFrameFields[(AP_ANGLE_X==16 && AP_RACER==20 && AP_AGE==24 && AP_STEP_X==28 && AP_STEP_Y==32 && AP_STEP_Z==36 && AP_LIFETIME==40 && AP_PARTICLE==48 && AP_SLOT==52)?1:-1];
    typedef char AttachedParticleNativeFrameParticle[(sizeof(SceneryParticle)==100 && AP_P_TYPE==0 && AP_P_POS_X==4 && AP_P_POS_Y==8 && AP_P_POS_Z==12 && AP_P_VEL_X==16 && AP_P_VEL_Y==20 && AP_P_VEL_Z==24 && AP_P_DRAG==28 && AP_P_GRAVITY==32 && AP_P_FIELD_24==36)?1:-1];
    __asm {
        sub esp, AP_LOCAL_BYTES
        push ebx
        push esi
        mov ebx, dword ptr [esp + AP_PARTICLE - 2*AP_WORD]
        push edi
        push ebp
        nop
        mov ecx, dword ptr [ebx + AP_P_POS_Y]
        mov eax, dword ptr [ebx + AP_P_POS_X]
        mov edi, dword ptr [ebx + AP_P_POS_Z]
        mov esi, dword ptr [ebx + AP_P_VEL_X]
        mov edx, dword ptr [ebx + AP_P_DRAG]
        mov dword ptr [esp + AP_RACER], eax
        mov eax, dword ptr [ebx + AP_P_VEL_Y]
        mov dword ptr [esp + AP_ANGLE_X], ecx
        mov ecx, dword ptr [ebx + AP_P_VEL_Z]
        mov dword ptr [esp + AP_STEP_X], eax
        mov eax, dword ptr [ebx + AP_P_GRAVITY]
        mov dword ptr [esp + AP_STEP_Y], ecx
        mov ecx, dword ptr [ebx + AP_P_FIELD_24]
        mov ebp, dword ptr [esp + AP_SLOT]
        mov dword ptr [esp + AP_STEP_Z], edx
        mov dword ptr [esp + AP_AGE], eax
        mov dword ptr [esp + AP_LIFETIME], ecx
        xor ecx, ecx
        test eax, eax
        jne attached_update_mesh
        lea eax, [ebp + ebp*4]
        lea eax, [eax + eax*4]
        shl eax, 5
        mov dword ptr [g_sceneryGeometryRecords + eax], 1
        mov dword ptr [g_sceneryGeometryRecords + 4 + eax], 1
        mov dword ptr [g_sceneryGeometryRecords + 8 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 12 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 16 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 20 + eax], 7
        mov edx, dword ptr [g_raceProjectionWidth552D80]
        mov dword ptr [g_sceneryGeometryRecords + 24 + eax], ecx
        mov dword ptr [g_sceneryGeometryRecords + 28 + eax], 0x2100
        mov dword ptr [g_sceneryGeometryRecords + 32 + eax], 0x5400
        mov dword ptr [g_sceneryGeometryRecords + 36 + eax], 0x4200
        mov dword ptr [g_sceneryGeometryRecords + 40 + eax], 0x7500
        lea edx, [edx + edx*4]
        mov dword ptr [g_sceneryGeometryRecords + 44 + eax], ecx
        add edx, edx
        lea edx, [edx + edx*2]
        lea edx, [edx + edx*4]
        mov dword ptr [g_sceneryGeometryRecords + 48 + eax], edx
        mov edx, dword ptr [g_raceProjectionHeight552F5C]
        push ecx
        push 0x14
        lea edx, [edx + edx*4]
        push ecx
        add edx, edx
        push 0xc8
        lea edx, [edx + edx*2]
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        push 2
        lea edx, [edx + edx*4]
        mov dword ptr [g_sceneryGeometryRecords + 52 + eax], edx
        add eax, offset g_sceneryGeometryRecords
        push eax
        mov eax, ebp
        shl eax, 5
        add eax, ecx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
attached_update_mesh:
        lea eax, [ebp + ebp*4]
        mov edx, dword ptr [esp + AP_AGE]
        shl edx, 3
        lea eax, [eax + eax*4]
        shl eax, 5
        lea ecx, [g_sceneryGeometryRecords + 8 + eax]
        mov eax, 0xfa
        sub eax, edx
        cmp eax, 0x32
        mov dword ptr [ecx], eax
        jge short attached_wrap_angles
        mov dword ptr [ecx], 0x32
attached_wrap_angles:
        mov eax, dword ptr [esp + AP_ANGLE_X]
        cmp eax, 0x59c00
        jle short attached_wrap_high_y
        add eax, 0x3ff
        mov ecx, 0x5a000
        sub edx, edx
        div ecx
        mov ecx, dword ptr [esp + AP_ANGLE_X]
        lea eax, [eax + eax*4]
        lea eax, [eax + eax*8]
        shl eax, 0xd
        neg eax
        add ecx, eax
        mov dword ptr [esp + AP_ANGLE_X], ecx
attached_wrap_high_y:
        cmp edi, 0x59c00
        jle short attached_wrap_high_z
        lea eax, [edi + 0x3ff]
        mov ecx, 0x5a000
        sub edx, edx
        div ecx
        lea eax, [eax + eax*4]
        lea eax, [eax + eax*8]
        shl eax, 0xd
        neg eax
        add edi, eax
attached_wrap_high_z:
        cmp esi, 0x59c00
        jle short attached_wrap_low_x
        lea eax, [esi + 0x3ff]
        mov ecx, 0x5a000
        sub edx, edx
        div ecx
        lea eax, [eax + eax*4]
        lea eax, [eax + eax*8]
        shl eax, 0xd
        neg eax
        add esi, eax
attached_wrap_low_x:
        mov eax, dword ptr [esp + AP_ANGLE_X]
        test eax, eax
        jge short attached_wrap_low_y
        mov eax, 0x59fff
        mov ecx, dword ptr [esp + AP_ANGLE_X]
        sub eax, ecx
        sub edx, edx
        mov ecx, 0x5a000
        div ecx
        mov ecx, dword ptr [esp + AP_ANGLE_X]
        lea eax, [eax + eax*4]
        lea eax, [eax + eax*8]
        shl eax, 0xd
        add ecx, eax
        mov dword ptr [esp + AP_ANGLE_X], ecx
attached_wrap_low_y:
        test edi, edi
        jge short attached_wrap_low_z
        mov eax, 0x59fff
        mov ecx, 0x5a000
        sub eax, edi
        sub edx, edx
        div ecx
        lea edx, [eax + eax*4]
        lea eax, [edx + edx*8]
        shl eax, 0xd
        add edi, eax
attached_wrap_low_z:
        test esi, esi
        jge short attached_publish_descriptor
        mov eax, 0x59fff
        mov ecx, 0x5a000
        sub eax, esi
        sub edx, edx
        div ecx
        lea edx, [eax + eax*4]
        lea eax, [edx + edx*8]
        shl eax, 0xd
        add esi, eax
attached_publish_descriptor:
        shl ebp, 5
        mov ecx, dword ptr [esp + AP_RACER]
        shl ecx, 8
        mov eax, dword ptr [esp + AP_RACER]
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        shl ecx, 2
        mov dword ptr [esp + AP_RACER], ecx
        fld qword ptr [eax + ecx]
        call _ftol
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebp + ecx + 4], eax
        mov eax, dword ptr [esp + AP_RACER]
        mov edx, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + eax + 8]
        call _ftol
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov dword ptr [ebp + ecx + 8], eax
        mov eax, dword ptr [esp + AP_RACER]
        mov edx, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + eax + 0x10]
        call _ftol
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        mov edx, dword ptr [esp + AP_ANGLE_X]
        mov dword ptr [ebp + ecx + 0xc], eax
        lea eax, [edx + edx*4]
        add eax, eax
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x10], eax
        lea eax, [edi + edi*4]
        add eax, eax
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x14], eax
        lea eax, [esi + esi*4]
        add eax, eax
        mov ecx, dword ptr [g_pSceneryObjectDescriptors]
        cdq
        and edx, 0x3ff
        add eax, edx
        sar eax, 0xa
        mov dword ptr [ebp + ecx + 0x18], eax
        mov eax, dword ptr [g_pSceneryObjectDescriptors]
        add eax, ebp
        push eax
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        je short attached_move_descriptor
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short attached_integrate
        push offset g_raceParticleErrors + PARTICLE_ERROR_SPRITE
        call Log_Printf
        jmp short attached_renderer_cleanup
attached_move_descriptor:
        call Lisa_MoveDynamicObject
attached_renderer_cleanup:
        add esp, 4
attached_integrate:
        mov eax, dword ptr [esp + AP_STEP_X]
        mov ecx, dword ptr [esp + AP_ANGLE_X]
        add ecx, eax
        mov edx, dword ptr [esp + AP_STEP_Y]
        add edi, edx
        mov eax, dword ptr [esp + AP_STEP_Z]
        add esi, eax
        mov dword ptr [esp + AP_ANGLE_X], ecx
        mov ecx, dword ptr [esp + AP_AGE]
        mov eax, dword ptr [esp + AP_LIFETIME]
        inc ecx
        mov dword ptr [esp + AP_AGE], ecx
        cmp ecx, eax
        jl short attached_publish_rotations
        add ebp, dword ptr [g_pSceneryObjectDescriptors]
        push ebp
        call sub_00447150
        add esp, 4
        mov dword ptr [ebx + AP_P_TYPE], 0
attached_publish_rotations:
        mov eax, dword ptr [esp + AP_ANGLE_X]
        mov ecx, dword ptr [esp + AP_AGE]
        pop ebp
        mov dword ptr [ebx + AP_P_POS_Y], eax
        mov dword ptr [ebx + AP_P_POS_Z], edi
        mov dword ptr [ebx + AP_P_VEL_X], esi
        pop edi
        mov dword ptr [ebx + AP_P_GRAVITY], ecx
        pop esi
        pop ebx
        add esp, AP_LOCAL_BYTES
        ret
    }
}

#include "race_particle_random_sprite.h"
const volatile double g_raceRandomParticlePositiveRange = 5.0; /* VA0047A1C0 */
const volatile double g_raceRandomParticleFirstBias = 8.0; /* VA0047A1C8 */
const volatile double g_raceRandomParticleNegativeRange = -5.0; /* VA0047A1D0 */
const volatile double g_raceRandomParticleVertexBias = 4.0; /* VA0047A1D8 */
const volatile double g_raceRandomParticleEmissionLimit = 0.85; /* VA0047A1E0 */
const volatile double g_raceRandomParticleVelocityBias = 1.0; /* VA0047A1E8 */
const volatile double g_raceRandomParticleFixedScale = 1024.0; /* VA0047A1F0 */
const volatile double g_raceRandomParticleSoundRange = 24.0; /* VA0047A1F8 */
const volatile double g_raceRandomParticleSoundLimit = 2.0; /* VA0047A200 */
const volatile double g_raceRandomParticleDragScale = 0.0009765625; /* VA0047A208 */
/* Seven rectangles consumed by type1, step256, lifetime28; not an allocation-end claim. */
extern int32_t g_raceRandomParticleFrames[7][4];
typedef char RaceRandomFrames112[(sizeof(g_raceRandomParticleFrames) == 112) ? 1 : -1];
typedef char RaceRandomError36[(sizeof(g_raceParticleErrors.flying_parts) == 36) ? 1 : -1];
#define RANDOM_MESH() ((volatile RaceRandomParticleMesh *)((uint32_t)g_sceneryGeometryRecords + (uint32_t)slot * 800u))
#define RANDOM_DESCRIPTOR() ((volatile LisaObjectDescriptor *)((uint32_t)g_pSceneryObjectDescriptors + (uint32_t)slot * 32u))
#define RANDOM_WRAP(v) do { \
    if ((v) > 0x384000) (v) = (int32_t)((uint32_t)(v) - 0x384000u); \
    if ((v) < 0) (v) = (int32_t)((uint32_t)(v) + 0x384000u); \
} while (0)
/* @original sub_0042FC80 (IGN_WIN.EXE @ 0x0042FC80, original source unknown)
 * @fidelity EXACT
 */
void sub_0042FC80(SceneryParticle *particle, int32_t slot)
{
    volatile SceneryParticle *p = particle;
    volatile RaceRandomParticleMesh *mesh;
    volatile LisaObjectDescriptor *descriptor;
    int32_t x, y, z, vx, vy, vz, drag, gravity;
    int32_t ax, ay, az, sx, sy, sz, material, variant, mode, age, lifetime;
    int32_t converted, sound_x, sound_z;
    unsigned short status;
    y = p->pos_y; x = p->pos_x; z = p->pos_z;
    vx = p->vel_x; vy = p->vel_y; vz = p->vel_z;
    drag = p->drag; gravity = p->gravity;
    ax = p->field_24; az = p->field_2c; ay = p->field_28;
    sx = p->rot_x; sy = p->rot_y; sz = p->rot_z;
    material = p->field_3c; variant = p->field_40; mode = p->field_44;
    age = p->field_48; lifetime = p->field_4c;
    if (age == 0) {
        mesh = RANDOM_MESH(); mesh->vertex_count = 3; mesh->polygon_count = 2;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceRandomParticlePositiveRange }
        __asm { fadd g_raceRandomParticleFirstBias }
        mesh->vertices[0].x = (int32_t)_ftol();
        mesh->vertices[0].y = 0; mesh->vertices[0].z = 0;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceRandomParticleNegativeRange }
        __asm { fsub g_raceRandomParticleVertexBias }
        mesh->vertices[1].x = (int32_t)_ftol();
        mesh->vertices[1].y = 0;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceRandomParticleNegativeRange }
        __asm { fsub g_raceRandomParticleVertexBias }
        mesh->vertices[1].z = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceRandomParticleNegativeRange }
        __asm { fsub g_raceRandomParticleVertexBias }
        mesh->vertices[2].x = (int32_t)_ftol();
        mesh->vertices[2].y = 0;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceRandomParticlePositiveRange }
        __asm { fadd g_raceRandomParticleVertexBias }
        mesh->vertices[2].z = (int32_t)_ftol();
        mesh->faces[0].field_00 = 15;
        mesh->faces[0].indices[0] = 0; mesh->faces[0].indices[1] = 1; mesh->faces[0].indices[2] = 2;
        mesh->faces[0].field_10 = material;
        mesh->faces[1].field_00 = 15;
        mesh->faces[1].indices[0] = 0; mesh->faces[1].indices[1] = 2; mesh->faces[1].indices[2] = 1;
        mesh->faces[1].field_10 = material;
        descriptor = RANDOM_DESCRIPTOR();
        Lisa_SetDynamicObjectMesh(descriptor, (const volatile LisaObjectMesh *)mesh, NULL, 200, 0, 0, 0);
    }
    if (mode == 0 || mode == 1) {
        __asm { call Random_GetUnitFloat }
        __asm { fcomp g_raceRandomParticleEmissionLimit }
        __asm { fnstsw status }
        if (!(status & 0x4100)) {
            g_raceParticleScratch.pos_x = x; g_raceParticleScratch.pos_y = y; g_raceParticleScratch.pos_z = z;
            if (mode == 0) {
                g_raceParticleScratch.type = 1; g_raceParticleScratch.vel_x = 0;
            } else {
                g_raceParticleScratch.vel_x = 0; g_raceParticleScratch.type = 1;
            }
            __asm { call Random_GetUnitFloat }
            __asm { fadd g_raceRandomParticleVelocityBias }
            if (mode == 1) { __asm { fmul g_raceRandomParticleFixedScale } }
            g_raceParticleScratch.vel_y = (int32_t)_ftol();
            g_raceParticleScratch.vel_z = 0; g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_28 = 0;
            g_raceParticleScratch.drag = 1024;
            if (mode == 0) {
                g_raceParticleScratch.field_2c = 409;
                g_raceParticleScratch.field_24 = (int32_t)((uint32_t)variant + 4u);
            } else {
                g_raceParticleScratch.field_24 = 7;
                g_raceParticleScratch.field_2c = 256;
            }
            g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0;
            g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0;
            g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0;
            if (mode == 0) g_raceParticleScratch.field_54 = 0;
            g_raceParticleScratch.rot_x = 0xc800;
            if (mode == 1) g_raceParticleScratch.field_54 = 0;
            g_raceParticleScratch.rot_y = 0x800;
            g_raceParticleScratch.rot_z = (int32_t)(mode == 0 ? g_raceEffectFrames498118 : g_raceRandomParticleFrames);
            g_raceParticleScratch.field_58 = mode == 0 ? 19 : 28;
            converted = (int32_t)sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
            if (mode == 1 && converted != -1) {
                __asm { call Random_GetUnitFloat }
                __asm { fmul g_raceRandomParticleSoundRange }
                __asm { fcomp g_raceRandomParticleSoundLimit }
                __asm { fnstsw status }
                if (status & 0x100) {
                    sound_z = z / 1024; sound_x = x / 1024;
                    __asm { push sound_z }
                    __asm { fild dword ptr [esp] }
                    __asm { fstp dword ptr [esp] }
                    __asm { push sound_x }
                    __asm { fild dword ptr [esp] }
                    __asm { push 0 }
                    __asm { push 0 }
                    __asm { push 0x4000 }
                    __asm { push 0 }
                    __asm { push 8 }
                    __asm { push 2 }
                    __asm { push 0 }
                    __asm { fstp dword ptr [esp + 0x1c] }
                    __asm { call Race_PlaySpatialSound }
                    __asm { add esp, 36 }
                }
            }
        }
    }
    ax = (int32_t)((uint32_t)ax + (uint32_t)sx);
    ay = (int32_t)((uint32_t)ay + (uint32_t)sy);
    az = (int32_t)((uint32_t)az + (uint32_t)sz);
    RANDOM_WRAP(ax); RANDOM_WRAP(ay); RANDOM_WRAP(az);
    descriptor = RANDOM_DESCRIPTOR(); descriptor->position_x = x / 1024;
    descriptor = RANDOM_DESCRIPTOR(); descriptor->position_y = y / 1024;
    descriptor = RANDOM_DESCRIPTOR(); descriptor->position_z = z / 1024;
    descriptor = RANDOM_DESCRIPTOR(); descriptor->parameter_x = ax / 1024;
    descriptor = RANDOM_DESCRIPTOR(); descriptor->parameter_y = ay / 1024;
    descriptor = RANDOM_DESCRIPTOR(); descriptor->parameter_z = az / 1024;
    descriptor = RANDOM_DESCRIPTOR();
    if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
    else if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceParticleErrors.flying_parts);
    x = (int32_t)((uint32_t)x + (uint32_t)vx);
    __asm { fild drag }
    __asm { fild vx }
    y = (int32_t)((uint32_t)y + (uint32_t)vy);
    __asm { fmul st(0),st(1) }
    z = (int32_t)((uint32_t)z + (uint32_t)vz);
    __asm { fmul g_raceRandomParticleDragScale }
    converted = (int32_t)_ftol();
    __asm { fild vz }
    vy = (int32_t)((uint32_t)vy + (uint32_t)gravity);
    vx = converted;
    __asm { fmulp st(1),st(0) }
    __asm { fmul g_raceRandomParticleDragScale }
    vz = (int32_t)_ftol();
    age = (int32_t)((uint32_t)age + 1u);
    if (age >= lifetime) {
        sub_00447150((uint8_t *)RANDOM_DESCRIPTOR());
        p->type = 0;
    }
    p->pos_x = x; p->pos_y = y; p->pos_z = z;
    p->vel_x = vx; p->vel_y = vy; p->vel_z = vz;
    p->field_24 = ax; p->field_28 = ay; p->field_2c = az;
    p->field_48 = age;
}
#undef RANDOM_WRAP
#undef RANDOM_DESCRIPTOR
#undef RANDOM_MESH

#include "race_particle_palette.h"
/* Count/vertex/primitive numeric initializers; no executable bytes. */
RaceLightningMesh g_raceLightningMesh = { /* VA00493CF0; consumed652-byte mesh */
    17, 22,
    {{10,-920,11}, {1,-187,5}, {21,-212,3}, {9,-172,4}, {-9,-160,6},
     {-14,-921,11}, {10,-920,-8}, {1,-187,-3}, {21,-212,-2}, {0,-1,0},
     {9,-172,-3}, {-9,-160,-5}, {-14,-921,-8}, {60,-16,58}, {-61,-16,58},
     {60,-16,-63}, {-61,-16,-63}},
    {{15,{3,9,2},251}, {15,{3,2,1},251}, {15,{4,3,1},251},
     {15,{5,4,1},251}, {15,{5,1,0},251}, {15,{0,1,7},251},
     {15,{0,7,6},251}, {15,{1,2,8},251}, {15,{1,8,7},251},
     {15,{2,9,8},251}, {15,{9,3,10},251}, {15,{3,4,11},251},
     {15,{3,11,10},251}, {15,{4,5,12},251}, {15,{4,12,11},251},
     {15,{8,9,10},251}, {15,{7,8,10},251}, {15,{7,10,11},251},
     {15,{7,11,12},251}, {15,{6,7,12},251},
     {20,{13,15,16},0}, {20,{13,16,14},0}}
};
const volatile double g_raceLightningSpread = 4.0; /* VA0047A210 */
const volatile double g_raceLightningFixedScale = 1024.0; /* VA0047A218 */
const volatile double g_raceLightningVerticalRange = 3.0; /* VA0047A220 */
const volatile double g_raceLightningSizeRange = -5.0; /* VA0047A228 */
const volatile double g_raceLightningSizeBias = 15.0; /* VA0047A230 */
const volatile double g_raceLightningSmokeBias = 1.0; /* VA0047A238 */
const volatile double g_raceLightningPitchRange = 50.0; /* VA0047A240 */
const volatile double g_raceLightningYawRange = 3599.0; /* VA0047A248 */
typedef char RaceLightningError34[(sizeof(g_raceParticleErrors.lightning) == 34) ? 1 : -1];
#define LIGHTNING_DESCRIPTOR() ((volatile LisaObjectDescriptor *)((uint32_t)g_pSceneryObjectDescriptors + (uint32_t)slot * 32u))
/* Native immediate-double call slots avoid VC4.2 argument FLD/FSTP temporaries. */
#define LIGHTNING_PALETTE(R, G, B, LOW, HIGH) \
    __asm { push 0 } \
    __asm { push HIGH } \
    __asm { push LOW } \
    __asm { push B } \
    __asm { push G } \
    __asm { push R } \
    __asm { mov eax, g_pTrackCOL } \
    __asm { add eax, 8 } \
    __asm { push eax } \
    __asm { call Race_FadePalette } \
    __asm { add esp, 28 } \
    __asm { push eax } \
    __asm { call Gfx_SetPaletteNative } \
    __asm { add esp, 4 }
/* @original sub_00430300 (IGN_WIN.EXE @ 0x00430300, original source unknown)
 * @fidelity EXACT
 */
void sub_00430300(SceneryParticle *particle, int32_t slot)
{
    volatile SceneryParticle *p = particle;
    volatile LisaObjectDescriptor *descriptor;
    int32_t x, y, z, age, lifetime, i, converted;
    y = p->pos_y; z = p->pos_z; x = p->pos_x;
    age = p->vel_y; lifetime = p->vel_z;
    if (age == 0) {
        descriptor = LIGHTNING_DESCRIPTOR();
        Lisa_SetDynamicObjectMesh(descriptor, (const volatile LisaObjectMesh *)&g_raceLightningMesh, NULL, 301, 0, 100, 0);
        i = 8;
        do {
            g_raceParticleScratch.pos_x = x; g_raceParticleScratch.pos_y = y;
            g_raceParticleScratch.type = 2; g_raceParticleScratch.pos_z = z;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceLightningSpread }
            __asm { fsub g_raceLightningSpread }
            __asm { fmul g_raceLightningFixedScale }
            g_raceParticleScratch.vel_x = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceLightningVerticalRange }
            __asm { fadd g_raceLightningVerticalRange }
            __asm { fmul g_raceLightningFixedScale }
            g_raceParticleScratch.vel_y = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceLightningSpread }
            __asm { fsub g_raceLightningSpread }
            __asm { fmul g_raceLightningFixedScale }
            converted = (int32_t)_ftol();
            g_raceParticleScratch.drag = 993; g_raceParticleScratch.gravity = -153;
            g_raceParticleScratch.vel_z = converted;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceLightningSizeRange }
            __asm { fadd g_raceLightningSizeBias }
            __asm { fmul g_raceLightningFixedScale }
            g_raceParticleScratch.field_24 = (int32_t)_ftol();
            g_raceParticleScratch.field_28 = -614; g_raceParticleScratch.field_2c = 1;
            g_raceParticleScratch.rot_x = 0; g_raceParticleScratch.rot_y = 15;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        i = 4;
        do {
            g_raceParticleScratch.pos_x = x; g_raceParticleScratch.pos_y = y; g_raceParticleScratch.pos_z = z;
            g_raceParticleScratch.vel_x = 0; g_raceParticleScratch.type = 1;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceLightningVerticalRange }
            __asm { fadd g_raceLightningSmokeBias }
            __asm { fmul g_raceLightningFixedScale }
            g_raceParticleScratch.vel_y = (int32_t)_ftol();
            g_raceParticleScratch.vel_z = 0; g_raceParticleScratch.gravity = 0;
            g_raceParticleScratch.field_28 = 0;
            g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0;
            g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0;
            g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0;
            g_raceParticleScratch.field_54 = 0;
            g_raceParticleScratch.drag = 1024; g_raceParticleScratch.field_24 = 5;
            g_raceParticleScratch.field_2c = 153; g_raceParticleScratch.rot_x = 0x19000;
            g_raceParticleScratch.rot_y = 0x1000;
            g_raceParticleScratch.rot_z = (int32_t)g_raceEffectFrames498118;
            g_raceParticleScratch.field_58 = 50;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        g_resetWord5285D0 = 1;
    }
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->position_x = x / 1024;
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->position_y = y / 1024;
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->position_z = z / 1024;
    __asm { call Random_GetUnitFloat }
    __asm { fmul g_raceLightningPitchRange }
    converted = (int32_t)_ftol();
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->parameter_x = converted;
    __asm { call Random_GetUnitFloat }
    __asm { fmul g_raceLightningYawRange }
    converted = (int32_t)_ftol();
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->parameter_y = converted;
    descriptor = LIGHTNING_DESCRIPTOR(); descriptor->parameter_z = 0;
    descriptor = LIGHTNING_DESCRIPTOR();
    if (descriptor->runtime_state != 0) {
        if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceParticleErrors.lightning);
    } else Lisa_MoveDynamicObject(descriptor);
    if (g_WeatherViewportCount == 1) {
        if (age == 0) { LIGHTNING_PALETTE(255,255,255,0x9999999a,0x3fd99999) }
        if (age == 1) { LIGHTNING_PALETTE(255,255,255,0x9999999a,0x3fe99999) }
        if (age == 2) { LIGHTNING_PALETTE(255,255,255,0x9999999a,0x3fd99999) }
        if (age == 3) { LIGHTNING_PALETTE(255,255,255,0,0) }
        if (age == 4) { LIGHTNING_PALETTE(34,34,49,0,0x3fe00000) }
        if (age == 5) { LIGHTNING_PALETTE(34,34,49,0,0x3fe00000) }
    }
    age = (int32_t)((uint32_t)age + 1u);
    if (age >= lifetime) {
        sub_00447150((uint8_t *)LIGHTNING_DESCRIPTOR());
        p->type = 0;
        g_resetWord5285D0 = 0;
    }
    p->vel_y = age;
}
#undef LIGHTNING_DESCRIPTOR

#undef LIGHTNING_PALETTE

#include "race_easing_lookup.h"
const volatile double g_raceEasingInputScale = 200.0; /* VA0047A530 */
const volatile double g_raceEasingOutputScale = 0.005; /* VA0047A538 */
/* Consumed view for fractions0..1; not an allocation-end or domain check. */
int32_t g_raceEasingSamples[201] = { /* VA004944E0 */
    0,1,1,1,1,1,1,1,1,2,2,2,
    2,2,3,3,3,3,3,4,4,4,5,5,
    5,6,6,6,6,7,7,7,8,8,9,9,
    9,10,10,11,11,11,12,12,13,13,14,14,
    14,15,16,16,17,17,18,19,19,20,21,21,
    22,23,24,25,26,27,28,29,29,30,31,32,
    34,35,37,38,40,42,44,45,47,48,50,52,
    53,55,58,60,61,63,65,67,69,70,73,76,
    79,80,82,84,87,89,90,93,95,98,99,101,
    103,106,108,109,112,115,118,119,122,125,128,129,
    131,133,135,137,138,140,143,145,146,148,151,153,
    154,156,158,160,161,162,163,164,165,166,167,169,
    170,171,172,174,175,176,177,177,178,179,180,181,
    181,182,183,184,184,185,185,186,187,187,188,188,
    189,190,190,190,191,191,192,192,192,193,194,194,
    194,195,195,195,196,196,196,196,197,197,197,198,
    198,198,199,199,199,199,199,199,199,
};
typedef char RaceEasingSamples804[(sizeof(g_raceEasingSamples) == 804) ? 1 : -1];


#include "race_particle_moving_effect.h"
const volatile double g_raceMovingRange = 100.0; /* VA0047A100 */
const volatile double g_raceMovingSpread = 12.0; /* VA0047A108 */
const volatile double g_raceMovingBias = 6.0; /* VA0047A110 */
const volatile double g_raceMovingFixedScale = 1024.0; /* VA0047A118 */
const volatile double g_raceMovingVerticalRange = 5.0; /* VA0047A120 */
const volatile double g_raceMovingHalfRange = 50.0; /* VA0047A128 */
const volatile double g_raceMovingSmokeSpread = 20.0; /* VA0047A130 */
const volatile double g_raceMovingFlareRange = 300.0; /* VA0047A138 */
const volatile double g_raceMovingFlareBias = 250.0; /* VA0047A140 */
const volatile double g_raceMovingProbabilityAge = 0.0025; /* VA0047A148 */
const volatile double g_raceMovingProbabilityBias = 0.8; /* VA0047A150 */
const volatile double g_raceMovingSmokeOffset = 40.0; /* VA0047A158 */
const volatile double g_raceMovingVelocityRange = 2.0; /* VA0047A160 */
const volatile double g_raceMovingVelocityBias = 1.0; /* VA0047A168 */
const volatile double g_raceMovingRiseRange = 4.0; /* VA0047A170 */
const volatile double g_raceMovingConfigRange = 25.0; /* VA0047A178 */
const volatile double g_raceMovingAngleRange = 359.0; /* VA0047A180 */
const volatile double g_raceMovingHalfPi = 1.5707963267949; /* VA0047A188 */
const volatile double g_raceMovingZero = 0.0; /* VA0047A190 */
const volatile double g_raceMovingFullTurn = 6.2831853071796; /* VA0047A198 */
const volatile double g_raceMovingPhaseScale = 0.025; /* VA0047A1A0 */
const volatile double g_raceMovingPi = 3.1415926535898; /* VA0047A1A8 */
const volatile double g_raceMovingNegativePi = -3.1415926535898; /* VA0047A1B0 */
const volatile double g_raceMovingSeparation = 120.0; /* VA0047A1B8 */
/* Fifteen consumed rows: step614, age0..25, read before frame advance. */
extern int32_t g_raceMovingFrames[15][4];
typedef char RaceMovingFrames240[(sizeof(g_raceMovingFrames) == 240) ? 1 : -1];
#define MOVING_RACER() ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset))
#define MOVING_WORD(p, n) (*(volatile int32_t *)((uint8_t *)(p) + (n)))
#define MOVING_ADD(a,b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define MOVING_SUB(a,b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)))
#define MOVING_DESCRIPTOR(base, off) ((volatile LisaObjectDescriptor *)((uint32_t)(base) + (off)))
#define MOVING_ROAD_ANGLE() \
    __asm { mov ecx, angle_address } \
    __asm { fld qword ptr [ecx] } \
    __asm { fsub g_raceMovingHalfPi } \
    __asm { fcom g_raceMovingZero }
#define MOVING_SAVE_ROAD_ANGLE() \
    __asm { fstp angle.value } \
    __asm { fnstsw status }
#define MOVING_ADD_TURN() \
    __asm { fld angle.value } \
    __asm { fadd g_raceMovingFullTurn } \
    __asm { fstp angle.value }
#define MOVING_EASE() \
    __asm { lea eax, fraction } \
    __asm { push dword ptr [eax + 4] } \
    __asm { push dword ptr [eax] } \
    __asm { call sub_004358E0 } \
    __asm { add esp, 8 }
/* @original sub_0042ED60 (IGN_WIN.EXE @ 0x0042ED60, original source unknown)
 * @fidelity EXACT
 */
void sub_0042ED60(SceneryParticle *particle, int32_t slot)
{
    volatile SceneryParticle *p = particle;
    volatile uint8_t *racer, *other, *vertices, *polygon, *road, *angle_address, *reverse_address;
    /* VC4.2 otherwise delays the MSH-base read past the guarded PLC z read. */
    volatile uint8_t * volatile mesh;
    volatile RaceMovingPlacementView *placement;
    volatile LisaObjectDescriptor *descriptor;
    SoundVoice *voice;
    uint32_t racer_offset, descriptor_offset, wheel_offset, model_offset;
    int32_t x, y, z, index, age, lifetime, branch, i, temporary, sound_x, sound_z;
    int32_t node, magnitude, section, skipped, sum_x, sum_y, sum_z, count;
    int32_t base_x, base_y, base_z, polygons, a, b, c, vx, vz, mean_x, mean_y, mean_z, blocked;
    RaceMovingDouble angle, target_angle, alternate_angle, step, fraction;
    unsigned short status;

    sum_x = 0; sum_z = 0; count = 0; sum_y = 0;
    x = p->pos_x; y = p->pos_y; z = p->pos_z;
    index = p->vel_x; age = p->vel_y; lifetime = p->vel_z; branch = p->drag;
    racer_offset = (uint32_t)index * 0x484cu;
    racer = MOVING_RACER(); MOVING_WORD(racer,0x534) = 0; MOVING_WORD(racer,0x538) = 0x40590000;
    racer = MOVING_RACER(); MOVING_WORD(racer,0x53c) = 0;
    descriptor_offset = (uint32_t)index * 32u; wheel_offset = (uint32_t)index * 128u;
    if (age == 0) {
        descriptor = MOVING_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
        if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 0u);
        if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
        if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
        if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
        if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        descriptor = g_pRaceShadowDescriptors552F20;
        descriptor = (volatile LisaObjectDescriptor *)((volatile uint8_t *)descriptor + descriptor_offset);
        if (descriptor->runtime_state != 0 && g_raceObjectUpdateSuppression54F930 == 0) sub_00447150((uint8_t *)descriptor);
        if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
            descriptor = MOVING_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
            if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
        }
        racer = MOVING_RACER(); temporary = MOVING_WORD(racer,4); MOVING_WORD(racer,0x388) = temporary; temporary = MOVING_WORD(racer,0); MOVING_WORD(racer,0x384) = temporary;
        racer = MOVING_RACER(); temporary = MOVING_WORD(racer,12); MOVING_WORD(racer,0x390) = temporary; temporary = MOVING_WORD(racer,8); MOVING_WORD(racer,0x38c) = temporary;
        racer = MOVING_RACER(); temporary = MOVING_WORD(racer,20); MOVING_WORD(racer,0x398) = temporary; temporary = MOVING_WORD(racer,16); MOVING_WORD(racer,0x394) = temporary;
        racer = MOVING_RACER(); temporary = MOVING_WORD(racer,0xfc); MOVING_WORD(racer,0x380) = temporary; temporary = MOVING_WORD(racer,0xf8); MOVING_WORD(racer,0x37c) = temporary;
        racer = MOVING_RACER(); MOVING_WORD(racer,0x270) = 1;
        racer = MOVING_RACER();
        if (MOVING_WORD(racer,0x298) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)MOVING_WORD(racer,0x99c));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            MOVING_WORD(racer,0x298) = 0;
        }
        racer = MOVING_RACER();
        if (MOVING_WORD(racer,0x29c) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)MOVING_WORD(racer,0x9a0));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            MOVING_WORD(racer,0x29c) = 0;
        }
        g_raceParticleScratch.pos_x = x; g_raceParticleScratch.pos_y = y; g_raceParticleScratch.pos_z = z;
        g_raceParticleScratch.vel_x = 0; g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_z = 0;
        g_raceParticleScratch.drag = 1024; g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_28 = 0;
        g_raceParticleScratch.type = 4; g_raceParticleScratch.field_24 = 6;
        g_raceParticleScratch.rot_y = 0; g_raceParticleScratch.field_3c = 0;
        g_raceParticleScratch.field_2c = 614; g_raceParticleScratch.rot_x = 0x89800;
        g_raceParticleScratch.rot_z = (int32_t)g_raceMovingFrames; g_raceParticleScratch.field_40 = 26;
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        i = 15;
        do {
            g_raceParticleScratch.pos_x = x; g_raceParticleScratch.pos_y = y; g_raceParticleScratch.pos_z = z; g_raceParticleScratch.type = 5;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingSpread }
            __asm { fsub g_raceMovingBias }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.vel_x = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingVerticalRange }
            __asm { fadd g_raceMovingVerticalRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.vel_y = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingSpread }
            __asm { fsub g_raceMovingBias }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.vel_z = (int32_t)_ftol();
            g_raceParticleScratch.drag = 1024; g_raceParticleScratch.field_24 = 0; g_raceParticleScratch.field_28 = 0;
            g_raceParticleScratch.gravity = -358; g_raceParticleScratch.field_2c = 0;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingRange }
            __asm { fsub g_raceMovingHalfRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.rot_x = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingRange }
            __asm { fsub g_raceMovingHalfRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.rot_y = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingRange }
            __asm { fsub g_raceMovingHalfRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.rot_z = (int32_t)_ftol();
            g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_48 = 0;
            g_raceParticleScratch.field_40 = 1; g_raceParticleScratch.field_44 = 1; g_raceParticleScratch.field_4c = 60;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        sound_z = z / 1024; sound_x = x / 1024;
        __asm { push sound_z }
        __asm { fild dword ptr [esp] }
        __asm { fstp dword ptr [esp] }
        __asm { push sound_x }
        __asm { fild dword ptr [esp] }
        __asm { push 0 }
        __asm { push 22000 }
        __asm { push 0xe000 }
        __asm { push 0 }
        __asm { push 4 }
        __asm { push 2 }
        __asm { push 0 }
        __asm { fstp dword ptr [esp + 28] }
        __asm { call Race_PlaySpatialSound }
        __asm { add esp, 36 }
    }
    if ((age & 1) && age <= 20) {
        g_raceParticleScratch.type = 4;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingRange }
        __asm { fild x }
        __asm { fxch st(1) }
        __asm { fsub g_raceMovingHalfRange }
        __asm { fmul g_raceMovingFixedScale }
        __asm { faddp st(1),st(0) }
        g_raceParticleScratch.pos_x = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingSmokeSpread }
        __asm { fild y }
        __asm { fxch st(1) }
        __asm { fmul g_raceMovingFixedScale }
        __asm { faddp st(1),st(0) }
        g_raceParticleScratch.pos_y = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingRange }
        __asm { fild z }
        __asm { fxch st(1) }
        __asm { fsub g_raceMovingHalfRange }
        __asm { fmul g_raceMovingFixedScale }
        __asm { faddp st(1),st(0) }
        g_raceParticleScratch.pos_z = (int32_t)_ftol();
        g_raceParticleScratch.vel_x = 0; g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_z = 0;
        g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_28 = 0;
        g_raceParticleScratch.drag = 1024; g_raceParticleScratch.field_24 = 6; g_raceParticleScratch.field_2c = 614;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingFlareRange }
        __asm { fadd g_raceMovingFlareBias }
        __asm { fmul g_raceMovingFixedScale }
        g_raceParticleScratch.rot_x = (int32_t)_ftol();
        g_raceParticleScratch.rot_y = 0; g_raceParticleScratch.field_3c = 0;
        g_raceParticleScratch.rot_z = (int32_t)g_raceMovingFrames; g_raceParticleScratch.field_40 = 26;
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
    }
    __asm { call Random_GetUnitFloat }
    __asm { fild age }
    __asm { fmul g_raceMovingProbabilityAge }
    __asm { fadd g_raceMovingProbabilityBias }
    __asm { fcompp }
    __asm { fnstsw status }
    if (status & 0x100) {
        g_raceParticleScratch.type = 1;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingSmokeOffset }
        __asm { fild x }
        __asm { faddp st(1),st(0) }
        __asm { fsub g_raceMovingSmokeSpread }
        g_raceParticleScratch.pos_x = (int32_t)_ftol();
        g_raceParticleScratch.pos_y = y;
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingSmokeOffset }
        __asm { fild z }
        __asm { faddp st(1),st(0) }
        __asm { fsub g_raceMovingSmokeSpread }
        g_raceParticleScratch.pos_z = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingVelocityRange }
        __asm { fsub g_raceMovingVelocityBias }
        __asm { fmul g_raceMovingFixedScale }
        g_raceParticleScratch.vel_x = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingRiseRange }
        __asm { fadd g_raceMovingVelocityRange }
        __asm { fmul g_raceMovingFixedScale }
        g_raceParticleScratch.vel_y = (int32_t)_ftol();
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceMovingVelocityRange }
        __asm { fsub g_raceMovingVelocityBias }
        __asm { fmul g_raceMovingFixedScale }
        temporary = (int32_t)_ftol();
        g_raceParticleScratch.drag = 1024; g_raceParticleScratch.field_24 = 5; g_raceParticleScratch.field_2c = 102;
        g_raceParticleScratch.rot_x = 0x4b000; g_raceParticleScratch.rot_y = 0x800;
        g_raceParticleScratch.rot_z = (int32_t)g_raceEffectFrames498118; g_raceParticleScratch.vel_z = temporary;
        g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_28 = 0;
        g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0;
        g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0;
        g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0;
        g_raceParticleScratch.field_54 = 0; g_raceParticleScratch.field_58 = 79;
        sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
    }
    if (age <= 20) {
        __asm { call Random_GetUnitFloat }
        temporary = MOVING_SUB(20,age);
        racer = (volatile uint8_t *)((uint32_t)g_pVehicleConfigs + (uint32_t)index * 200u);
        __asm { fild temporary }
        __asm { fmulp st(1),st(0) }
        __asm { fmul g_raceMovingConfigRange }
        __asm { mov ecx, racer }
        __asm { fstp qword ptr [ecx + 0x38] }
    }
    if (MOVING_SUB(lifetime,age) == 20 && branch == 1) {
        i = 10;
        do {
            g_raceParticleScratch.type = 11; g_raceParticleScratch.pos_x = index; g_raceParticleScratch.pos_y = 0;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingAngleRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.pos_z = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceMovingAngleRange }
            __asm { fmul g_raceMovingFixedScale }
            g_raceParticleScratch.vel_x = (int32_t)_ftol();
            g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_z = 0;
            g_raceParticleScratch.drag = 0x2800; g_raceParticleScratch.field_24 = 60; g_raceParticleScratch.gravity = 0;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        racer = MOVING_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 16] }
        __asm { call _ftol }
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx] }
        __asm { push eax }
        __asm { fild dword ptr [esp] }
        __asm { fstp dword ptr [esp] }
        __asm { call _ftol }
        __asm { push eax }
        __asm { fild dword ptr [esp] }
        __asm { push 0 }
        __asm { push 0 }
        __asm { push 0xe000 }
        __asm { push 0 }
        __asm { push 3 }
        __asm { push 4 }
        __asm { fstp dword ptr [esp + 24] }
        __asm { push 0 }
        __asm { call Race_PlaySpatialSound }
        __asm { add esp, 36 }
    }
    if (age > MOVING_SUB(lifetime,40)) {
        racer = MOVING_RACER(); /* Retained through the first easing call. */
        node = MOVING_WORD(racer,0x364);
        temporary = node >> 31;
        magnitude = MOVING_SUB((uint32_t)node ^ (uint32_t)temporary,temporary);
        temporary = *(volatile int32_t *)&g_TrackSplineCount;
        if (MOVING_ADD(magnitude,2) < temporary) {
            if (node >= 0) {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                angle_address = road + 52;
                MOVING_ROAD_ANGLE();
                section = MOVING_WORD(road,48);
                MOVING_SAVE_ROAD_ANGLE();
                if (status & 0x100) { MOVING_ADD_TURN(); }
            } else {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)magnitude * 24u);
                angle_address = road + 64; reverse_address = road + 60;
                MOVING_ROAD_ANGLE();
                section = MOVING_WORD(reverse_address,0);
                MOVING_SAVE_ROAD_ANGLE();
                if (status & 0x100) { MOVING_ADD_TURN(); }
                if (section == 10000) {
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                    angle_address = road + 52;
                    MOVING_ROAD_ANGLE();
                    section = MOVING_WORD(road,48);
                    MOVING_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { MOVING_ADD_TURN(); }
                }
                if (section == -2) {
                    skipped = 0;
                    do {
                        section = MOVING_WORD(reverse_address,24);
                        reverse_address += 24;
                        ++skipped;
                    } while (section == -2);
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)MOVING_ADD(magnitude,skipped) * 24u);
                    angle_address = road + 52;
                    MOVING_ROAD_ANGLE();
                    section = MOVING_WORD(road,48);
                    MOVING_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { MOVING_ADD_TURN(); }
                }
            }
        } else {
            road = (volatile uint8_t *)g_pTrackRoadSequence; angle_address = road + 4;
            MOVING_ROAD_ANGLE();
            section = MOVING_WORD(road,0);
            MOVING_SAVE_ROAD_ANGLE();
            if (status & 0x100) { MOVING_ADD_TURN(); }
        }
        placement = (volatile RaceMovingPlacementView *)((uint32_t)g_pActivePLC + (uint32_t)section * 20u);
        base_x = MOVING_ADD(placement->x,25600); base_y = placement->y;
        mesh = (volatile uint8_t *)g_pActiveMSH;
        base_z = MOVING_ADD(placement->z,25600);
        model_offset = (uint32_t)placement->mesh_word_offset * 4u;
        mesh = (volatile uint8_t *)((uint32_t)mesh + model_offset);
        temporary = MOVING_WORD(mesh,0);
        polygons = MOVING_WORD(mesh,4);
        vertices = mesh + 8;
        polygon = (volatile uint8_t *)((uint32_t)mesh + (uint32_t)temporary * 12u + 8u);
        if (polygons > 0) {
            do {
                a = MOVING_WORD(polygon,4); b = MOVING_WORD(polygon,8); c = MOVING_WORD(polygon,12);
                if (((uint32_t)MOVING_WORD(polygon,0) & 0xffff0000u) < 0x280000u) {
                    temporary = MOVING_WORD(vertices,(uint32_t)a * 12u); sum_x = MOVING_ADD(sum_x,MOVING_ADD(temporary,base_x));
                    temporary = MOVING_WORD(vertices,(uint32_t)b * 12u); sum_x = MOVING_ADD(sum_x,MOVING_ADD(temporary,base_x));
                    temporary = MOVING_WORD(vertices,(uint32_t)c * 12u); sum_x = MOVING_ADD(sum_x,MOVING_ADD(temporary,base_x));
                    temporary = MOVING_WORD(vertices,(uint32_t)a * 12u + 4u); sum_y = MOVING_SUB(sum_y,temporary);
                    vx = MOVING_WORD(vertices,(uint32_t)a * 12u + 8u); sum_y = MOVING_ADD(sum_y,base_y);
                    temporary = MOVING_WORD(vertices,(uint32_t)b * 12u + 4u); sum_y = MOVING_SUB(sum_y,temporary);
                    vz = MOVING_WORD(vertices,(uint32_t)b * 12u + 8u); sum_y = MOVING_ADD(sum_y,base_y);
                    temporary = MOVING_WORD(vertices,(uint32_t)c * 12u + 4u); sum_y = MOVING_SUB(sum_y,temporary); sum_y = MOVING_ADD(sum_y,base_y);
                    sum_z = MOVING_ADD(sum_z,MOVING_ADD(vx,base_z)); sum_z = MOVING_ADD(sum_z,MOVING_ADD(vz,base_z));
                    temporary = MOVING_WORD(vertices,(uint32_t)c * 12u + 8u);
                    count = MOVING_ADD(count,3); sum_z = MOVING_ADD(sum_z,MOVING_ADD(temporary,base_z));
                }
                polygon += 44;
            } while (--polygons != 0);
        }
        mean_x = sum_x / count; mean_y = MOVING_ADD(sum_y / count,250);
        __asm { fldz }
        __asm { fcomp angle.value }
        mean_z = sum_z / count;
        target_angle.words.high = angle.words.high;
        __asm { fnstsw status }
        target_angle.words.low = angle.words.low;
        if (!(status & 0x4100)) {
            __asm { fld angle.value }
            __asm { fadd g_raceMovingFullTurn }
            __asm { fstp target_angle.value }
        }
        temporary = MOVING_ADD(MOVING_SUB(age,lifetime),40);
        __asm { fild temporary }
        __asm { fst step.value }
        __asm { fmul g_raceMovingPhaseScale }
        __asm { fstp fraction.value }
        MOVING_EASE();
        __asm { fild mean_x }
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x384] }
        __asm { fild mean_y }
        __asm { fxch st(1) }
        __asm { fmulp st(2),st(0) }
        __asm { fxch st(1) }
        __asm { fadd qword ptr [ecx + 0x384] }
        __asm { fstp qword ptr [ecx] }
        racer = MOVING_RACER();
        __asm { mov eax, racer }
        __asm { fsub qword ptr [eax + 0x38c] }
        __asm { fmul step.value }
        __asm { fmul g_raceMovingPhaseScale }
        __asm { fadd qword ptr [eax + 0x38c] }
        __asm { fstp qword ptr [eax + 8] }
        racer = MOVING_RACER();
        MOVING_EASE();
        __asm { fild mean_z }
        __asm { fld target_angle.value }
        __asm { fsub g_raceMovingFullTurn }
        __asm { fxch st(1) }
        __asm { mov edi, racer }
        __asm { fsub qword ptr [edi + 0x394] }
        __asm { fld target_angle.value }
        __asm { fxch st(1) }
        __asm { fmulp st(3),st(0) }
        __asm { fxch st(1) }
        __asm { fstp alternate_angle.value }
        __asm { fld alternate_angle.value }
        __asm { fxch st(2) }
        __asm { fadd qword ptr [edi + 0x394] }
        __asm { fstp qword ptr [edi + 16] }
        racer = MOVING_RACER();
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fxch st(1) }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fxch st(1) }
        __asm { fabs }
        __asm { fxch st(1) }
        __asm { fabs }
        __asm { fcompp }
        __asm { fnstsw status }
        if (status & 0x100) {
            target_angle.words.high = alternate_angle.words.high; target_angle.words.low = alternate_angle.words.low;
        }
        __asm { fld target_angle.value }
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fmul step.value }
        __asm { fmul g_raceMovingPhaseScale }
        __asm { fadd qword ptr [ecx + 0x37c] }
        __asm { fstp qword ptr [ecx + 0xf8] }
        racer = MOVING_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0xf8] }
        __asm { fcomp g_raceMovingPi }
        __asm { fnstsw status }
        if (!(status & 0x4100)) {
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fsub g_raceMovingFullTurn }
            __asm { fstp qword ptr [ecx + 0xf8] }
        }
        racer = MOVING_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0xf8] }
        __asm { fcomp g_raceMovingNegativePi }
        __asm { fnstsw status }
        if (status & 0x100) {
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fadd g_raceMovingFullTurn }
            __asm { fstp qword ptr [ecx + 0xf8] }
        }
    }
    age = MOVING_ADD(age,1);
    if (age >= lifetime) {
        blocked = 0; i = 0;
        if (*(volatile int32_t *)&g_NumRacers > 0) {
            other = (volatile uint8_t *)g_pGameRacerStates;
            do {
                if (i != index) {
                    racer = MOVING_RACER();
                    __asm { mov edi, other }
                    __asm { mov ecx, racer }
                    __asm { fld qword ptr [edi] }
                    __asm { fsub qword ptr [ecx] }
                    __asm { fabs }
                    __asm { fcomp g_raceMovingSeparation }
                    __asm { fnstsw status }
                    if (status & 0x100) {
                        __asm { mov edi, other }
                        __asm { mov ecx, racer }
                        __asm { fld qword ptr [edi + 8] }
                        __asm { fsub qword ptr [ecx + 8] }
                        __asm { fabs }
                        __asm { fcomp g_raceMovingSeparation }
                        __asm { fnstsw status }
                        if (status & 0x100) {
                            __asm { mov edi, other }
                            __asm { mov ecx, racer }
                            __asm { fld qword ptr [edi + 16] }
                            __asm { fsub qword ptr [ecx + 16] }
                            __asm { fabs }
                            __asm { fcomp g_raceMovingSeparation }
                            __asm { fnstsw status }
                            if ((status & 0x100) && MOVING_WORD(other,0x354) == 0 && MOVING_WORD(other,0x358) == 0 && MOVING_WORD(other,0x35c) == 0) blocked = 1;
                        }
                    }
                }
                other += 0x484c; ++i;
            } while (*(volatile int32_t *)&g_NumRacers > i);
        }
        if (!blocked) {
            racer = MOVING_RACER();
            if (MOVING_WORD(racer,0x528) != 0 && MOVING_WORD(racer,0x604) != 1) blocked = 1;
        }
        if (blocked) age = MOVING_SUB(age,1);
        else {
            p->type = 0;
            racer = MOVING_RACER(); MOVING_WORD(racer,0x350) = 1;
            racer = MOVING_RACER(); MOVING_WORD(racer,0x354) = 0;
            racer = MOVING_RACER(); MOVING_WORD(racer,0x534) = 0; MOVING_WORD(racer,0x538) = 0x40590000;
            descriptor = MOVING_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 0u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = MOVING_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = g_pRaceShadowDescriptors552F20;
            descriptor = (volatile LisaObjectDescriptor *)((volatile uint8_t *)descriptor + descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
                descriptor = MOVING_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
                if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            }
        }
    }
    p->pos_y = y; p->pos_x = x; p->pos_z = z; p->vel_y = age;
}
#undef MOVING_EASE
#undef MOVING_ADD_TURN
#undef MOVING_SAVE_ROAD_ANGLE
#undef MOVING_ROAD_ANGLE
#undef MOVING_DESCRIPTOR
#undef MOVING_SUB
#undef MOVING_ADD
#undef MOVING_WORD
#undef MOVING_RACER

#include "race_vehicle_object_update.h"
const volatile double g_raceObjectDegrees = 57.295779513082195; /* VA0047A7D0 */
const volatile double g_raceObjectTenths = 10.0; /* VA0047A7D8 */
const volatile double g_raceObjectRadians = 0.017453292519943334; /* VA0047A7E0 */
const volatile double g_raceObjectArticulatedOffset = 1.5; /* VA0047A7E8 */
const volatile double g_raceObjectAngleScale = 572.957795130822; /* VA0047A7F0 */
const volatile double g_raceObjectWorldLimit = 50000.0; /* VA0047A800 */
const volatile double g_raceObjectGroundLow = -2500.0; /* VA0047A810 */
const volatile double g_raceObjectGroundHigh = 2500.0; /* VA0047A818 */
const volatile double g_raceObjectShadowScale = 1.2; /* VA0047A820 */
const char g_raceObjectNamePlaceError[] = "FEL VID LI_PLACEOBJECT HANDLE CAR NAME\n"; /* VA00499508 */
const char g_raceObjectNameMoveError[] = "FEL VID LI_MOVEOBJECT HANDLE CAR NAME\n"; /* VA00499530 */
const char g_raceObjectShadowError[] = "FEL VID LI_MOVEOBJECT HANDLE SHADOW\n"; /* VA00499558 */
const char g_raceObjectWheelError[] = "FEL VID LI_MOVEOBJECT HANDLE WHEEL\n"; /* VA00499580 */
const char g_raceObjectBodyError[] = "FEL VID LI_MOVEOBJECT HANDLE CAR\n"; /* VA004995A4 */
#define VEHICLE_RACER() ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset))
#define VEHICLE_DESCRIPTOR(base, off) ((volatile LisaObjectDescriptor *)((uint32_t)(base) + (off)))
#define VEHICLE_WORD(p, off) (*(volatile int32_t *)((uint32_t)(p) + (uint32_t)(off)))
#define VEHICLE_LOAD_RACER(off) \
    __asm { mov ecx, racer } \
    __asm { fld qword ptr [ecx + off] }
/* @original sub_0043D540 (IGN_WIN.EXE @ 0x0043D540, original source unknown)
 * @fidelity EXACT
 */
void sub_0043D540(int32_t index)
{
    volatile uint8_t *racer, *player, *model;
    volatile LisaObjectDescriptor *descriptor;
    volatile int32_t *output;
    uint32_t racer_offset, descriptor_offset, player_offset, wheel_offset, vertex_offset;
    int32_t value, x, offset_x, type, wheel, vertex, flag;
    RaceMovingDouble delta, cosine, sine, shadow_x, shadow_z, ground;
    unsigned short status;

    racer_offset = (uint32_t)index * 0x484cu;
    descriptor_offset = (uint32_t)index * 32u;
    racer = VEHICLE_RACER();
    __asm { mov eax, racer }
    __asm { fld qword ptr [eax + 8] }
    __asm { fsub qword ptr [eax + 0x120] }
    __asm { fld qword ptr [eax] }
    __asm { fxch st(1) }
    __asm { fstp delta.value }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->position_x = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(8); value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->position_y = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(16); value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->position_z = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x584); value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->parameter_x = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0xf8);
    __asm { fmul g_raceObjectDegrees }
    __asm { fmul g_raceObjectTenths }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->parameter_y = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x58c); value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset); descriptor->parameter_z = value;
    if (g_raceObjectUpdateSuppression54F930 == 0) {
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
        if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceObjectBodyError);
    }
    racer = g_pGameRacerStates;
    racer += racer_offset;
    VEHICLE_LOAD_RACER(0xb0);
    __asm { fmul g_raceObjectRadians }
    flag = VEHICLE_WORD(racer,0x558);
    __asm { fld st(0) }
    __asm { fcos }
    __asm { fstp cosine.value }
    __asm { fsin }
    if (flag == 0) {
        __asm { fstp sine.value }
        player_offset = (uint32_t)index * 76u;
        player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset);
        for (wheel = 0; wheel < 2; ++wheel) {
            vertex = 0; vertex_offset = 0;
            type = VEHICLE_WORD(player,0);
            while (g_pRaceWheelModelGeometry563DA4[(uint32_t)type * 4u + (uint32_t)wheel].vertex_count > vertex) {
                __asm { fld cosine.value }
                __asm { fld sine.value }
                __asm { fld sine.value }
                type = VEHICLE_WORD(player,0);
                model = (volatile uint8_t *)g_ghostWheelModels552E60[type][wheel];
                offset_x = g_ghostWheelOffsetX5533B0[type][wheel];
                vertex_offset += 12u; ++vertex;
                __asm { mov ecx, model }
                __asm { mov eax, vertex_offset }
                __asm { fild dword ptr [ecx + eax + 4] }
                x = VEHICLE_WORD(model,vertex_offset - 4u);
                __asm { fmul st(3),st(0) }
                __asm { fmul st(1),st(0) }
                __asm { fild x }
                __asm { fmul st(3),st(0) }
                __asm { fmul cosine.value }
                __asm { fxch st(3) }
                __asm { faddp st(4),st(0) }
                __asm { fxch st(1) }
                __asm { fsubp st(2),st(0) }
                __asm { fild offset_x }
                __asm { faddp st(2),st(0) }
                __asm { fxch st(1) }
                value = (int32_t)_ftol();
                output = (volatile int32_t *)((uint32_t)g_raceWheelGeometryScratch + (uint32_t)index * 0x2080u + (uint32_t)wheel * 0x820u + vertex_offset - 4u);
                output[0] = value;
                type = VEHICLE_WORD(player,0);
                offset_x = g_ghostWheelOffsetZ553300[type][wheel];
                __asm { fild offset_x }
                __asm { faddp st(2),st(0) }
                __asm { fxch st(1) }
                value = (int32_t)_ftol();
                __asm { fstp st(0) }
                output[2] = value;
                type = VEHICLE_WORD(player,0);
            }
        }
    } else {
        __asm { fstp sine.value }
        player_offset = (uint32_t)index * 76u;
        player = (volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset);
        for (wheel = 0; wheel < 4; ++wheel) {
            vertex = 0; vertex_offset = 0;
            type = VEHICLE_WORD(player,0);
            while (g_pRaceWheelModelGeometry563DA4[(uint32_t)type * 4u + (uint32_t)wheel].vertex_count > vertex) {
                vertex_offset += 12u;
                type = VEHICLE_WORD(player,0);
                model = (volatile uint8_t *)g_ghostWheelModels552E60[type][wheel];
                __asm { mov ecx, model }
                __asm { mov eax, vertex_offset }
                __asm { fild dword ptr [ecx + eax + 4] }
                __asm { fild dword ptr [ecx + eax] }
                x = VEHICLE_WORD(model,vertex_offset - 4u);
                offset_x = g_ghostWheelOffsetX5533B0[type][wheel];
                __asm { fild x }
                __asm { fild offset_x }
                __asm { faddp st(1),st(0) }
                value = (int32_t)_ftol();
                output = (volatile int32_t *)((uint32_t)g_raceWheelGeometryScratch + (uint32_t)index * 0x2080u + (uint32_t)wheel * 0x820u + vertex_offset - 4u);
                output[0] = value;
                __asm { fxch st(1) }
                value = (int32_t)_ftol(); output[1] = value;
                type = VEHICLE_WORD(player,0);
                offset_x = g_ghostWheelOffsetZ553300[type][wheel];
                __asm { fild offset_x }
                __asm { fmul g_raceObjectArticulatedOffset }
                __asm { faddp st(1),st(0) }
                value = (int32_t)_ftol();
                output[2] = value; ++vertex;
                type = VEHICLE_WORD(player,0);
            }
        }
    }
    wheel_offset = (uint32_t)index * 128u;
    for (wheel = 0; wheel < 4; ++wheel) {
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->position_x = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(8); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->position_y = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(16); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->position_z = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x108);
        __asm { fmul g_raceObjectAngleScale }
        value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->parameter_x = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0xf8);
        __asm { fmul g_raceObjectAngleScale }
        value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->parameter_y = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x110);
        __asm { fmul g_raceObjectAngleScale }
        value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset); descriptor->parameter_z = value;
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset);
        if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceObjectWheelError);
        wheel_offset += 32u;
    }
    if (VEHICLE_WORD((volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset),0) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->position_x = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(8); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->position_y = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(16); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->position_z = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x584); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->parameter_x = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0xf8);
        __asm { fmul g_raceObjectDegrees }
        __asm { fmul g_raceObjectTenths }
        value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->parameter_y = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x58c); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset); descriptor->parameter_z = value;
        if (g_raceObjectUpdateSuppression54F930 == 0) {
            descriptor = VEHICLE_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
            if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceObjectBodyError);
        }
    }
    racer = VEHICLE_RACER();
    __asm { mov esi, racer }
    __asm { fld qword ptr [esi] }
    __asm { fadd delta.value }
    __asm { fld qword ptr [esi + 16] }
    __asm { fadd delta.value }
    __asm { fldz }
    __asm { fxch st(2) }
    __asm { fstp shadow_x.value }
    __asm { fstp shadow_z.value }
    __asm { fcomp shadow_x.value }
    ground.words.high = (uint32_t)VEHICLE_WORD(racer,0x124); ground.words.low = (uint32_t)VEHICLE_WORD(racer,0x120);
    __asm { fnstsw status }
    flag = !(status & 0x4100);
    if (!flag) {
        __asm { fld shadow_x.value }
        __asm { fcomp g_raceObjectWorldLimit }
        __asm { fnstsw status }
        flag = !(status & 0x4100);
    }
    if (flag) { shadow_x.words.low = 0; shadow_x.words.high = 0x40db5800; }
    __asm { fld ground.value }
    __asm { fcomp g_raceObjectGroundLow }
    __asm { fnstsw status }
    flag = status & 0x100;
    if (!flag) {
        __asm { fld ground.value }
        __asm { fcomp g_raceObjectGroundHigh }
        __asm { fnstsw status }
        flag = !(status & 0x4100);
    }
    if (flag) { shadow_x.words.low = 0; shadow_x.words.high = 0; }
    __asm { fldz }
    __asm { fcomp shadow_z.value }
    __asm { fnstsw status }
    flag = !(status & 0x4100);
    if (!flag) {
        __asm { fld shadow_z.value }
        __asm { fcomp g_raceObjectWorldLimit }
        __asm { fnstsw status }
        flag = !(status & 0x4100);
    }
    if (flag) { shadow_z.words.low = 0; shadow_z.words.high = 0x40db5800; }
    output = (volatile int32_t *)((uint32_t)g_raceShadowGeometryScratch + (uint32_t)index * 120u + 8u);
    VEHICLE_LOAD_RACER(0x30c); value = (int32_t)_ftol(); output[0] = value;
    VEHICLE_LOAD_RACER(0x32c);
    __asm { fmul g_raceObjectShadowScale }
    value = (int32_t)_ftol(); output[2] = value;
    VEHICLE_LOAD_RACER(0x314); value = (int32_t)_ftol(); output[3] = value;
    VEHICLE_LOAD_RACER(0x334);
    __asm { fmul g_raceObjectShadowScale }
    value = (int32_t)_ftol(); output[5] = value;
    VEHICLE_LOAD_RACER(0x304); value = (int32_t)_ftol(); output[6] = value;
    VEHICLE_LOAD_RACER(0x324);
    __asm { fmul g_raceObjectShadowScale }
    value = (int32_t)_ftol(); output[8] = value;
    VEHICLE_LOAD_RACER(0x2fc); value = (int32_t)_ftol(); output[9] = value;
    VEHICLE_LOAD_RACER(0x31c);
    __asm { fmul g_raceObjectShadowScale }
    value = (int32_t)_ftol(); output[11] = value;
    __asm { fld shadow_x.value }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->position_x = value;
    __asm { fld ground.value }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->position_y = value;
    __asm { fld shadow_z.value }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->position_z = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x108);
    __asm { fmul g_raceObjectAngleScale }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->parameter_x = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0xf8);
    __asm { fmul g_raceObjectAngleScale }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->parameter_y = value;
    racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0x110);
    __asm { fmul g_raceObjectAngleScale }
    value = (int32_t)_ftol();
    descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset); descriptor->parameter_z = value;
    if (g_raceObjectUpdateSuppression54F930 == 0) {
        descriptor = VEHICLE_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset);
        if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceObjectShadowError);
    }
    if (VEHICLE_WORD((volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset),4) == 2 && index != 0) {
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(0); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->position_x = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(8); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->position_y = value;
        racer = VEHICLE_RACER(); VEHICLE_LOAD_RACER(16); value = (int32_t)_ftol();
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->position_z = value;
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->parameter_x = 0;
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->parameter_y = 0;
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset); descriptor->parameter_z = 0;
        descriptor = VEHICLE_DESCRIPTOR(g_pCarNameHandles553788,descriptor_offset);
        if (descriptor->runtime_state == 1) {
            if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceObjectNameMoveError);
        } else if (Lisa_MoveDynamicObject(descriptor) != 0) Log_Printf(g_raceObjectNamePlaceError);
    }
}
#undef VEHICLE_LOAD_RACER
#undef VEHICLE_WORD
#undef VEHICLE_DESCRIPTOR
#undef VEHICLE_RACER

#include "race_visual_effects_frame.h"
const volatile double g_raceVisualDegrees = 57.295779513082195; /* VA0047A4D8 */
const volatile double g_raceVisualTenths = 10.0; /* VA0047A4E0 */
const volatile double g_raceVisualEase = 0.25; /* VA0047A4E8 */
const volatile double g_raceVisualTurn = 3600.0; /* VA0047A4F0 */
const volatile double g_raceVisualHalfTurn = 1800.0; /* VA0047A4F8 */
const volatile double g_raceVisualNegativeHalfTurn = -1800.0; /* VA0047A500 */
const volatile double g_raceVisualSplashStep = 0.3; /* VA0047A510 */
const volatile double g_raceVisualFinishDelay = 120.0; /* VA0047A518 */
const volatile double g_raceVisualPhaseLimit = 1.57; /* VA0047A520 */
const volatile double g_raceVisualPhaseStep = 0.1; /* VA0047A528 */
/* @original sub_00435350 (IGN_WIN.EXE @ 0x00435350, original source unknown)
 * @fidelity EXACT
 */
/* Complete native schedule; see windows_vehicle_effects_native.md. */
__declspec(naked)
void sub_00435350(void)
{
    /* Borrowed native stack view; no C runtime storage is allocated. */
    #pragma pack(push, 4)
    typedef struct VehicleVisualNativeFrame {
        unsigned int saved_edi, saved_esi, saved_ebx;
        union { double angle; int32_t elapsed; } scratch;
        void *return_address;
    } VehicleVisualNativeFrame;
    #pragma pack(pop)
    enum {
        VV_WORD=sizeof(unsigned int),
        VV_FRAME_BYTES=offsetof(VehicleVisualNativeFrame,return_address),
        VV_LOCAL_BYTES=VV_FRAME_BYTES-3*VV_WORD,
        VV_SCRATCH=offsetof(VehicleVisualNativeFrame,scratch),
        VV_TIMER_BANK_BYTES=sizeof(g_resetHudTimers6192A0)/2
    };
    typedef char VehicleVisualNativeFrameSize[(sizeof(VehicleVisualNativeFrame)==24)?1:-1];
    typedef char VehicleVisualNativeFrameFrame[(VV_WORD==4 && VV_FRAME_BYTES==20 && VV_LOCAL_BYTES==8)?1:-1];
    typedef char VehicleVisualNativeFrameFields[(VV_SCRATCH==12)?1:-1];
    typedef char VehicleVisualNativeFrameViews[(sizeof(double)==8 && sizeof(((VehicleVisualNativeFrame *)0)->scratch)==8 && sizeof(int32_t)==4 && VV_TIMER_BANK_BYTES==40 && sizeof(g_resetHudTimers6192A0)==80 && sizeof(g_resetHudPhase552F68)==8)?1:-1];
    __asm {
        sub esp, VV_LOCAL_BYTES
        mov eax, dword ptr [g_NumRacers]
        push ebx
        push esi
        push edi
        xor esi, esi
        mov dword ptr [g_ActiveVehicleIndex], esi
        cmp eax, esi
        jle vv_after_racers
vv_racer_loop:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, eax
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + eax*4 + 0x108]
        fmul qword ptr [g_raceVisualDegrees]
        mov ebx, dword ptr [ecx + eax*4 + 0x554]
        lea eax, [ecx + eax*4]
        test ebx, ebx
        jne vv_snap_angles
        fadd qword ptr [eax + 0xb8]
        fmul qword ptr [g_raceVisualTenths]
        fsub qword ptr [eax + 0x584]
        fmul qword ptr [g_raceVisualEase]
        fadd qword ptr [eax + 0x584]
        fstp qword ptr [eax + 0x584]
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edi
        shl edi, 8
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + edi*4 + 0x110]
        fmul qword ptr [g_raceVisualDegrees]
        fadd qword ptr [eax + edi*4 + 0xc0]
        fmul qword ptr [g_raceVisualTenths]
        fsub qword ptr [eax + edi*4 + 0x58c]
        fld qword ptr [g_raceVisualTurn]
        lea edi, [eax + edi*4]
        call _CIfmod
        fcom qword ptr [g_raceVisualHalfTurn]
        fstp qword ptr [esp + VV_SCRATCH]
        fnstsw ax
        test ah, 0x41
        jne short vv_check_low
        fld qword ptr [esp + VV_SCRATCH]
vv_wrap_high:
        fsub qword ptr [g_raceVisualTurn]
        fld st(0)
        fcomp qword ptr [g_raceVisualHalfTurn]
        fnstsw ax
        test ah, 0x41
        je short vv_wrap_high
        fstp qword ptr [esp + VV_SCRATCH]
vv_check_low:
        fld qword ptr [esp + VV_SCRATCH]
        fcomp qword ptr [g_raceVisualNegativeHalfTurn]
        fnstsw ax
        test ah, 1
        je short vv_blend_angle
        fld qword ptr [esp + VV_SCRATCH]
vv_wrap_low:
        fadd qword ptr [g_raceVisualTurn]
        fld st(0)
        fcomp qword ptr [g_raceVisualNegativeHalfTurn]
        fnstsw ax
        test ah, 1
        jne short vv_wrap_low
        fstp qword ptr [esp + VV_SCRATCH]
vv_blend_angle:
        fld qword ptr [esp + VV_SCRATCH]
        fmul qword ptr [g_raceVisualEase]
        fadd qword ptr [edi + 0x58c]
        fstp qword ptr [edi + 0x58c]
        jmp short vv_render_vehicle
vv_snap_angles:
        fmul qword ptr [g_raceVisualTenths]
        fstp qword ptr [eax + 0x584]
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, eax
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + eax*4 + 0x110]
        fmul qword ptr [g_raceVisualDegrees]
        fmul qword ptr [g_raceVisualTenths]
        fstp qword ptr [ecx + eax*4 + 0x58c]
        lea eax, [ecx + eax*4]
vv_render_vehicle:
        call sub_00432F20
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        fldz
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fcomp qword ptr [eax + ebx*4 + 0x60c]
        lea ecx, [eax + ebx*4 + 0x60c]
        fnstsw ax
        test ah, 1
        je short vv_next_racer
        fld qword ptr [ecx]
        fcomp qword ptr [g_raceVisualTenths]
        fnstsw ax
        test ah, 1
        je short vv_next_racer
        fld qword ptr [ecx]
        fadd qword ptr [g_raceVisualSplashStep]
        fstp qword ptr [ecx]
vv_next_racer:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, dword ptr [g_NumRacers]
        inc eax
        mov dword ptr [g_ActiveVehicleIndex], eax
        cmp ecx, eax
        jg vv_racer_loop
vv_after_racers:
        call sub_00434840
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short vv_split_finish
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        je short vv_finish_delay
vv_split_finish:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne vv_timers
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne vv_timers
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne vv_timers
vv_finish_delay:
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_raceVisualFinishDelay]
        fnstsw ax
        test ah, 1
        jne vv_timers
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        test eax, eax
        jne vv_timers
        mov eax, dword ptr [g_resetTurbo5DB038]
        add eax, 0xa
        mov dword ptr [g_resetTurbo5DB038], eax
        mov eax, 0x13f
        cmp dword ptr [g_resetTurbo5DB038], eax
        jle vv_timers
        mov dword ptr [g_resetTurbo5DB038], eax
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je short vv_reverse_standings
        mov eax, dword ptr [g_variable553280]
        mov ecx, dword ptr [g_resetRacePosition54F9D0]
        dec eax
        cmp eax, ecx
        jle short vv_best_time
        mov dword ptr [g_resetTurbo5DB038], 0
        lea eax, [ecx + 1]
        mov dword ptr [g_resetRacePosition54F9D0], eax
vv_best_time:
        mov ecx, 0x64
        mov eax, dword ptr [g_ghostBestTime525E44]
        cdq
        idiv ecx
        mov dword ptr [esp + VV_SCRATCH], eax
        fild dword ptr [esp + VV_SCRATCH]
        fcomp qword ptr [g_raceTime553090]
        fnstsw ax
        test ah, 1
        je short vv_timers
        mov eax, dword ptr [g_resetRacePosition54F9D0]
        cmp eax, 2
        jge short vv_timers
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + 0x528]
        test eax, eax
        jne short vv_finished_gate
        mov ecx, dword ptr [g_variable553280]
        test ecx, ecx
        je short vv_advance_position
vv_finished_gate:
        cmp eax, 1
        jne short vv_timers
        mov eax, dword ptr [g_variable553280]
        cmp eax, 1
        jne short vv_timers
vv_advance_position:
        mov eax, dword ptr [g_resetRacePosition54F9D0]
        inc eax
        jmp short vv_publish_position
vv_reverse_standings:
        mov eax, 5
        mov ecx, dword ptr [g_resetRacePosition54F9D0]
        sub eax, ecx
        mov ecx, dword ptr [g_variable553280]
        dec ecx
        cmp eax, ecx
        jge short vv_timers
        mov eax, dword ptr [g_resetRacePosition54F9D0]
        dec eax
vv_publish_position:
        mov dword ptr [g_resetTurbo5DB038], 0
        mov dword ptr [g_resetRacePosition54F9D0], eax
vv_timers:
        mov eax, offset g_resetHudTimers6192A0
vv_timer_loop:
        mov ecx, dword ptr [eax]
        add eax, 4
        inc ecx
        mov dword ptr [eax - 4], ecx
        mov edx, dword ptr [eax + VV_TIMER_BANK_BYTES - VV_WORD]
        inc edx
        cmp eax, offset g_resetHudTimers6192A0 + VV_TIMER_BANK_BYTES
        mov dword ptr [eax + VV_TIMER_BANK_BYTES - VV_WORD], edx
        jb short vv_timer_loop
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 7
        jne short vv_return
        fld qword ptr [g_resetHudPhase552F68]
        fcomp qword ptr [g_raceVisualPhaseLimit]
        fnstsw ax
        test ah, 1
        je short vv_return
        fld qword ptr [g_resetHudPhase552F68]
        fadd qword ptr [g_raceVisualPhaseStep]
        fstp qword ptr [g_resetHudPhase552F68]
vv_return:
        pop edi
        pop esi
        pop ebx
        add esp, VV_LOCAL_BYTES
        ret
    }
}

#include "race_water_emitter.h"
const volatile double g_raceWaterMinimumSpeed = 100.0; /* VA0047A340 */
const volatile double g_raceWaterWheelJitter = 20.0; /* VA0047A348 */
const volatile double g_raceWaterFixedScale = 1024.0; /* VA0047A350 */
const volatile double g_raceWaterVelocityRange = 2.0; /* VA0047A358 */
const volatile double g_raceWaterVelocityBias = 1.0; /* VA0047A360 */
const volatile double g_raceWaterVelocityScale = 0.1; /* VA0047A368 */
const volatile double g_raceWaterSizeRange = -5.0; /* VA0047A370 */
const volatile double g_raceWaterSizeBias = 15.0; /* VA0047A378 */
#define WATER_RACER() ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu))
#define WATER_WORD(off) (*(volatile int32_t *)(racer + (off)))
#define WATER_SAVE_SURFACE(n) \
    racer = WATER_RACER(); \
    ((volatile RaceWaterSurfaceHistory *)(racer + 0x5d8))->recent[n] = ((volatile RaceWaterSurfaceHistory *)(racer + 0x5d8))->current[n]
/* Native even/odd wheel expressions have distinct live duplicate operands. */
#define WATER_WHEEL_EVEN(surface, xoff, zoff, xop) \
    if (WATER_WORD(surface) == 0x5a) { \
        __asm { mov ecx,racer } \
        __asm { fld qword ptr [ecx + 0xf8] } \
        __asm { fcos } \
        __asm { fild jitter } \
        __asm { fld qword ptr [ecx + 0xf8] } \
        __asm { fsin } \
        __asm { fxch st(1) } \
        __asm { xop qword ptr [ecx + xoff] } \
        __asm { fld st(2) } \
        __asm { fmul st(0),st(1) } \
        __asm { fxch st(3) } \
        __asm { fmul qword ptr [ecx + zoff] } \
        __asm { fld qword ptr [ecx + zoff] } \
        __asm { fmul st(0),st(3) } \
        __asm { fsubp st(4),st(0) } \
        __asm { fxch st(3) } \
        __asm { fadd qword ptr [ecx] } \
        __asm { fstp position_x.value } \
        __asm { fld st(1) } \
        __asm { fmulp st(1),st(0) } \
        __asm { fxch st(1) } \
        __asm { fstp st(0) } \
        __asm { faddp st(1),st(0) } \
        __asm { fadd qword ptr [ecx + 0x10] } \
        __asm { fstp position_z.value } \
    }
#define WATER_WHEEL_ODD(surface, xoff, zoff, xop) \
    if (WATER_WORD(surface) == 0x5a) { \
        __asm { mov ecx,racer } \
        __asm { fld qword ptr [ecx + 0xf8] } \
        __asm { fcos } \
        __asm { fild jitter } \
        __asm { fld qword ptr [ecx + 0xf8] } \
        __asm { fsin } \
        __asm { fxch st(1) } \
        __asm { xop qword ptr [ecx + xoff] } \
        __asm { fld st(0) } \
        __asm { fmul st(0),st(3) } \
        __asm { fxch st(3) } \
        __asm { fmul qword ptr [ecx + zoff] } \
        __asm { fld qword ptr [ecx + zoff] } \
        __asm { fmul st(0),st(3) } \
        __asm { fld st(2) } \
        __asm { fxch st(1) } \
        __asm { fsubp st(5),st(0) } \
        __asm { fxch st(4) } \
        __asm { fadd qword ptr [ecx] } \
        __asm { fxch st(2) } \
        __asm { fstp st(0) } \
        __asm { fxch st(1) } \
        __asm { fstp position_x.value } \
        __asm { fxch st(2) } \
        __asm { fmulp st(1),st(0) } \
        __asm { faddp st(1),st(0) } \
        __asm { fadd qword ptr [ecx + 0x10] } \
        __asm { fstp position_z.value } \
    }
/* @original sub_00432F20 (IGN_WIN.EXE @ 0x00432F20, original source unknown)
 * @fidelity EXACT
 */
void sub_00432F20(void)
{
    volatile uint8_t *racer;
    volatile uint32_t *output = (volatile uint32_t *)&g_raceParticleScratch;
    RaceMovingDouble position_x, position_z, noise_x;
    int32_t jitter, position_fixed_x, position_fixed_z, emissions, value;
    unsigned short status;
    position_x.words.low = 0; position_x.words.high = 0;
    position_z.words.low = 0; position_z.words.high = 0;
    racer = WATER_RACER();
    if (WATER_WORD(0x5d8) == 0x5a || WATER_WORD(0x5dc) == 0x5a ||
        WATER_WORD(0x5e0) == 0x5a || WATER_WORD(0x5e4) == 0x5a) {
        __asm { mov ecx,racer }
        __asm { fld qword ptr [ecx + 0x118] }
        __asm { fcomp g_raceWaterMinimumSpeed }
        __asm { fnstsw status }
        if (!(status & 0x4100) && WATER_WORD(0x270) == 0) {
            WATER_WORD(0x33c) = 6;
            WATER_SAVE_SURFACE(0); WATER_SAVE_SURFACE(1);
            WATER_SAVE_SURFACE(2); WATER_SAVE_SURFACE(3);
        }
    }
    racer = WATER_RACER();
    if (WATER_WORD(0x33c) > 0) {
        __asm { call Random_GetUnitFloat }
        __asm { fmul g_raceWaterWheelJitter }
        jitter = (int32_t)_ftol();
        racer = WATER_RACER();
        WATER_WHEEL_EVEN(0x5e8,0x2fc,0x31c,fadd);
        WATER_WHEEL_ODD(0x5ec,0x304,0x324,fadd);
        WATER_WHEEL_EVEN(0x5f0,0x30c,0x32c,fsubr);
        WATER_WHEEL_ODD(0x5f4,0x314,0x334,fsubr);
        emissions = (*(volatile uint32_t *)((uint32_t)g_pGamePlayers + (uint32_t)g_ActiveVehicleIndex * 76u + 4u) < 1u) ? 2 : 1;
        __asm { fld position_x.value }
        __asm { fmul g_raceWaterFixedScale }
        position_fixed_x = (int32_t)_ftol();
        __asm { fld position_z.value }
        __asm { fmul g_raceWaterFixedScale }
        position_fixed_z = (int32_t)_ftol();
        do {
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceWaterVelocityRange }
            __asm { fsub g_raceWaterVelocityBias }
            __asm { fstp noise_x.value }
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceWaterVelocityRange }
            __asm { fsub g_raceWaterVelocityBias }
            racer = WATER_RACER();
            __asm { mov ecx,racer }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fcos }
            __asm { fmul qword ptr [ecx + 0x118] }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fsin }
            __asm { fmul qword ptr [ecx + 0x118] }
            __asm { fxch st(1) }
            __asm { fmul g_raceWaterVelocityScale }
            __asm { fxch st(1) }
            __asm { fmul g_raceWaterVelocityScale }
            __asm { fxch st(1) }
            __asm { fadd noise_x.value }
            __asm { fxch st(1) }
            __asm { fadd st(0),st(2) }
            output[0] = 2; output[1] = (uint32_t)position_fixed_x;
            __asm { mov ecx,racer }
            __asm { fld qword ptr [ecx + 8] }
            __asm { fmul g_raceWaterFixedScale }
            value = (int32_t)_ftol();
            __asm { fxch st(1) }
            __asm { fmul g_raceWaterFixedScale }
            output[2] = (uint32_t)value; output[3] = (uint32_t)position_fixed_z;
            value = (int32_t)_ftol();
            __asm { fmul g_raceWaterFixedScale }
            output[5] = 0x4cc; output[4] = (uint32_t)value;
            value = (int32_t)_ftol();
            __asm { fstp st(0) }
            output[7] = 0x3e1; output[8] = (uint32_t)-153; output[6] = (uint32_t)value;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceWaterSizeRange }
            __asm { fadd g_raceWaterSizeBias }
            __asm { fmul g_raceWaterFixedScale }
            value = (int32_t)_ftol();
            output[9] = (uint32_t)value; output[10] = (uint32_t)-614;
            output[11] = 1; output[12] = 0; output[13] = 15;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
            --emissions;
        } while (emissions != 0);
    }
    racer = WATER_RACER();
    value = WATER_WORD(0x33c);
    if (value > 0) WATER_WORD(0x33c) = value - 1;
}
#undef WATER_WHEEL_ODD
#undef WATER_WHEEL_EVEN
#undef WATER_SAVE_SURFACE
#undef WATER_WORD
#undef WATER_RACER

#include "race_weather_geometry.h"
const volatile double g_raceWeatherFinishDelay = 120.0; /* VA0047A448 */
const volatile double g_raceWeatherLimit = 100.0; /* VA0047A458 */
const volatile double g_raceWeatherFadeScale = 0.02; /* VA0047A460 */
const volatile double g_raceWeatherFadeHalf = 0.5; /* VA0047A468 */
const volatile double g_raceWeatherHorizontalRange = 1000.0; /* VA0047A470 */
const volatile double g_raceWeatherVerticalRange = 800.0; /* VA0047A478 */
const volatile double g_raceWeatherPhaseStep = 0.11781; /* VA0047A480 */
const volatile double g_raceWeatherPhaseTurn = 6.2831853071796; /* VA0047A488 */
const volatile double g_raceWeatherSwayRange = 20.0; /* VA0047A490 */
const volatile double g_raceWeatherVelocityScale = 0.3333333333333333; /* VA0047A498 */
const volatile double g_raceWeatherVelocityBias = 3.0; /* VA0047A4A0 */
const volatile double g_raceWeatherCellHeight = 200.0; /* VA0047A4A8 */
const volatile double g_raceWeatherCellScale = 0.001; /* VA0047A4B0 */
const volatile double g_raceWeatherVolumeScale = 0.01; /* VA0047A4B8 */
const volatile double g_raceWeatherVolumeFixed = 65536.0; /* VA0047A4C0 */
const volatile double g_raceWeatherRoadRange = 4.0; /* VA0047A4C8 */
const volatile double g_raceWeatherFixedScale = 1024.0; /* VA0047A4D0 */
#define WEATHER_RACER(offset) ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + (offset)))
#define WEATHER_DESCRIPTOR(offset) ((volatile LisaObjectDescriptor *)((uint32_t)g_weatherDescriptors553030 + (offset)))
#define WEATHER_WORD(base,offset) (*(volatile uint32_t *)((uint32_t)(base) + (offset)))
#define WEATHER_REBUILD_POLYGONS(pairs,extra) { \
    uint32_t weather_pair = (pairs) + (extra); \
    uint32_t weather_total = (pairs) * 2u + (extra) * 2u; \
    uint32_t weather_line = 0, weather_vertex = 0; \
    volatile uint32_t *weather_rain = mesh + weather_pair * 12u + 2u; \
    volatile uint32_t *weather_snow = mesh + weather_pair * 6u + 2u; \
    if ((int32_t)weather_total > 0) do { \
        if (g_WeatherType == 1) { \
            weather_rain[0] = 13; weather_rain[1] = weather_vertex; \
            weather_rain[2] = weather_vertex + 1u; weather_rain[3] = 0x7700; \
            weather_rain[4] = 0x7b00; weather_rain[5] = (uint32_t)g_raceTrackShading527F74; \
        } else if (g_WeatherType == 2) { \
            weather_snow[0] = 7; weather_snow[1] = weather_line; weather_snow[2] = 0; \
            weather_snow[3] = 0x7500; weather_snow[4] = 0x1f00; weather_snow[5] = 0x9400; \
            weather_snow[6] = 0; weather_snow[7] = (uint32_t)g_raceProjectionWidth552D80 * 100u; \
            weather_snow[8] = (uint32_t)g_raceProjectionHeight552F5C * 100u; \
        } \
        weather_snow += 9; weather_rain += 6; weather_vertex += 2u; ++weather_line; \
    } while ((int32_t)weather_line < (int32_t)weather_total); \
}
#define WEATHER_FADE(pairs) { \
    converted = (int32_t)(pairs); \
    __asm { fild converted } \
    __asm { fmul g_raceWeatherFadeScale } \
    __asm { fmul g_raceWeatherFadeHalf } \
    __asm { fstp factor } \
    Gfx_SetPaletteNative(Race_FadePalette(g_pTrackCOL + 8,34,34,49,factor,NULL)); \
}
/* @original sub_00434840 (IGN_WIN.EXE @ 0x00434840, original source unknown)
 * @fidelity EXACT
 * Preserve the native lightning path's overwrite of the viewport loop index.
 */
void sub_00434840(void)
{
    volatile uint32_t *mesh, *vertices, *vertical;
    volatile uint8_t *racer;
    volatile LisaObjectDescriptor *descriptor;
    volatile SoundVoice *voice;
    volatile double *phase;
    uint32_t pairs, viewport, vehicle_offset, descriptor_offset;
    uint32_t x, y, z, dx, dz, row, col, road, sign, px, pz;
    int32_t vehicle, converted, finish, gate, type;
    unsigned short status;
    double factor;
    float sound_x, sound_z;

    finish = *(volatile int32_t *)(g_pGameRacerStates + 0x528);
    if (finish == 1) {
        __asm { fld g_RaceTimer }
        __asm { fcomp g_raceWeatherFinishDelay }
        __asm { fnstsw status }
        if (!(status & 0x100) && ((type = g_WeatherType) == 1 || type == 2)) {
            if ((int32_t)WEATHER_WORD(g_pRainMesh_P2,4) > 0 ||
                (int32_t)WEATHER_WORD(g_weatherMesh563C30,4) > 0) {
                gate = 0;
                if (g_IsSplitScreen == 0 && finish == 1) {
                    __asm { fld g_RaceTimer }
                    __asm { fcomp g_raceWeatherFinishDelay }
                    __asm { fnstsw status }
                    if (!(status & 0x100)) gate = 1;
                }
                if (!gate && g_IsSplitScreen == 1 && finish == 1 &&
                    *(volatile int32_t *)(g_pGameRacerStates + 0x4d74) == 1) {
                    __asm { fld g_RaceTimer }
                    __asm { fcomp g_raceWeatherFinishDelay }
                    __asm { fnstsw status }
                    if (!(status & 0x100)) gate = 1;
                }
                if (gate) {
                    Gfx_SetPaletteNative(g_pTrackCOL + 8);
                    WEATHER_WORD(g_pRainMesh_P2,4) = 0;
                    WEATHER_WORD(g_weatherMesh563C30,4) = 0;
                }
            }
            goto weather_voice_ramp;
        }
    }
    type = g_WeatherType;
    if (type == 1 || type == 2) {
        viewport = 0;
        if (g_WeatherViewportCount > 0) do {
            if (viewport == 0) { vehicle = g_leaderVehicle4949A4; mesh = (volatile uint32_t *)g_pRainMesh_P2; }
            else { vehicle = 1; mesh = (volatile uint32_t *)g_weatherMesh563C30; }
            converted = (int32_t)(g_weatherTick563CF4 + 2u);
            __asm { fild converted }
            __asm { fcomp g_raceOrderingElapsedTime5285D8 }
            __asm { fnstsw status }
            if (status & 0x100) {
                gate = 0;
                if (g_WeatherActive[viewport] == 1) {
                    __asm { fldz }
                    __asm { fcomp g_RaceTimer }
                    __asm { fnstsw status }
                    if (!(status & 0x4100)) {
                        converted = (int32_t)mesh[1];
                        __asm { fild converted }
                        __asm { fcomp g_raceWeatherLimit }
                        __asm { fnstsw status }
                        if (status & 0x100) gate = 1;
                    }
                }
                if (gate) {
                    pairs = (uint32_t)(converted / 2);
                    if (g_WeatherViewportCount == 1 && g_WeatherType == 1) { WEATHER_FADE(pairs) }
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherHorizontalRange }
                    x = (uint32_t)_ftol();
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherVerticalRange }
                    y = (uint32_t)_ftol();
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherHorizontalRange }
                    z = (uint32_t)_ftol();
                    if (g_WeatherType == 1) {
                        mesh[0] += 4u; mesh[1] += 2u; vertices = mesh + pairs * 12u + 2u;
                        vertices[0] = x; vertices[1] = 0u-y; vertices[2] = z;
                        vertices[3] = x+4u; vertices[4] = 60u-y; vertices[5] = z;
                        vertices[6] = x; vertices[7] = 0xfffffce0u-y; vertices[8] = z;
                        vertices[9] = x+4u; vertices[10] = 0xfffffd1cu-y; vertices[11] = z;
                    } else if (g_WeatherType == 2) {
                        mesh[0] += 2u; mesh[1] += 2u; vertices = mesh + pairs * 6u + 2u;
                        vertices[0] = x; vertices[1] = 0u-y; vertices[2] = z;
                        vertices[3] = x; vertices[4] = 0xfffffce0u-y; vertices[5] = z;
                    }
                    WEATHER_REBUILD_POLYGONS(pairs,1u)
                }
                gate = g_WeatherActive[viewport] == 0;
                if (!gate) {
                    __asm { fldz }
                    __asm { fcomp g_RaceTimer }
                    __asm { fnstsw status }
                    if (status & 0x4100) gate = 1;
                }
                if (gate && (int32_t)mesh[1] > 0) {
                    if (g_WeatherType == 1) { mesh[0] -= 4u; mesh[1] -= 2u; }
                    else if (g_WeatherType == 2) { mesh[0] -= 2u; mesh[1] -= 2u; }
                    pairs = (uint32_t)((int32_t)mesh[1] / 2);
                    if (g_WeatherViewportCount == 1 && g_WeatherType == 1) { WEATHER_FADE(pairs) }
                    WEATHER_REBUILD_POLYGONS(pairs,0u)
                }
            }
            if (g_WeatherType == 1 && (int32_t)mesh[0] > 0) {
                g_weatherWords563D28[viewport] += 5u; g_weatherWords563D38[viewport] -= 25u;
                __asm { call Random_GetUnitFloat }
                __asm { fmul g_raceWeatherLimit }
                converted = (int32_t)_ftol();
                if (converted == 0) {
                    __asm { fldz }
                    __asm { fcomp g_RaceTimer }
                    __asm { fnstsw status }
                    if (!(status & 0x4100)) {
                        racer = WEATHER_RACER((uint32_t)vehicle * 0x484cu);
                        __asm { mov ecx,racer }
                        __asm { fld qword ptr [ecx + 0x50] }
                        converted = (int32_t)_ftol();
                        __asm { mov ecx,racer }
                        __asm { fld qword ptr [ecx + 0x48] }
                        __asm { fild converted }
                        __asm { fstp sound_z }
                        converted = (int32_t)_ftol();
                        __asm { fild converted }
                        __asm { fstp sound_x }
                        Race_PlaySpatialSound(1,0,1,0,0x10000,0,0,sound_x,sound_z);
                    }
                }
            } else if (g_WeatherType == 2 && (int32_t)mesh[0] > 0) {
                phase = (volatile double *)((uint32_t)g_weatherWords525E30 + viewport * 8u);
                __asm { mov ecx,phase }
                __asm { fld qword ptr [ecx] }
                __asm { fadd g_raceWeatherPhaseStep }
                __asm { fstp qword ptr [ecx] }
                __asm { fld qword ptr [ecx] }
                __asm { fcomp g_raceWeatherPhaseTurn }
                __asm { fnstsw status }
                if (!(status & 0x4100)) {
                    __asm { mov ecx,phase }
                    __asm { fld qword ptr [ecx] }
                    __asm { fsub g_raceWeatherPhaseTurn }
                    __asm { fstp qword ptr [ecx] }
                }
                __asm { mov ecx,phase }
                __asm { fld qword ptr [ecx] }
                __asm { fsin }
                __asm { fmul g_raceWeatherSwayRange }
                converted = (int32_t)_ftol();
                g_weatherWords563D28[viewport] = (uint32_t)converted; g_weatherWords563D38[viewport] -= 5u;
                racer = WEATHER_RACER((uint32_t)vehicle * 0x484cu);
                __asm {
                    mov ecx,racer
                    fld qword ptr [ecx + 0x118]
                    fmul g_raceWeatherVelocityScale
                    fld qword ptr [ecx + 0x100]
                    fcos
                    fxch st(1)
                    fadd g_raceWeatherVelocityBias
                    fmul st(1),st(0)
                    fxch st(1)
                    fchs
                }
                dx = (uint32_t)_ftol();
                __asm { mov ecx,racer }
                __asm { fld qword ptr [ecx + 0x100] }
                __asm { fsin }
                __asm { fmulp st(1),st(0) }
                __asm { fchs }
                dz = (uint32_t)_ftol();
                converted = (int32_t)mesh[1] / 2;
                if (converted > 0) {
                    vertices = mesh + 2;
                    do {
                        x = vertices[0] + dx; z = vertices[2] + dz;
                        vertices[3] = x; vertices[5] = z; vertices[9] = x; vertices[11] = z;
                        vertices += 6;
                    } while (--converted != 0);
                }
            }
            vertical = &g_weatherWords563D38[viewport];
            if ((int32_t)*vertical < -800) { g_weatherWords563D28[viewport] = 0; *vertical += 800u; }
            vehicle_offset = (uint32_t)vehicle * 0x484cu;
            descriptor_offset = viewport * 0x120u;
            row = 0;
            do {
                col = 0;
                do {
                    racer = WEATHER_RACER(vehicle_offset);
                    __asm { mov ecx,racer }
                    __asm { fld qword ptr [ecx + 8] }
                    __asm { fsub g_raceWeatherCellHeight }
                    y = (uint32_t)_ftol();
                    __asm { mov ecx,racer }
                    __asm { fld qword ptr [ecx + 16] }
                    __asm { fmul g_raceWeatherCellScale }
                    z = row + (uint32_t)_ftol();
                    __asm { mov ecx,racer }
                    __asm { fld qword ptr [ecx] }
                    __asm { fmul g_raceWeatherCellScale }
                    x = (uint32_t)_ftol() + col;
                    x = g_weatherWords563D28[viewport] + (x*5u-5u)*200u;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->position_x = x;
                    y += *vertical;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->position_y = y;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->position_z = (z*5u-5u)*200u;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->parameter_x = 0;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->parameter_y = 0;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset); descriptor->parameter_z = 0;
                    descriptor = WEATHER_DESCRIPTOR(descriptor_offset);
                    if (Lisa_UpdateObjectSpatialGrid(descriptor) != 0) Log_Printf(g_raceParticleErrors.weather);
                    descriptor_offset += 32u; ++col;
                } while (col < 3u);
                ++row;
            } while (row < 3u);
            voice = Audio_ResolveVoiceHandle(g_weatherVoices525E50[viewport]);
            if (voice != NULL) {
                converted = (int32_t)mesh[0];
                __asm { fild converted }
                __asm { fmul g_raceWeatherVolumeScale }
                __asm { fmul g_raceWeatherVolumeFixed }
                voice->volume = (int32_t)_ftol();
            }
            if (g_WeatherType == 1 && g_WeatherActive[viewport] == 1 && g_raceSetting553084 == 1) {
                __asm { call Random_GetUnitFloat }
                __asm { fmul g_raceWeatherCellHeight }
                converted = (int32_t)_ftol();
                if (converted == 0) {
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherRoadRange }
                    viewport = (uint32_t)_ftol(); /* Original loop-index overwrite. */
                    road = WEATHER_WORD(WEATHER_RACER(vehicle_offset),0x364);
                    sign = (uint32_t)((int32_t)road >> 31);
                    road = (road ^ sign) - sign + viewport;
                    if ((int32_t)road >= g_TrackSplineCount) road = viewport;
                    road = WEATHER_WORD(g_pTrackRoadSequence,road * 24u);
                    racer = (volatile uint8_t *)((uint32_t)g_pActivePLC + road * 20u);
                    px = WEATHER_WORD(racer,12) + 0x6400u;
                    y = 0u-WEATHER_WORD(racer,16);
                    pz = WEATHER_WORD(racer,20) + 0x6400u;
                    g_raceParticleScratch.type = 6;
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherCellHeight }
                    converted = (int32_t)px;
                    __asm { fild converted }
                    __asm { faddp st(1),st(0) }
                    __asm { fsub g_raceWeatherLimit }
                    __asm { fmul g_raceWeatherFixedScale }
                    g_raceParticleScratch.pos_x = (int32_t)_ftol();
                    g_raceParticleScratch.pos_y = (int32_t)(y << 10);
                    __asm { call Random_GetUnitFloat }
                    __asm { fmul g_raceWeatherCellHeight }
                    converted = (int32_t)pz;
                    __asm { fild converted }
                    __asm { faddp st(1),st(0) }
                    __asm { fsub g_raceWeatherLimit }
                    __asm { fmul g_raceWeatherFixedScale }
                    g_raceParticleScratch.pos_z = (int32_t)_ftol();
                    g_raceParticleScratch.vel_z = 6; g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_x = vehicle;
                    sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
                    racer = WEATHER_RACER(vehicle_offset);
                    __asm { mov ecx,racer }
                    __asm { fld qword ptr [ecx + 0x50] }
                    converted = (int32_t)_ftol();
                    __asm { mov ecx,racer }
                    __asm { fld qword ptr [ecx + 0x48] }
                    __asm { fild converted }
                    __asm { fstp sound_z }
                    converted = (int32_t)_ftol();
                    __asm { fild converted }
                    __asm { fstp sound_x }
                    Race_PlaySpatialSound(1,0,2,0,0x10000,0,0,sound_x,sound_z);
                }
            }
            ++viewport;
        } while ((int32_t)viewport < g_WeatherViewportCount);
        converted = (int32_t)(g_weatherTick563CF4 + 2u);
        __asm { fild converted }
        __asm { fcomp g_raceOrderingElapsedTime5285D8 }
        __asm { fnstsw status }
        if (status & 0x100) {
            __asm { fld g_raceOrderingElapsedTime5285D8 }
            g_weatherTick563CF4 = (uint32_t)_ftol();
        }
    }
weather_voice_ramp:
    type = g_WeatherType;
    if (type == 1 || type == 3) {
        viewport = 0;
        if (g_WeatherViewportCount > 0) do {
            voice = Audio_ResolveVoiceHandle(g_weatherVoices525E50[viewport]);
            if (voice != NULL) {
                converted = g_WeatherActive[viewport];
                if (converted == 1) {
                    converted = voice->volume;
                    if (converted < 30000) voice->volume = (int32_t)((uint32_t)converted + 2500u);
                } else if (converted == 0) {
                    converted = voice->volume;
                    if (converted > 0) {
                        converted = (int32_t)((uint32_t)converted - 2500u);
                        voice->volume = converted;
                        if (converted < 0) voice->volume = 0;
                    }
                }
            }
            ++viewport;
        } while ((int32_t)viewport < g_WeatherViewportCount);
    }
}
#undef WEATHER_FADE
#undef WEATHER_REBUILD_POLYGONS
#undef WEATHER_WORD
#undef WEATHER_DESCRIPTOR
#undef WEATHER_RACER

#include "race_particle_gateway.h"
extern volatile float g_racePathTimer563D64; /* VA00563D64, observed DWORD. */
extern volatile int32_t g_raceCheckpointCount54F954; /* VA0054F954. */
extern volatile int32_t g_raceDopplerCount563CF0; /* VA00563CF0. */
extern volatile int32_t g_raceEnvironmentalCount563D78; /* VA00563D78. */
extern volatile int32_t g_raceWeatherParticleCount552F78; /* VA00552F78. */
/* Consumed seven-track interval view, no unchecked-index guard added. */
/* The canonical seven-element view is defined beside its original mesh prefix. */
const volatile float g_racePathTimerStep = 1.0f; /* VA0047A430. */
/* @original sub_00434190 (IGN_WIN.EXE @ 0x00434190, original source unknown)
 * @fidelity EXACT
 */
void sub_00434190(void)
{
    SceneryParticle *particle;
    volatile uint8_t *racer;
    uint32_t offset, slot;
    int32_t type;
    int32_t period_value;
    float next_timer;
    float interval;
    particle = g_SceneryParticles;
    slot = 0;
    do {
        type = ((volatile SceneryParticle *)particle)->type;
        if (type != 0) {
            switch (type) {
            case 1: sub_0042E2E0(particle,(int32_t)slot); break;
            case 2: sub_0042E860(particle,(int32_t)slot); break;
            case 3: sub_0042ED60(particle,(int32_t)slot); break;
            case 4: sub_0042E5A0(particle,(int32_t)slot); break;
            case 5: sub_0042FC80(particle,(int32_t)slot); break;
            case 6: sub_00430300(particle,(int32_t)slot); break;
            case 7: sub_004307B0(particle,(int32_t)slot); break;
            case 8: sub_0042EA60(particle,(int32_t)slot); break;
            case 9: sub_00431D00(particle,(int32_t)slot); break;
            case 10: sub_00432040(particle,(int32_t)slot); break;
            case 11: sub_00432BB0(particle,(int32_t)slot); break;
            }
        }
        ++particle; ++slot;
    } while ((uint32_t)particle < (uint32_t)&g_SceneryParticles[200]);
    next_timer = g_racePathTimer563D64;
    next_timer += g_racePathTimerStep;
    period_value = g_racePathIntervals498480[g_CurrentTrackIndex];
    g_racePathTimer563D64 = (float)next_timer;
    if (!(period_value > g_racePathTimer563D64)) {
        Menu_UpdateItemGroups();
        period_value = g_racePathIntervals498480[g_CurrentTrackIndex];
        interval = (float)period_value;
        if (!(period_value > g_racePathTimer563D64)) do {
            next_timer = g_racePathTimer563D64 - interval;
            g_racePathTimer563D64 = (float)next_timer;
        } while (next_timer >= interval);
    }
    if (g_raceCheckpointCount54F954 > 0) sub_00429A40();
    if (g_raceDopplerCount563CF0 > 0) sub_0042AA00();
    if (g_raceEnvironmentalCount563D78 > 0) sub_0042ACB0();
    if (g_raceWeatherParticleCount552F78 > 0) sub_0042B5D0();
    if (g_gameMode527F6C == 3) {
        slot = 0;
        if (g_NumRacers > 0) {
            offset = 0;
            do {
                racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + offset);
                if (*(volatile uint32_t *)(racer + 0x39c) == g_resetEliminationCount527F24) {
                    if (0.0 > g_RaceTimer_P2 &&
                        *(volatile int32_t *)(racer + 0x354) == 0 &&
                        *(volatile int32_t *)(racer + 0x358) == 0 &&
                        *(volatile int32_t *)(racer + 0x35c) == 0 &&
                        *(volatile int32_t *)(racer + 0x528) == 0) sub_00444890((int32_t)slot);
                }
                offset += 0x484cu; ++slot;
            } while (g_NumRacers > (int32_t)slot);
        }
    }
    Race_UpdateNotifications();
}

#include "race_doppler_update.h"
extern volatile RaceDopplerSource * volatile g_raceDopplerSources553078; /* VA00553078; pointer only, no list capacity inferred. */
/* Observed readonly view at VA00479F30, including cells without direct reads. */
typedef struct RaceDopplerNumericView {
    double finish_delay, radius, scale, unit;
    uint8_t opaque_zero20[8];
    double gain, fixed;
} RaceDopplerNumericView;
typedef char RaceDopplerNumeric56[(sizeof(RaceDopplerNumericView)==56 && sizeof(double)==8)?1:-1];
typedef char RaceDopplerNumericFields[(offsetof(RaceDopplerNumericView,radius)==8 && offsetof(RaceDopplerNumericView,scale)==16 && offsetof(RaceDopplerNumericView,unit)==24 && offsetof(RaceDopplerNumericView,opaque_zero20)==32 && offsetof(RaceDopplerNumericView,gain)==40 && offsetof(RaceDopplerNumericView,fixed)==48)?1:-1];
const volatile RaceDopplerNumericView g_raceDopplerNumbers = {
    120.0, 1500.0, 0.0006666666666666666, 1.0, {0}, 0.75, 65536.0
};
#define g_raceDopplerFinishDelay g_raceDopplerNumbers.finish_delay
#define g_raceDopplerRadius g_raceDopplerNumbers.radius
#define g_raceDopplerScale g_raceDopplerNumbers.scale
#define g_raceDopplerGain g_raceDopplerNumbers.gain
#define g_raceDopplerFixed g_raceDopplerNumbers.fixed
/* @original sub_0042AA00 (IGN_WIN.EXE @ 0x0042AA00, original source unknown)
 * @fidelity EXACT
 * Native writes volume only; preserve wrapping distance squares and the
 * second un-clamped split-screen factor, including unordered replacement.
 */
/* Complete native schedule; see windows_race_native_effects.md. */
__declspec(naked)
void sub_0042AA00(void)
{
    /* Borrowed native save/local/caller view; no C storage is allocated. */
#pragma pack(push,4)
    typedef struct DopplerNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        union { double value; uint32_t words[2]; } work, factor;
        SoundVoice *voice;
        int32_t slot;
        void *return_address;
    } DopplerNativeFrame;
#pragma pack(pop)
    enum {
        DP_WORD=sizeof(unsigned int),
        DP_FRAME_BYTES=offsetof(DopplerNativeFrame,return_address),
        DP_LOCAL_BYTES=DP_FRAME_BYTES-4*DP_WORD,
        DP_WORK=offsetof(DopplerNativeFrame,work),
        DP_WORK_HIGH=offsetof(DopplerNativeFrame,work)+sizeof(uint32_t),
        DP_FACTOR=offsetof(DopplerNativeFrame,factor),
        DP_FACTOR_HIGH=offsetof(DopplerNativeFrame,factor)+sizeof(uint32_t),
        DP_VOICE=offsetof(DopplerNativeFrame,voice),
        DP_SLOT=offsetof(DopplerNativeFrame,slot),
        DP_CAMERA_Z=2*sizeof(float),
        DP_CAMERA_RECORD_BYTES=5*sizeof(float)
    };
    typedef char DopplerNativeFrameSize[(sizeof(DopplerNativeFrame)==44)?1:-1];
    typedef char DopplerNativeFrameFrame[(DP_WORD==4 && DP_FRAME_BYTES==40 && DP_LOCAL_BYTES==24)?1:-1];
    typedef char DopplerNativeFrameFields[(DP_WORK==16 && DP_WORK_HIGH==20 && DP_FACTOR==24 && DP_FACTOR_HIGH==28 && DP_VOICE==32 && DP_SLOT==36)?1:-1];
    typedef char DopplerNativeFrameCamera[(DP_CAMERA_Z==8 && DP_CAMERA_RECORD_BYTES==20 && sizeof(g_TrackFlybyCameras)==420)?1:-1];
    __asm {
        sub esp, DP_LOCAL_BYTES
        mov eax, dword ptr [g_raceDopplerCount563CF0]
        test eax, eax
        mov dword ptr [esp + DP_SLOT - 4*DP_WORD], 0
        push ebx
        push esi
        push edi
        push ebp
        jle doppler_done
        xor esi, esi
doppler_source_loop:
        mov eax, dword ptr [g_raceDopplerSources553078]
        mov ecx, dword ptr [eax + esi + 4]
        push ecx
        call Audio_ResolveVoiceHandle
        mov dword ptr [esp + DP_VOICE + DP_WORD], eax
        add esp, 4
        mov ecx, dword ptr [g_raceSetting553084]
        test ecx, ecx
        jne short doppler_listener_state
        mov eax, dword ptr [g_raceDopplerSources553078]
        mov ecx, dword ptr [g_raceTrackPositions553064]
        mov edx, dword ptr [eax + esi]
        cmp dword ptr [ecx + edx*4], -1
        jne doppler_advance_source
doppler_listener_state:
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_raceDopplerFinishDelay]
        fnstsw ax
        test ah, 1
        jne doppler_racer_listener
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne short doppler_split_finish
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        je short doppler_cinematic_gate
doppler_split_finish:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short doppler_racer_listener
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne short doppler_racer_listener
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne short doppler_racer_listener
doppler_cinematic_gate:
        mov eax, dword ptr [g_CinematicCameraAngleState]
        cmp eax, 3
        jge short doppler_racer_listener
        mov eax, dword ptr [g_raceDopplerSources553078]
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov edx, dword ptr [g_CinematicCameraAngleState]
        nop
        mov edi, dword ptr [eax + esi]
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl edi, 5
        add edi, ecx
        lea eax, [eax + eax*2]
        add eax, edx
        fild dword ptr [edi + 4]
        shl eax, 2
        fsub dword ptr [g_TrackFlybyCameras + eax + eax*4]
        lea ebx, [eax + eax*4]
        fabs
        call _ftol
        fild dword ptr [edi + 0xc]
        mov ebp, eax
        fsub dword ptr [g_TrackFlybyCameras + DP_CAMERA_Z + ebx]
        jmp short doppler_finish_distance
doppler_racer_listener:
        mov eax, dword ptr [g_raceDopplerSources553078]
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov edi, dword ptr [g_leaderVehicle4949A4]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [eax + esi]
        mov eax, edi
        shl ebx, 5
        shl edi, 8
        add ebx, ecx
        add edi, eax
        fild dword ptr [ebx + 4]
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        fsub qword ptr [edx + edi*4]
        lea edi, [edx + edi*4]
        fabs
        call _ftol
        fild dword ptr [ebx + 0xc]
        mov ebp, eax
        fsub qword ptr [edi + 0x10]
doppler_finish_distance:
        fabs
        call _ftol
        imul ebp, ebp
        imul eax, eax
        add eax, ebp
        je short doppler_first_zero
        mov dword ptr [esp + DP_WORK], eax
        fild dword ptr [esp + DP_WORK]
        fsqrt
        fsubr qword ptr [g_raceDopplerRadius]
        fmul qword ptr [g_raceDopplerScale]
        fstp qword ptr [esp + DP_FACTOR]
        jmp short doppler_clamp_first
doppler_first_zero:
        mov dword ptr [esp + DP_FACTOR], 0
        mov dword ptr [esp + DP_FACTOR_HIGH], 0x3ff00000
doppler_clamp_first:
        fldz
        fcomp qword ptr [esp + DP_FACTOR]
        fnstsw ax
        test ah, 0x41
        jne short doppler_second_listener
        mov dword ptr [esp + DP_FACTOR], 0
        mov dword ptr [esp + DP_FACTOR_HIGH], 0
doppler_second_listener:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne doppler_publish_volume
        mov eax, dword ptr [g_raceDopplerSources553078]
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov ebx, dword ptr [eax + esi]
        shl ebx, 5
        add ebx, ecx
        mov ecx, dword ptr [g_pGameRacerStates]
        fild dword ptr [ebx + 4]
        fsub qword ptr [ecx + 0x484c]
        fabs
        call _ftol
        fild dword ptr [ebx + 0xc]
        mov edi, eax
        mov eax, dword ptr [g_pGameRacerStates]
        fsub qword ptr [eax + 0x485c]
        fabs
        call _ftol
        imul edi, edi
        imul eax, eax
        add eax, edi
        je short doppler_second_zero
        mov dword ptr [esp + DP_WORK], eax
        fild dword ptr [esp + DP_WORK]
        fsqrt
        fsubr qword ptr [g_raceDopplerRadius]
        fmul qword ptr [g_raceDopplerScale]
        fstp qword ptr [esp + DP_WORK]
        jmp short doppler_select_factor
doppler_second_zero:
        mov dword ptr [esp + DP_WORK], 0
        mov dword ptr [esp + DP_WORK_HIGH], 0x3ff00000
doppler_select_factor:
        fld qword ptr [esp + DP_FACTOR]
        fcomp qword ptr [esp + DP_WORK]
        fnstsw ax
        test ah, 1
        je short doppler_publish_volume
        mov eax, dword ptr [esp + DP_WORK_HIGH]
        mov ecx, dword ptr [esp + DP_WORK]
        mov dword ptr [esp + DP_FACTOR_HIGH], eax
        mov dword ptr [esp + DP_FACTOR], ecx
doppler_publish_volume:
        mov eax, dword ptr [esp + DP_VOICE]
        test eax, eax
        je short doppler_advance_source
        fld qword ptr [esp + DP_FACTOR]
        fmul qword ptr [g_raceDopplerGain]
        fmul qword ptr [g_raceDopplerFixed]
        call _ftol
        mov ecx, dword ptr [esp + DP_VOICE]
        cmp esi, 0x10
        mov dword ptr [ecx + 0xc], eax
        jge short doppler_advance_source
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne short doppler_advance_source
        fld qword ptr [esp + DP_FACTOR]
        fmul qword ptr [g_raceDopplerFixed]
        call _ftol
        mov ecx, dword ptr [esp + DP_VOICE]
        mov dword ptr [ecx + 0xc], eax
doppler_advance_source:
        add esi, 8
        mov eax, dword ptr [esp + DP_SLOT]
        inc eax
        mov ecx, dword ptr [g_raceDopplerCount563CF0]
        mov dword ptr [esp + DP_SLOT], eax
        cmp eax, ecx
        jl doppler_source_loop
doppler_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, DP_LOCAL_BYTES
        ret
    }
}
#undef g_raceDopplerFinishDelay
#undef g_raceDopplerRadius
#undef g_raceDopplerScale
#undef g_raceDopplerGain
#undef g_raceDopplerFixed


#include "race_elimination_effect.h"
const volatile double g_raceEliminationFixed = 1024.0; /* VA0047ABE8 */
const volatile double g_raceEliminationVelocity = 512.0; /* VA0047ABF0 */
const volatile double g_raceEliminationFrameJitter = 10.0; /* VA0047ABF8 */
const volatile double g_raceEliminationSpinRange = 30.0; /* VA0047AC00 */
const volatile double g_raceEliminationSpinBias = 15.0; /* VA0047AC08 */
const volatile double g_raceEliminationAngleScale = 572.957795130822; /* VA0047AC10 */
const volatile double g_raceEliminationChance = 2.0; /* VA0047AC18 */
const volatile double g_raceEliminationExtraSpinRange = 50.0; /* VA0047AC20 */
const volatile double g_raceEliminationExtraSpinBias = 25.0; /* VA0047AC28 */
/* @original sub_00444890 (IGN_WIN.EXE @ 0x00444890, original source unknown)
 * @fidelity EXACT
 * Two unconditional particles, then one RNG-directed optional particle.
 * The final eight shared scratch bytes are deliberately not initialized.
 */
/* Complete native schedule; see windows_race_native_effects.md. */
__declspec(naked)
void sub_00444890(int32_t racer_index)
{
    /* Borrowed native save/local/caller view; no C storage is allocated. */
    typedef struct EliminationNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        uint32_t opaque_local;
        void *return_address;
        int32_t racer_index;
    } EliminationNativeFrame;
    enum {
        EP_WORD=sizeof(unsigned int),
        EP_FRAME_BYTES=offsetof(EliminationNativeFrame,return_address),
        EP_LOCAL_BYTES=EP_FRAME_BYTES-4*EP_WORD,
        EP_INDEX=offsetof(EliminationNativeFrame,racer_index),
        EP_S_TYPE=offsetof(SceneryParticle,type),
        EP_S_POS_X=offsetof(SceneryParticle,pos_x),
        EP_S_POS_Y=offsetof(SceneryParticle,pos_y),
        EP_S_POS_Z=offsetof(SceneryParticle,pos_z),
        EP_S_VEL_X=offsetof(SceneryParticle,vel_x),
        EP_S_VEL_Y=offsetof(SceneryParticle,vel_y),
        EP_S_VEL_Z=offsetof(SceneryParticle,vel_z),
        EP_S_DRAG=offsetof(SceneryParticle,drag),
        EP_S_GRAVITY=offsetof(SceneryParticle,gravity),
        EP_S_FIELD_24=offsetof(SceneryParticle,field_24),
        EP_S_FIELD_28=offsetof(SceneryParticle,field_28),
        EP_S_FIELD_2C=offsetof(SceneryParticle,field_2c),
        EP_S_ROT_X=offsetof(SceneryParticle,rot_x),
        EP_S_ROT_Y=offsetof(SceneryParticle,rot_y),
        EP_S_ROT_Z=offsetof(SceneryParticle,rot_z),
        EP_S_FIELD_3C=offsetof(SceneryParticle,field_3c),
        EP_S_FIELD_40=offsetof(SceneryParticle,field_40),
        EP_S_FIELD_44=offsetof(SceneryParticle,field_44),
        EP_S_FIELD_48=offsetof(SceneryParticle,field_48),
        EP_S_FIELD_4C=offsetof(SceneryParticle,field_4c),
        EP_S_LIFE=offsetof(SceneryParticle,life),
        EP_S_FIELD_54=offsetof(SceneryParticle,field_54),
        EP_S_FIELD_58=offsetof(SceneryParticle,field_58)
    };
    typedef char EliminationNativeFrameSize[(sizeof(EliminationNativeFrame)==28)?1:-1];
    typedef char EliminationNativeFrameFrame[(EP_WORD==4 && EP_FRAME_BYTES==20 && EP_LOCAL_BYTES==4)?1:-1];
    typedef char EliminationNativeFrameFields[(EP_INDEX==24)?1:-1];
    typedef char EliminationNativeFrameParticle[(sizeof(SceneryParticle)==100 && EP_S_TYPE==0 && EP_S_POS_X==4 && EP_S_POS_Y==8 && EP_S_POS_Z==12 && EP_S_VEL_X==16 && EP_S_VEL_Y==20 && EP_S_VEL_Z==24 && EP_S_DRAG==28 && EP_S_GRAVITY==32 && EP_S_FIELD_24==36 && EP_S_FIELD_28==40 && EP_S_FIELD_2C==44 && EP_S_ROT_X==48 && EP_S_ROT_Y==52 && EP_S_ROT_Z==56 && EP_S_FIELD_3C==60 && EP_S_FIELD_40==64 && EP_S_FIELD_44==68 && EP_S_FIELD_48==72 && EP_S_FIELD_4C==76 && EP_S_LIFE==80 && EP_S_FIELD_54==84 && EP_S_FIELD_58==88)?1:-1];
    __asm {
        mov eax, dword ptr [esp + EP_INDEX - 5*EP_WORD]
        sub esp, EP_LOCAL_BYTES
        mov ecx, eax
        shl ecx, 8
        push ebx
        push esi
        add ecx, eax
        push edi
        xor ebx, ebx
        push ebp
        lea edx, [ecx + ecx*8]
        mov edi, 2
        lea eax, [eax + edx*2]
        lea esi, [eax*4]
elimination_primary_loop:
        mov dword ptr [g_raceParticleScratch + EP_S_TYPE], 1
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, esi
        fld qword ptr [ebp]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_X], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_Y], eax
        fld qword ptr [ebp + 0x10]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_Z], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFixed]
        fld qword ptr [ebp + 0x18]
        fmul qword ptr [g_raceEliminationVelocity]
        fxch st(1)
        fsub qword ptr [g_raceEliminationVelocity]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_Y], 0x400
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_X], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFixed]
        mov ecx, dword ptr [g_pGameRacerStates]
        fsub qword ptr [g_raceEliminationVelocity]
        fld qword ptr [ecx + esi + 0x28]
        fmul qword ptr [g_raceEliminationVelocity]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_Z], eax
        mov dword ptr [g_raceParticleScratch + EP_S_GRAVITY], ebx
        mov dword ptr [g_raceParticleScratch + EP_S_DRAG], 0x400
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_24], 7
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_2C], 0x200
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_X], 0x3e800
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_Y], 0xffffe800
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_Z], offset g_raceRandomParticleFrames
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_28], ebx
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFrameJitter]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + esi + 0x5b8]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_3C], eax
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_40], ebx
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationSpinRange]
        fsub qword ptr [g_raceEliminationSpinBias]
        call _ftol
        mov ebp, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_44], eax
        add ebp, esi
        fld qword ptr [ebp + 0x108]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_48], eax
        fld qword ptr [ebp + 0xf8]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_4C], eax
        fld qword ptr [ebp + 0x110]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + EP_S_LIFE], eax
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_58], 0xe
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_54], ebx
        call sub_00434380
        add esp, 4
        dec edi
        jne elimination_primary_loop
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationChance]
        call _ftol
        test eax, eax
        jne elimination_done
        mov dword ptr [g_raceParticleScratch + EP_S_TYPE], 1
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, esi
        fld qword ptr [edi]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_X], eax
        fld qword ptr [edi + 8]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_Y], eax
        fld qword ptr [edi + 0x10]
        fmul qword ptr [g_raceEliminationFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_POS_Z], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFixed]
        fld qword ptr [edi + 0x18]
        fmul qword ptr [g_raceEliminationVelocity]
        fxch st(1)
        fsub qword ptr [g_raceEliminationVelocity]
        mov edi, 0x400
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_X], eax
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_Y], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFixed]
        mov eax, dword ptr [g_pGameRacerStates]
        fsub qword ptr [g_raceEliminationVelocity]
        fld qword ptr [eax + esi + 0x28]
        fmul qword ptr [g_raceEliminationVelocity]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_VEL_Z], eax
        mov dword ptr [g_raceParticleScratch + EP_S_DRAG], edi
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_24], 5
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_2C], 0x133
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_X], 0x25800
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_Y], 0x1000
        mov dword ptr [g_raceParticleScratch + EP_S_ROT_Z], offset g_raceEffectFrames498118
        xor edi, edi
        mov dword ptr [g_raceParticleScratch + EP_S_GRAVITY], edi
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_28], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationFrameJitter]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + esi + 0x5b8]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_3C], eax
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_40], edi
        call Random_GetUnitFloat
        fmul qword ptr [g_raceEliminationExtraSpinRange]
        fsub qword ptr [g_raceEliminationExtraSpinBias]
        call _ftol
        add esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_44], eax
        fld qword ptr [esi + 0x108]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_48], eax
        fld qword ptr [esi + 0xf8]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_4C], eax
        fld qword ptr [esi + 0x110]
        fmul qword ptr [g_raceEliminationAngleScale]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + EP_S_LIFE], eax
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_58], 0x19
        mov dword ptr [g_raceParticleScratch + EP_S_FIELD_54], edi
        call sub_00434380
        add esp, 4
elimination_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, EP_LOCAL_BYTES
        ret
    }
}

/* Consumed scenery-effect source records; the original allocation capacity is
 * unknown. Own only the loader-zero pointer cell, not guessed list backing. */
typedef struct RaceSceneryParticleSource {
    int32_t descriptor;
    int32_t kind;
    int32_t timer;
    int32_t phase;
} RaceSceneryParticleSource;
typedef char RaceScenerySource16[(sizeof(RaceSceneryParticleSource) == 16) ? 1 : -1];
typedef char RaceSceneryTimer8[(offsetof(RaceSceneryParticleSource, timer) == 8) ? 1 : -1];
typedef char RaceSceneryPhase12[(offsetof(RaceSceneryParticleSource, phase) == 12) ? 1 : -1];
typedef char RaceSceneryDescriptor32[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char RaceSceneryPositionX4[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];
typedef char RaceSceneryPositionY8[(offsetof(LisaObjectDescriptor, position_y) == 8) ? 1 : -1];
typedef char RaceSceneryPositionZ12[(offsetof(LisaObjectDescriptor, position_z) == 12) ? 1 : -1];
extern volatile RaceSceneryParticleSource * volatile g_raceSceneryParticleSources; /* VA00525E6C. */
const volatile double g_raceSceneryOne = 1.0; /* VA00479FD8. */
const volatile double g_raceScenerySmokeSpread = 150.0; /* VA00479FE0. */
const volatile double g_raceScenerySmokeBias = 75.0; /* VA00479FE8. */
const volatile double g_raceSceneryHalf = 0.5; /* VA00479FF0. */
const volatile double g_raceSceneryFixed = 1024.0; /* VA00479FF8. */
const volatile double g_raceSceneryGrowth = 3.0; /* VA0047A000. */
const volatile double g_raceSceneryChance = 10.0; /* VA0047A008. */
const volatile double g_raceScenerySparkSpread = 100.0; /* VA0047A010. */
const volatile double g_raceScenerySparkBias = 50.0; /* VA0047A018. */
const volatile double g_raceSceneryVelocitySpread = 20.0; /* VA0047A020. */
const volatile double g_raceSceneryFive = 5.0; /* VA0047A028. */
const volatile double g_raceSceneryRotationSpread = 7.0; /* VA0047A030. */
const volatile double g_raceSceneryRotationBias = 4.0; /* VA0047A038. */
const volatile double g_raceSceneryBurstBias = 25.0; /* VA0047A040. */
const volatile double g_raceSceneryTwo = 2.0; /* VA0047A048. */
const volatile double g_raceSceneryZero = 0.0; /* VA0047A050. */

#define SCENERY_SOURCE() ((volatile RaceSceneryParticleSource *)((uint32_t)g_raceSceneryParticleSources + offset))
#define SCENERY_DESCRIPTOR() ((volatile LisaObjectDescriptor *)((uint32_t)g_posAnimatedDescriptors + descriptor_offset))
/* Tested direct C position forms change physical x87 residue. Preserve these
 * scoped operations and FILD timing across actual RNG/FTOL calls; see
 * windows_race_scenery_source_particles.md. Other arithmetic/stores use C. */
#define SCENERY_XZ(FIELD,SCALE,BIAS) \
    __asm { call Random_GetUnitFloat } \
    __asm { fmul SCALE } \
    descriptor = SCENERY_DESCRIPTOR(); \
    __asm { mov eax, descriptor } \
    __asm { fild dword ptr [eax + FIELD] } \
    __asm { faddp st(1), st(0) } \
    __asm { fsub BIAS }
/* @original sub_0042B5D0 (IGN_WIN.EXE @ 0x0042B5D0, original source unknown)
 * @fidelity EXACT
 * Two independent live-kind tests, unchecked index/record arithmetic, the
 * discarded RNG result and mode-dependent stale scratch tail are intentional.
 */
void sub_0042B5D0(void)
{
    volatile RaceSceneryParticleSource *row;
    volatile LisaObjectDescriptor *descriptor;
    uint32_t slot = 0, offset = 0, descriptor_offset;
    int32_t index, x, y, z, converted;
    if (g_raceWeatherParticleCount552F78 > 0) do {
        row = SCENERY_SOURCE();
        if (row->kind == 302) {
            index = row->descriptor;
            row->timer = (int32_t)((uint32_t)row->timer + 1u);
            if ((double)SCENERY_SOURCE()->timer > (double)Random_GetUnitFloat() + g_raceSceneryOne) {
                descriptor_offset = (uint32_t)index << 5;
                SCENERY_XZ(4,g_raceScenerySmokeSpread,g_raceScenerySmokeBias)
                x = (int32_t)_ftol();
                descriptor = SCENERY_DESCRIPTOR();
                y = descriptor->position_y;
                __asm { call Random_GetUnitFloat }
                __asm { fmul g_raceScenerySmokeSpread }
                __asm { mov eax, descriptor }
                __asm { fild dword ptr [eax + 12] }
                __asm { faddp st(1), st(0) }
                __asm { fsub g_raceScenerySmokeBias }
                z = (int32_t)_ftol();
                g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                g_raceParticleScratch.type = 1;
                g_raceParticleScratch.vel_x = 0;
                converted = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryHalf) + g_raceSceneryHalf) * g_raceSceneryFixed);
                g_raceParticleScratch.vel_z = 0;
                g_raceParticleScratch.drag = 1024;
                g_raceParticleScratch.gravity = 0;
                g_raceParticleScratch.field_24 = 4;
                g_raceParticleScratch.field_28 = 0;
                g_raceParticleScratch.field_2c = 271;
                g_raceParticleScratch.vel_y = converted;
                g_raceParticleScratch.rot_x = (int32_t)((((double)Random_GetUnitFloat() * g_raceScenerySmokeSpread) + g_raceScenerySmokeSpread) * g_raceSceneryFixed);
                converted = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryGrowth) + g_raceSceneryGrowth) * g_raceSceneryFixed);
                g_raceParticleScratch.rot_z = (int32_t)g_raceSmokeFrames;
                g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0;
                g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0;
                g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0;
                g_raceParticleScratch.field_54 = 0;
                g_raceParticleScratch.rot_y = converted;
                g_raceParticleScratch.field_58 = 30;
                sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
                SCENERY_SOURCE()->timer = 0;
            }
            converted = (int32_t)((double)Random_GetUnitFloat() * g_raceSceneryChance);
            if (converted == 1) {
                descriptor_offset = (uint32_t)index << 5;
                SCENERY_XZ(4,g_raceScenerySparkSpread,g_raceScenerySparkBias)
                x = (int32_t)_ftol();
                y = (int32_t)((double)Random_GetUnitFloat() * g_raceScenerySparkSpread + (int32_t)((uint32_t)SCENERY_DESCRIPTOR()->position_y + 200u));
                SCENERY_XZ(12,g_raceScenerySparkSpread,g_raceScenerySparkBias)
                z = (int32_t)_ftol();
                g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                g_raceParticleScratch.type = 5;
                g_raceParticleScratch.vel_x = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryVelocitySpread) - g_raceSceneryChance) * g_raceSceneryFixed);
                g_raceParticleScratch.vel_y = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryFive) + g_raceSceneryFive) * g_raceSceneryFixed);
                converted = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryVelocitySpread) - g_raceSceneryChance) * g_raceSceneryFixed);
                g_raceParticleScratch.drag = 1024; g_raceParticleScratch.gravity = -460;
                g_raceParticleScratch.field_24 = 0; g_raceParticleScratch.field_28 = 0;
                g_raceParticleScratch.field_2c = 0; g_raceParticleScratch.vel_z = converted;
                g_raceParticleScratch.rot_x = (int32_t)((((double)Random_GetUnitFloat() * g_raceScenerySparkSpread) - g_raceScenerySparkBias) * g_raceSceneryFixed);
                g_raceParticleScratch.rot_y = (int32_t)((((double)Random_GetUnitFloat() * g_raceScenerySparkSpread) - g_raceScenerySparkBias) * g_raceSceneryFixed);
                g_raceParticleScratch.rot_z = (int32_t)((((double)Random_GetUnitFloat() * g_raceScenerySparkSpread) - g_raceScenerySparkBias) * g_raceSceneryFixed);
                converted = (int32_t)((double)Random_GetUnitFloat() * g_raceSceneryRotationSpread + g_raceSceneryRotationBias);
                g_raceParticleScratch.field_3c = converted;
                g_raceParticleScratch.field_40 = 0; g_raceParticleScratch.field_44 = 0;
                g_raceParticleScratch.field_48 = 0; g_raceParticleScratch.field_4c = 60;
                sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
            }
        }
        row = SCENERY_SOURCE();
        if (row->kind == 305) {
            index = row->descriptor;
            row->timer = (int32_t)((uint32_t)row->timer + 1u);
            row = SCENERY_SOURCE();
            if (row->timer > 40 && row->phase == 0) row->phase = 1;
            row = SCENERY_SOURCE();
            if (row->phase > 0) {
                descriptor_offset = (uint32_t)index << 5;
                SCENERY_XZ(4,g_raceScenerySparkBias,g_raceSceneryBurstBias)
                x = (int32_t)_ftol();
                descriptor = SCENERY_DESCRIPTOR();
                y = descriptor->position_y;
                __asm { call Random_GetUnitFloat }
                __asm { fmul g_raceScenerySparkBias }
                __asm { mov eax, descriptor }
                __asm { fild dword ptr [eax + 12] }
                __asm { faddp st(1), st(0) }
                __asm { fsub g_raceSceneryBurstBias }
                z = (int32_t)_ftol();
                if (((uint32_t)SCENERY_SOURCE()->phase & 1u) == 0) {
                    g_raceParticleScratch.type = 1;
                    g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                    g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                    g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                    g_raceParticleScratch.vel_x = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryTwo) - g_raceSceneryOne) * g_raceSceneryFixed);
                    /* Native consumes, then discards this random result. */
                    (void)Random_GetUnitFloat();
                    {
                        double origin = g_raceSceneryZero;
                        g_raceParticleScratch.vel_y = (int32_t)((origin + g_raceSceneryChance) * g_raceSceneryFixed);
                    }
                    converted = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryTwo) - g_raceSceneryOne) * g_raceSceneryFixed);
                    g_raceParticleScratch.drag = 1024; g_raceParticleScratch.gravity = 0;
                    g_raceParticleScratch.field_24 = 4; g_raceParticleScratch.field_28 = 0;
                    g_raceParticleScratch.field_2c = 399; g_raceParticleScratch.vel_z = converted;
                    g_raceParticleScratch.rot_x = (int32_t)((((double)Random_GetUnitFloat() * g_raceScenerySmokeSpread) + g_raceScenerySparkSpread) * g_raceSceneryFixed);
                    converted = (int32_t)((((double)Random_GetUnitFloat() * g_raceSceneryGrowth) + g_raceSceneryGrowth) * g_raceSceneryFixed);
                    g_raceParticleScratch.rot_z = (int32_t)&g_raceSmokeFrames[9];
                    g_raceParticleScratch.rot_y = converted;
                    g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0;
                    g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0;
                    g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0;
                    g_raceParticleScratch.field_54 = 0; g_raceParticleScratch.field_58 = 20;
                    sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
                }
                row = SCENERY_SOURCE();
                row->phase = (int32_t)((uint32_t)row->phase + 1u);
                row = SCENERY_SOURCE();
                if (row->phase > 15) {
                    row->phase = 0;
                    SCENERY_SOURCE()->timer = 0;
                }
            }
        }
        offset += 16u; ++slot;
    } while ((int32_t)slot < g_raceWeatherParticleCount552F78);
}
#undef SCENERY_XZ
#undef SCENERY_SOURCE
#undef SCENERY_DESCRIPTOR

/* Observed 12-byte environmental records. Only the loader-zero pointer cell
 * is owned here; the dynamic list allocation/capacity remains unreconstructed. */
typedef struct RaceEnvironmentalSource { int32_t descriptor, kind, timer; } RaceEnvironmentalSource;
typedef char RaceEnvironmentalSource12[(sizeof(RaceEnvironmentalSource) == 12) ? 1 : -1];
typedef char RaceEnvironmentalKind4[(offsetof(RaceEnvironmentalSource, kind) == 4) ? 1 : -1];
typedef char RaceEnvironmentalTimer8[(offsetof(RaceEnvironmentalSource, timer) == 8) ? 1 : -1];
extern volatile RaceEnvironmentalSource * volatile g_raceEnvironmentalSources; /* VA00563C68. */
const volatile double g_raceEnvGateRange = 3.0; /* VA00479F68. */
const volatile double g_raceEnvGateBase = 2.0; /* VA00479F70. */
const volatile double g_raceEnvJitterRange = 100.0; /* VA00479F78. */
const volatile double g_raceEnvJitterBias = 250.0; /* VA00479F80. */
const volatile double g_raceEnvSizeRange = 150.0; /* VA00479F88. */
const volatile double g_raceEnvHalf = 0.5; /* VA00479F90. */
const volatile double g_raceEnvFixed = 1024.0; /* VA00479F98. */
const volatile double g_raceEnvOne = 1.0; /* VA00479FA0. */
const volatile double g_raceEnvSpurRange = 4.0; /* VA00479FA8. */
const volatile double g_raceEnvSpurBias = 9.0; /* VA00479FB0. */
const volatile double g_raceEnvDropRange = 10.0; /* VA00479FB8. */
const volatile double g_raceEnvWideRange = 40.0; /* VA00479FC0. */
const volatile double g_raceEnvSlowRange = 15.0; /* VA00479FC8. */
const volatile double g_raceEnvDropBias = 75.0; /* VA00479FD0. */

#define ENV_SOURCE() ((volatile RaceEnvironmentalSource *)((uint32_t)g_raceEnvironmentalSources + offset))
#define ENV_DESCRIPTOR() ((volatile LisaObjectDescriptor *)((uint32_t)g_posAnimatedDescriptors + descriptor_offset))
#define ENV_TIMER_GATE(RANGE,BIAS) ((double)ENV_SOURCE()->timer > (double)Random_GetUnitFloat() * (RANGE) + (BIAS))
#define ENV_CLEAR_TAIL() { \
    g_raceParticleScratch.field_3c = 0; g_raceParticleScratch.field_40 = 0; \
    g_raceParticleScratch.field_44 = 0; g_raceParticleScratch.field_48 = 0; \
    g_raceParticleScratch.field_4c = 0; g_raceParticleScratch.life = 0; \
}
#define ENV_FRAMED_TAIL(FRAMES,LIFETIME) { \
    ENV_CLEAR_TAIL() \
    g_raceParticleScratch.rot_z = (int32_t)(FRAMES); \
    g_raceParticleScratch.field_58 = (LIFETIME); g_raceParticleScratch.field_54 = 0; \
    sub_00434380((const SceneryParticle *)&g_raceParticleScratch); \
    ENV_SOURCE()->timer = 0; \
}
/* Direct C coordinate trials change physical x87 residue; retain FILD after
 * the actual RNG/multiply and convert only after the final fixed scale. */
#define ENV_POSITION(INPUT,SCALE,OUTPUT) \
    __asm { call Random_GetUnitFloat } \
    __asm { fmul SCALE } \
    converted = INPUT; \
    __asm { fild converted } \
    __asm { faddp st(1), st(0) } \
    __asm { fmul g_raceEnvFixed } \
    OUTPUT = (int32_t)_ftol();
#define ENV_BIASED_POSITION(INPUT,OUTPUT) \
    __asm { call Random_GetUnitFloat } \
    __asm { fmul g_raceEnvSizeRange } \
    converted = INPUT; \
    __asm { fild converted } \
    __asm { faddp st(1), st(0) } \
    __asm { fsub g_raceEnvDropBias } \
    __asm { fmul g_raceEnvFixed } \
    OUTPUT = (int32_t)_ftol();
/* The live-kind jitter branch has the same measured C residue limitation. */
#define ENV_JITTER_CACHED(VALUE) \
    __asm { call Random_GetUnitFloat } \
    __asm { fmul g_raceEnvJitterRange } \
    __asm { fild VALUE } \
    __asm { faddp st(1), st(0) } \
    __asm { fadd g_raceEnvJitterBias } \
    VALUE = (int32_t)_ftol();
#define ENV_JITTER_LIVE(FIELD,OP,BIAS,OUTPUT) \
    __asm { call Random_GetUnitFloat } \
    __asm { fmul g_raceEnvJitterRange } \
    descriptor = ENV_DESCRIPTOR(); \
    __asm { mov eax, descriptor } \
    __asm { fild dword ptr [eax + FIELD] } \
    __asm { faddp st(1), st(0) } \
    __asm { OP BIAS } \
    OUTPUT = (int32_t)_ftol();
/* @original sub_0042ACB0 (IGN_WIN.EXE @ 0x0042ACB0, original source unknown)
 * @fidelity EXACT
 * Keep live source/count/kind rereads, unchecked indices and wrapping counters.
 * The volatile variant word is deliberately uninitialized until its native
 * kind tests assign it, and then remains live across subsequent records.
 */
void sub_0042ACB0(void)
{
    volatile RaceEnvironmentalSource *row;
    volatile LisaObjectDescriptor *descriptor;
    volatile int32_t variant;
    uint32_t slot = 0, offset = 0, descriptor_offset;
    int32_t index, kind, fresh_kind, x, y, z, converted;
    if (g_raceEnvironmentalCount563D78 > 0) do {
        row = ENV_SOURCE(); index = row->descriptor; kind = row->kind;
        if ((kind == 0 || kind == 1) && g_raceSetting563BE0 == 1) {
            if (kind != 357 || g_raceSetting553084 != 0) {
                row->timer = (int32_t)((uint32_t)row->timer + 1u);
                if (ENV_TIMER_GATE(g_raceEnvGateRange,g_raceEnvGateBase)) {
                    descriptor_offset = (uint32_t)index << 5;
                    descriptor = ENV_DESCRIPTOR();
                    x = descriptor->position_x; y = descriptor->position_y; z = descriptor->position_z;
                    fresh_kind = ENV_SOURCE()->kind;
                    if (fresh_kind == 0) variant = 0;
                    if (fresh_kind == -46) {
                        variant = 0;
                        ENV_JITTER_CACHED(x)
                        ENV_JITTER_LIVE(8,fsub,g_raceEnvSizeRange,y)
                        ENV_JITTER_LIVE(12,fadd,g_raceEnvJitterBias,z)
                    }
                    if (ENV_SOURCE()->kind == 1) variant = 1;
                    g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                    g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                    g_raceParticleScratch.type = 1;
                    g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                    g_raceParticleScratch.vel_x = (int32_t)(((double)Random_GetUnitFloat() - g_raceEnvHalf) * g_raceEnvFixed);
                    g_raceParticleScratch.vel_y = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase + g_raceEnvGateBase) * g_raceEnvFixed);
                    g_raceParticleScratch.vel_z = (int32_t)(((double)Random_GetUnitFloat() - g_raceEnvHalf) * g_raceEnvFixed);
                    g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_28 = 0;
                    g_raceParticleScratch.drag = 1024; g_raceParticleScratch.field_2c = 163;
                    g_raceParticleScratch.field_24 = (int32_t)((uint32_t)variant + 4u);
                    g_raceParticleScratch.rot_x = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvJitterRange + g_raceEnvJitterRange) * g_raceEnvFixed);
                    g_raceParticleScratch.rot_y = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase + g_raceEnvGateBase) * g_raceEnvFixed);
                    ENV_FRAMED_TAIL(g_raceSmokeFrames,50)
                }
            }
        } else if ((kind == 6 || kind == -46) && g_raceSetting563BE0 == 1 && g_raceSetting553084 == 1) {
            row->timer = (int32_t)((uint32_t)row->timer + 1u);
            if (ENV_TIMER_GATE(g_raceEnvGateRange,g_raceEnvGateBase)) {
                descriptor_offset = (uint32_t)index << 5; descriptor = ENV_DESCRIPTOR();
                x = descriptor->position_x; y = descriptor->position_y; z = descriptor->position_z;
                g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                g_raceParticleScratch.type = 1;
                g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                g_raceParticleScratch.vel_x = (int32_t)(((double)Random_GetUnitFloat() - g_raceEnvHalf) * g_raceEnvFixed);
                g_raceParticleScratch.vel_y = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase + g_raceEnvOne) * g_raceEnvFixed);
                g_raceParticleScratch.vel_z = (int32_t)(((double)Random_GetUnitFloat() - g_raceEnvHalf) * g_raceEnvFixed);
                g_raceParticleScratch.gravity = 0; g_raceParticleScratch.drag = 1024;
                g_raceParticleScratch.field_24 = 4; g_raceParticleScratch.field_2c = 163;
                g_raceParticleScratch.field_28 = 0;
                g_raceParticleScratch.rot_x = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvJitterRange + g_raceEnvJitterRange) * g_raceEnvFixed);
                g_raceParticleScratch.rot_y = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase + g_raceEnvGateBase) * g_raceEnvFixed);
                ENV_FRAMED_TAIL(&g_raceSmokeFrames[9],50)
            }
        } else if (kind != 2) {
            if (kind == 3 && (g_gameMode527F6C != 2 ||
                *(volatile int32_t *)((uint32_t)g_raceTrackPositions553064 + ((uint32_t)index << 2)) == -1)) {
                row->timer = (int32_t)((uint32_t)row->timer + 1u);
                if (ENV_TIMER_GATE(g_raceEnvSpurRange,g_raceEnvGateRange)) {
                    descriptor_offset = (uint32_t)index << 5; descriptor = ENV_DESCRIPTOR();
                    x = descriptor->position_x; y = descriptor->position_y; z = descriptor->position_z;
                    g_raceParticleScratch.pos_x = (int32_t)((uint32_t)x << 10);
                    g_raceParticleScratch.pos_y = (int32_t)((uint32_t)y << 10);
                    g_raceParticleScratch.type = 1;
                    g_raceParticleScratch.pos_z = (int32_t)((uint32_t)z << 10);
                    {
                        double velocity = Random_GetUnitFloat();
                        velocity *= g_raceEnvGateBase;
                        velocity *= g_raceEnvFixed;
                        g_raceParticleScratch.vel_x = (int32_t)velocity;
                    }
                    g_raceParticleScratch.vel_y = (int32_t)(((double)Random_GetUnitFloat() + g_raceEnvGateRange) * g_raceEnvFixed);
                    converted = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase - g_raceEnvSpurBias) * g_raceEnvFixed);
                    g_raceParticleScratch.drag = 1013; g_raceParticleScratch.gravity = -102;
                    g_raceParticleScratch.field_24 = 4; g_raceParticleScratch.field_28 = 3072;
                    g_raceParticleScratch.field_2c = 51; g_raceParticleScratch.vel_z = converted;
                    g_raceParticleScratch.rot_x = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvJitterRange + g_raceEnvJitterRange) * g_raceEnvFixed);
                    g_raceParticleScratch.rot_y = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvGateBase + g_raceEnvGateBase) * g_raceEnvFixed);
                    ENV_FRAMED_TAIL(&g_raceSmokeFrames[9],100)
                }
            } else if (kind == 8) {
                row->timer = (int32_t)((uint32_t)row->timer + 1u);
                if (ENV_TIMER_GATE(g_raceEnvDropRange,g_raceEnvDropRange)) {
                    descriptor_offset = (uint32_t)index << 5; descriptor = ENV_DESCRIPTOR();
                    x = descriptor->position_x; y = descriptor->position_y; z = descriptor->position_z;
                    g_raceParticleScratch.type = 1;
                        ENV_POSITION(x,g_raceEnvWideRange,g_raceParticleScratch.pos_x)
                        ENV_POSITION(y,g_raceEnvDropRange,g_raceParticleScratch.pos_y)
                        ENV_POSITION(z,g_raceEnvWideRange,g_raceParticleScratch.pos_z)
                    g_raceParticleScratch.vel_x = 0;
                    g_raceParticleScratch.vel_y = (int32_t)(((double)Random_GetUnitFloat() + (g_raceEnvGateBase)) * g_raceEnvFixed);
                    g_raceParticleScratch.vel_z = 0; g_raceParticleScratch.gravity = 0;
                    g_raceParticleScratch.field_28 = 0; g_raceParticleScratch.drag = 1024;
                    g_raceParticleScratch.field_24 = 4;
                    g_raceParticleScratch.field_2c = 53;
                    g_raceParticleScratch.rot_x = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvSizeRange + g_raceEnvSizeRange) * g_raceEnvFixed);
                    converted = (int32_t)(((double)Random_GetUnitFloat() + g_raceEnvGateBase) * g_raceEnvFixed);
                    g_raceParticleScratch.rot_z = (int32_t)(&g_raceSmokeFrames[9]);
                    g_raceParticleScratch.rot_y = converted;
                    ENV_CLEAR_TAIL()
                    g_raceParticleScratch.field_54 = 0; g_raceParticleScratch.field_58 = 150;
                    sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
                    ENV_SOURCE()->timer = 0;
                }
            } else if (kind == 9) {
                row->timer = (int32_t)((uint32_t)row->timer + 1u);
                if (ENV_TIMER_GATE(g_raceEnvSlowRange,g_raceEnvSlowRange)) {
                    descriptor_offset = (uint32_t)index << 5; descriptor = ENV_DESCRIPTOR();
                    x = descriptor->position_x; y = descriptor->position_y; z = descriptor->position_z;
                    g_raceParticleScratch.type = 1;
                        ENV_BIASED_POSITION(x,g_raceParticleScratch.pos_x)
                        ENV_POSITION(y,g_raceEnvDropRange,g_raceParticleScratch.pos_y)
                        ENV_BIASED_POSITION(z,g_raceParticleScratch.pos_z)
                    g_raceParticleScratch.vel_x = 0;
                    g_raceParticleScratch.vel_y = (int32_t)(((double)Random_GetUnitFloat() + (g_raceEnvOne)) * g_raceEnvFixed);
                    g_raceParticleScratch.vel_z = 0; g_raceParticleScratch.gravity = 0;
                    g_raceParticleScratch.field_28 = 0; g_raceParticleScratch.drag = 1024;
                    g_raceParticleScratch.field_24 = 5;
                    g_raceParticleScratch.field_2c = 40;
                    g_raceParticleScratch.rot_x = (int32_t)(((double)Random_GetUnitFloat() * g_raceEnvSizeRange + g_raceEnvSizeRange) * g_raceEnvFixed);
                    converted = (int32_t)(((double)Random_GetUnitFloat() + g_raceEnvGateBase) * g_raceEnvFixed);
                    g_raceParticleScratch.rot_z = (int32_t)(g_raceSmokeFrames);
                    g_raceParticleScratch.rot_y = converted;
                    ENV_CLEAR_TAIL()
                    g_raceParticleScratch.field_54 = 0; g_raceParticleScratch.field_58 = 150;
                    sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
                    ENV_SOURCE()->timer = 0;
                }
            }
        }
        offset += 12u; ++slot;
    } while ((int32_t)slot < g_raceEnvironmentalCount563D78);
}
#undef ENV_JITTER_CACHED
#undef ENV_JITTER_LIVE
#undef ENV_POSITION
#undef ENV_BIASED_POSITION
#undef ENV_FRAMED_TAIL
#undef ENV_CLEAR_TAIL
#undef ENV_TIMER_GATE
#undef ENV_DESCRIPTOR
#undef ENV_SOURCE

/* Consumed caller record: contact normal followed by mutable velocity. */
typedef struct RaceCollisionReflection {
    double normal[3];
    double velocity[3];
} RaceCollisionReflection;
typedef char RaceCollisionReflection48[(sizeof(RaceCollisionReflection) == 48) ? 1 : -1];
typedef char RaceCollisionVelocity24[(offsetof(RaceCollisionReflection, velocity) == 24) ? 1 : -1];

/* Authenticated local frame: the first scratch word changes role between
 * the two rotations; the other four spills remain live across the predicate. */
typedef struct RaceReflectionFrame {
    double scratch;
    double perpendicular;
    double pitch;
    double yaw;
    double lateral;
} RaceReflectionFrame;
typedef char RaceReflectionFrame40[(sizeof(RaceReflectionFrame) == 40) ? 1 : -1];
typedef char RaceReflectionPointer4[(sizeof(RaceCollisionReflection *) == 4) ? 1 : -1];
typedef char RaceReflectionYaw24[(offsetof(RaceReflectionFrame, yaw) == 24) ? 1 : -1];
typedef char RaceReflectionLateral32[(offsetof(RaceReflectionFrame, lateral) == 32) ? 1 : -1];
/* @original sub_0042A8D0 (IGN_WIN.EXE @ 0x0042A8D0, original source unknown)
 * @fidelity EXACT
 * Preserve the native yaw/pitch reflection, mixed precision and split X store.
 */
/* Hardware x87/ABI exception: preserve extended live values, selected spills,
 * register-stack effects and argument-read fault order through the typed frame;
 * see the Windows evidence and compiler trials. */
__declspec(naked)
void __cdecl sub_0042A8D0(RaceCollisionReflection *packet)
{
    enum {
        REF_NX = offsetof(RaceCollisionReflection, normal),
        REF_NY = offsetof(RaceCollisionReflection, normal) + sizeof(double),
        REF_NZ = offsetof(RaceCollisionReflection, normal) + 2 * sizeof(double),
        REF_VX = offsetof(RaceCollisionReflection, velocity),
        REF_VY = offsetof(RaceCollisionReflection, velocity) + sizeof(double),
        REF_VZ = offsetof(RaceCollisionReflection, velocity) + 2 * sizeof(double),
        REF_ARG = sizeof(RaceCollisionReflection *),
        REF_FRAME = sizeof(RaceReflectionFrame),
        REF_SCRATCH = offsetof(RaceReflectionFrame, scratch),
        REF_PERP = offsetof(RaceReflectionFrame, perpendicular),
        REF_PITCH = offsetof(RaceReflectionFrame, pitch),
        REF_YAW = offsetof(RaceReflectionFrame, yaw),
        REF_LATERAL = offsetof(RaceReflectionFrame, lateral)
    };

    /* Yaw and pitch of the normal; retain the three original velocity values
     * on the x87 stack. scratch first holds rounded cos(-yaw). */
    __asm {
        mov ecx, dword ptr [esp + REF_ARG]
        sub esp, REF_FRAME
        fld qword ptr [ecx + REF_VX]
        fld qword ptr [ecx + REF_VY]
        fld qword ptr [ecx + REF_VZ]
        fld qword ptr [ecx + REF_NZ]
        fld qword ptr [ecx + REF_NX]
        fpatan
        fst qword ptr [esp + REF_YAW]
        fchs
        fld st(0)
        fcos
        fstp qword ptr [esp + REF_SCRATCH]
        fsin
        fld qword ptr [ecx + REF_NY]
        fld qword ptr [ecx + REF_NX]
        fmul qword ptr [esp + REF_SCRATCH]
        fld qword ptr [ecx + REF_NZ]
        fmul st(0), st(3)
        fsubp st(1), st(0)
        fld qword ptr [esp + REF_SCRATCH]
        fmul st(0), st(6)
        fxch st(2)
        fxch st(1)
        fpatan
        fstp qword ptr [esp + REF_PITCH]
        fld st(1)
        fmul st(0), st(3)
        fxch st(2)
        fmul st(0), st(5)
        fxch st(2)
        fsubp st(1), st(0)
        fxch st(2)
        fmul qword ptr [esp + REF_SCRATCH]
        fld qword ptr [esp + REF_PITCH]
        fchs
        fxch st(2)
        faddp st(1), st(0)
        fld st(1)
        fcos
        fxch st(1)
        fstp qword ptr [esp + REF_LATERAL]
        fxch st(1)
        fsin
    }
    /* Project into the plane frame, rounding perpendicular and vertical
     * components. scratch is now the rounded vertical component. */
    __asm {
        fld st(2)
        fmul st(0), st(2)
        fld st(1)
        fmul st(0), st(5)
        fxch st(3)
        fmul st(0), st(5)
        fxch st(3)
        fsubp st(1), st(0)
        fldz
        fxch st(1)
        fstp qword ptr [esp + REF_PERP]
        fxch st(3)
        fmul st(0), st(1)
        faddp st(2), st(0)
        fxch st(1)
        fstp qword ptr [esp + REF_SCRATCH]
        fxch st(1)
        fcomp qword ptr [esp + REF_PERP]
        fnstsw ax
        fstp st(0)
        fstp st(0)
        fstp st(0)
        test ah, 1
        jnz short reflection_done
    }
    {
        /* Reflect, undo pitch/yaw and preserve the native high-X/Y/low-X/Z
         * publication order. scratch is reused for rounded sin(yaw). */
        __asm {
            fld qword ptr [esp + REF_PERP]
            fchs
            fld qword ptr [esp + REF_PITCH]
            fcos
            fld qword ptr [esp + REF_PITCH]
            fsin
            fld st(1)
            fmul st(0), st(3)
            fld qword ptr [esp + REF_SCRATCH]
            fmul st(0), st(2)
            fxch st(2)
            fmul st(0), st(4)
            fxch st(2)
            fsubp st(1), st(0)
            fld qword ptr [esp + REF_SCRATCH]
            fmul st(0), st(3)
            fld qword ptr [esp + REF_YAW]
            fcos
            fxch st(1)
            faddp st(3), st(0)
            fld qword ptr [esp + REF_YAW]
            fsin
            fstp qword ptr [esp + REF_SCRATCH]
            fld st(1)
            fmul st(0), st(1)
            fxch st(2)
            fmul qword ptr [esp + REF_SCRATCH]
            fld qword ptr [esp + REF_SCRATCH]
            fmul qword ptr [esp + REF_LATERAL]
            fsubp st(3), st(0)
            fld qword ptr [esp + REF_LATERAL]
            fxch st(3)
            fstp qword ptr [esp + REF_PERP]
            fxch st(2)
            fmul st(0), st(1)
            mov eax, dword ptr [esp + REF_PERP + 4]
            mov edx, dword ptr [esp + REF_PERP]
            mov dword ptr [ecx + REF_VX + 4], eax
            faddp st(2), st(0)
            fstp st(0)
            fxch st(3)
            fstp st(0)
            fstp qword ptr [ecx + REF_VY]
            fstp st(0)
            mov dword ptr [ecx + REF_VX], edx
            fstp qword ptr [ecx + REF_VZ]
        }
    }
    __asm {
reflection_done:
        add esp, REF_FRAME
        ret
    }
}

/* Eight contact slots are bounded by the native byte-offset limit 0x20.
 * Separate coordinate arrays and scalar handoff to the impulse sibling. */
extern volatile float g_raceCollisionContactZ[8]; /* VA004CD808 */
extern volatile float g_raceCollisionContactX[8]; /* VA004CD828 */
extern volatile float g_raceCollisionCenterX; /* VA00563C0C */
extern volatile float g_raceCollisionCenterZ; /* VA00601690 */
extern volatile float g_raceCollisionAngle; /* VA0054F90C */
extern const volatile float g_raceCollisionParallelZero;

typedef struct RaceCollisionPoint {
    float x;
    float z;
} RaceCollisionPoint;
typedef char RaceCollisionPoint8[(sizeof(RaceCollisionPoint) == 8) ? 1 : -1];
typedef char RaceCollisionPointZ4[(offsetof(RaceCollisionPoint, z) == 4) ? 1 : -1];
typedef char RaceCollisionContacts32[(sizeof(g_raceCollisionContactX) == 32 &&
    sizeof(g_raceCollisionContactZ) == 32) ? 1 : -1];

/* Reused32-bit local spill roles; these are stack cells, not shared backing. */
typedef union RacePolygonSlot {
    float single;
    uint32_t word;
    int32_t integer;
} RacePolygonSlot;
typedef struct RacePolygonFrame {
    RacePolygonSlot x_work;       /* B end Z / A edge X copy / X / sum / maximum */
    RacePolygonSlot edge_work;    /* B end X / B edge Z / B edge X / distance */
    int32_t contacts;
    RacePolygonSlot z_work;       /* A-to-B Z / contact Z / Z sum */
    RacePolygonSlot dz_work;      /* A-to-B-end Z / B-to-A-end Z / product B */
    RacePolygonSlot dx_work;      /* A-to-B-end X / B-to-A-end X / product A */
    RacePolygonSlot side_work;    /* first sign / B edge Z copy */
    RacePolygonSlot edge_bx_work; /* B edge X / A edge Z copy */
    float from_a_x;
    float from_b_x;
    float from_a_z;
    float from_b_z;
    const volatile RaceCollisionPoint *a_cursor;
    int32_t a_index;
    float edge_a_x;
    float edge_a_z;
    float product_a;
    float product_b;
    float denominator;
    int32_t far_a;
    int32_t far_b;
    float to_a_x;
    float to_a_z;
    float difference_ab_x;
} RacePolygonFrame;
typedef char RacePolygonSlot4[(sizeof(RacePolygonSlot) == 4) ? 1 : -1];
typedef char RacePolygonFrame96[(sizeof(RacePolygonFrame) == 96) ? 1 : -1];
typedef char RacePolygonCount8[(offsetof(RacePolygonFrame, contacts) == 8) ? 1 : -1];
typedef char RacePolygonCursor48[(offsetof(RacePolygonFrame, a_cursor) == 48) ? 1 : -1];
typedef char RacePolygonFar76[(offsetof(RacePolygonFrame, far_a) == 76 &&
    offsetof(RacePolygonFrame, far_b) == 80) ? 1 : -1];
typedef char RacePolygonLast92[(offsetof(RacePolygonFrame, difference_ab_x) == 92) ? 1 : -1];

/* @original sub_004295E0 (IGN_WIN.EXE @ 0x004295E0, original source unknown)
 * @fidelity EXACT
 * Documented x87/ABI exception: C trials change rounding, extended accumulation,
 * physical FP and fault-register state. Keep the native spill lifetimes, two
 * extended centroid accumulators and integer traversal across real sign/FTOL.
 * Edge crossings only; containment and ninth-contact failure are unchanged.
 * See docs/ghidra/windows_race_polygon_state_matching.md.
 */
__declspec(naked)
int __cdecl sub_004295E0(const volatile RaceCollisionPoint *a, int countA,
    const volatile RaceCollisionPoint *b, int countB)
{
    enum {
        POLY_FRAME = sizeof(RacePolygonFrame),
        POLY_SAVED = 4 * sizeof(uint32_t),
        POLY_WORD = sizeof(uint32_t),
        POLY_POINT = sizeof(RaceCollisionPoint),
        POLY_LIMIT = sizeof(g_raceCollisionContactX),
        POLY_A = POLY_FRAME + POLY_SAVED + sizeof(void *),
        POLY_COUNT_A = POLY_A + sizeof(void *),
        POLY_B = POLY_COUNT_A + sizeof(int),
        POLY_COUNT_B = POLY_B + sizeof(void *),
        POLY_X = POLY_SAVED + offsetof(RacePolygonFrame, x_work),
        POLY_EDGE = POLY_SAVED + offsetof(RacePolygonFrame, edge_work),
        POLY_COUNT = POLY_SAVED + offsetof(RacePolygonFrame, contacts),
        POLY_Z = POLY_SAVED + offsetof(RacePolygonFrame, z_work),
        POLY_DZ = POLY_SAVED + offsetof(RacePolygonFrame, dz_work),
        POLY_DX = POLY_SAVED + offsetof(RacePolygonFrame, dx_work),
        POLY_SIDE = POLY_SAVED + offsetof(RacePolygonFrame, side_work),
        POLY_BX = POLY_SAVED + offsetof(RacePolygonFrame, edge_bx_work),
        POLY_AX = POLY_SAVED + offsetof(RacePolygonFrame, from_a_x),
        POLY_CX = POLY_SAVED + offsetof(RacePolygonFrame, from_b_x),
        POLY_AZ = POLY_SAVED + offsetof(RacePolygonFrame, from_a_z),
        POLY_CZ = POLY_SAVED + offsetof(RacePolygonFrame, from_b_z),
        POLY_CURSOR = POLY_SAVED + offsetof(RacePolygonFrame, a_cursor),
        POLY_INDEX = POLY_SAVED + offsetof(RacePolygonFrame, a_index),
        POLY_EDGE_AX = POLY_SAVED + offsetof(RacePolygonFrame, edge_a_x),
        POLY_EDGE_AZ = POLY_SAVED + offsetof(RacePolygonFrame, edge_a_z),
        POLY_PRODUCT_A = POLY_SAVED + offsetof(RacePolygonFrame, product_a),
        POLY_PRODUCT_B = POLY_SAVED + offsetof(RacePolygonFrame, product_b),
        POLY_DENOM = POLY_SAVED + offsetof(RacePolygonFrame, denominator),
        POLY_FAR_A = POLY_SAVED + offsetof(RacePolygonFrame, far_a),
        POLY_FAR_B = POLY_SAVED + offsetof(RacePolygonFrame, far_b),
        POLY_TO_AX = POLY_SAVED + offsetof(RacePolygonFrame, to_a_x),
        POLY_TO_AZ = POLY_SAVED + offsetof(RacePolygonFrame, to_a_z),
        POLY_AB_X = POLY_SAVED + offsetof(RacePolygonFrame, difference_ab_x),
        POLY_POINT_Z = offsetof(RaceCollisionPoint, z)
    };
    /* The interleaved frame publications and register saves determine fault
     * state. Read A endpoints before checking whether B has any edges. */
    __asm {
        sub esp, POLY_FRAME
        xor ecx, ecx
        mov dword ptr [esp + POLY_FAR_A - POLY_SAVED], ecx
        push ebx
        mov eax, dword ptr [esp + POLY_COUNT_A - 3 * POLY_WORD]
        push esi
        mov dword ptr [esp + POLY_FAR_B - 2 * POLY_WORD], ecx
        push edi
        mov dword ptr [esp + POLY_COUNT - POLY_WORD], ecx
        push ebp
        cmp eax, ecx
        jle polygon_finish_edges
        mov eax, dword ptr [esp + POLY_A]
        mov esi, dword ptr [esp + POLY_B]
        mov dword ptr [esp + POLY_CURSOR], eax
polygon_a_edge:
        inc ecx
        mov edx, dword ptr [esp + POLY_COUNT_A]
        mov dword ptr [esp + POLY_INDEX], ecx
        cmp ecx, edx
        jl polygon_a_next_ready
        xor ecx, ecx
polygon_a_next_ready:
        mov eax, dword ptr [esp + POLY_CURSOR]
        mov edx, dword ptr [eax]
        mov ebx, dword ptr [eax + POLY_POINT_Z]
        mov dword ptr [esp + POLY_AX], edx
        mov dword ptr [esp + POLY_AZ], ebx
        mov edx, dword ptr [esp + POLY_A]
        xor ebx, ebx
        cmp dword ptr [esp + POLY_COUNT_B], ebx
        mov eax, dword ptr [edx + ecx * POLY_POINT]
        mov ecx, dword ptr [edx + ecx * POLY_POINT + POLY_POINT_Z]
        mov dword ptr [esp + POLY_TO_AX], eax
        mov dword ptr [esp + POLY_TO_AZ], ecx
        jle polygon_advance_a
        fld dword ptr [esp + POLY_AX]
        fsub dword ptr [esp + POLY_TO_AX]
        fld dword ptr [esp + POLY_AZ]
        fsub dword ptr [esp + POLY_TO_AZ]
        fxch st(1)
        fstp dword ptr [esp + POLY_EDGE_AX]
        fstp dword ptr [esp + POLY_EDGE_AZ]
        mov ebp, dword ptr [esp + POLY_COUNT]
        mov edi, esi
        shl ebp, 2
polygon_b_edge:
        inc ebx
        mov eax, dword ptr [esp + POLY_COUNT_B]
        mov ecx, ebx
        cmp ebx, eax
        jl polygon_b_next_ready
        xor ecx, ecx
polygon_b_next_ready:
        /* First two signed cross products. Preserve binary32 differences and
         * binary64 arguments, then consume real ST0 returns through FTOL. */
        fld dword ptr [esp + POLY_AX]
        fld dword ptr [esp + POLY_AZ]
        fld dword ptr [esp + POLY_AX]
        fld dword ptr [esp + POLY_AZ]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + POLY_POINT_Z]
        mov dword ptr [esp + POLY_CX], eax
        mov dword ptr [esp + POLY_CZ], edx
        fxch st(2)
        fsub dword ptr [esp + POLY_CZ]
        fxch st(3)
        fsub dword ptr [esp + POLY_CX]
        mov eax, dword ptr [esi + ecx * POLY_POINT]
        sub esp, 8
        fxch st(3)
        fstp dword ptr [esp + POLY_Z + 8]
        fld dword ptr [esp + POLY_Z + 8]
        fmul dword ptr [esp + POLY_EDGE_AX + 8]
        fxch st(3)
        fstp dword ptr [esp + POLY_AB_X + 8]
        fld dword ptr [esp + POLY_AB_X + 8]
        fmul dword ptr [esp + POLY_EDGE_AZ + 8]
        mov ecx, dword ptr [esi + ecx * POLY_POINT + POLY_POINT_Z]
        mov dword ptr [esp + POLY_EDGE + 8], eax
        fxch st(1)
        fsub dword ptr [esp + POLY_EDGE + 8]
        mov dword ptr [esp + POLY_X + 8], ecx
        fxch st(2)
        fsub dword ptr [esp + POLY_X + 8]
        fxch st(2)
        fstp dword ptr [esp + POLY_DX + 8]
        fxch st(1)
        fstp dword ptr [esp + POLY_DZ + 8]
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Math_SignDouble
        add esp, 8
        call _ftol
        fld dword ptr [esp + POLY_DZ]
        fmul dword ptr [esp + POLY_EDGE_AX]
        fld dword ptr [esp + POLY_DX]
        fmul dword ptr [esp + POLY_EDGE_AZ]
        mov dword ptr [esp + POLY_SIDE], eax
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Math_SignDouble
        add esp, 8
        call _ftol
        cmp dword ptr [esp + POLY_SIDE], eax
        je polygon_advance_b
        /* The second edge's two cross products retain extended differences
         * where the original has no spill, then round the saved differences. */
        fld dword ptr [esp + POLY_CX]
        fsub dword ptr [esp + POLY_EDGE]
        fld dword ptr [esp + POLY_CZ]
        fsub dword ptr [esp + POLY_X]
        fld dword ptr [esp + POLY_CX]
        fsub dword ptr [esp + POLY_AX]
        fxch st(2)
        fstp dword ptr [esp + POLY_BX]
        fstp dword ptr [esp + POLY_EDGE]
        fmul dword ptr [esp + POLY_EDGE]
        fld dword ptr [esp + POLY_CZ]
        fsub dword ptr [esp + POLY_AZ]
        fld dword ptr [esp + POLY_CX]
        fsub dword ptr [esp + POLY_TO_AX]
        fxch st(1)
        fmul dword ptr [esp + POLY_BX]
        fld dword ptr [esp + POLY_CZ]
        fsub dword ptr [esp + POLY_TO_AZ]
        fxch st(2)
        fstp dword ptr [esp + POLY_DX]
        fxch st(1)
        fstp dword ptr [esp + POLY_DZ]
        fsubrp st(1), st(0)
        sub esp, 8
        fstp qword ptr [esp]
        call Math_SignDouble
        add esp, 8
        call _ftol
        fld dword ptr [esp + POLY_DZ]
        fmul dword ptr [esp + POLY_BX]
        fld dword ptr [esp + POLY_DX]
        fmul dword ptr [esp + POLY_EDGE]
        mov dword ptr [esp + POLY_SIDE], eax
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Math_SignDouble
        add esp, 8
        call _ftol
        cmp dword ptr [esp + POLY_SIDE], eax
        je polygon_advance_b
        /* Rounded edge products feed ordered zero/unordered denominator tests.
         * Compute both point coordinates before rejecting a ninth contact. */
        mov eax, dword ptr [esp + POLY_EDGE]
        mov ecx, dword ptr [esp + POLY_EDGE_AX]
        mov dword ptr [esp + POLY_SIDE], eax
        mov dword ptr [esp + POLY_X], ecx
        fld dword ptr [esp + POLY_SIDE]
        fmul dword ptr [esp + POLY_X]
        mov eax, dword ptr [esp + POLY_BX]
        mov ecx, dword ptr [esp + POLY_EDGE_AZ]
        mov dword ptr [esp + POLY_EDGE], eax
        mov dword ptr [esp + POLY_BX], ecx
        fld dword ptr [esp + POLY_EDGE]
        fmul dword ptr [esp + POLY_BX]
        fxch st(1)
        fstp dword ptr [esp + POLY_PRODUCT_A]
        fstp dword ptr [esp + POLY_PRODUCT_B]
        mov edx, dword ptr [esp + POLY_PRODUCT_A]
        mov dword ptr [esp + POLY_DX], edx
        mov edx, dword ptr [esp + POLY_PRODUCT_B]
        fld dword ptr [esp + POLY_DX]
        mov dword ptr [esp + POLY_DZ], edx
        fsub dword ptr [esp + POLY_DZ]
        fcom g_raceCollisionParallelZero
        fstp dword ptr [esp + POLY_DENOM]
        fnstsw ax
        test ah, 040h
        jnz polygon_advance_b
        fld dword ptr [esp + POLY_Z]
        fmul dword ptr [esp + POLY_EDGE]
        fld dword ptr [esp + POLY_AX]
        fmul dword ptr [esp + POLY_PRODUCT_B]
        fld dword ptr [esp + POLY_CX]
        fmul dword ptr [esp + POLY_PRODUCT_A]
        fld dword ptr [esp + POLY_DZ]
        fsub dword ptr [esp + POLY_DX]
        fxch st(3)
        fmul dword ptr [esp + POLY_X]
        fsubrp st(2), st(0)
        faddp st(1), st(0)
        fdiv dword ptr [esp + POLY_DENOM]
        fstp dword ptr [esp + POLY_X]
        fcom g_raceCollisionParallelZero
        fstp dword ptr [esp + POLY_DENOM]
        fnstsw ax
        test ah, 040h
        jnz polygon_advance_b
        fld dword ptr [esp + POLY_AB_X]
        fmul dword ptr [esp + POLY_SIDE]
        fld dword ptr [esp + POLY_AZ]
        fmul dword ptr [esp + POLY_PRODUCT_A]
        fld dword ptr [esp + POLY_CZ]
        fmul dword ptr [esp + POLY_PRODUCT_B]
        fxch st(2)
        fmul dword ptr [esp + POLY_BX]
        cmp ebp, POLY_LIMIT
        fsubrp st(1), st(0)
        faddp st(1), st(0)
        fdiv dword ptr [esp + POLY_DENOM]
        fstp dword ptr [esp + POLY_Z]
        jge polygon_overflow
        mov eax, dword ptr [esp + POLY_X]
        mov ecx, dword ptr [esp + POLY_Z]
        mov dword ptr g_raceCollisionContactX[ebp], eax
        mov dword ptr g_raceCollisionContactZ[ebp], ecx
        add ebp, POLY_WORD
        mov edx, dword ptr [esp + POLY_COUNT]
        inc edx
        mov dword ptr [esp + POLY_COUNT], edx
polygon_advance_b:
        add edi, POLY_POINT
        mov eax, dword ptr [esp + POLY_COUNT_B]
        cmp ebx, eax
        jl polygon_b_edge
polygon_advance_a:
        mov eax, dword ptr [esp + POLY_CURSOR]
        mov ecx, dword ptr [esp + POLY_INDEX]
        add eax, POLY_POINT
        mov ebx, dword ptr [esp + POLY_COUNT_A]
        mov dword ptr [esp + POLY_CURSOR], eax
        cmp ecx, ebx
        jl polygon_a_edge
polygon_finish_edges:
        mov eax, dword ptr [esp + POLY_COUNT]
        cmp eax, 1
        jge polygon_centroid
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLY_FRAME
        ret
polygon_overflow:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLY_FRAME
        ret
    }
    /* Keep X/Z accumulators extended through the entire traversal. Round once
     * to binary32, divide by the integer contact count, then publish X followed Z. */
    __asm {
polygon_centroid:
        xor ecx, ecx
        mov eax, dword ptr [esp + POLY_COUNT]
        mov dword ptr [esp + POLY_X], ecx
        mov dword ptr [esp + POLY_Z], ecx
        cmp eax, ecx
        jle polygon_sum_done
        fld dword ptr [esp + POLY_X]
        fld dword ptr [esp + POLY_Z]
polygon_sum:
        fld dword ptr g_raceCollisionContactX[ecx]
        faddp st(2), st(0)
        fadd dword ptr g_raceCollisionContactZ[ecx]
        add ecx, POLY_WORD
        dec eax
        jnz polygon_sum
        fstp dword ptr [esp + POLY_Z]
        fstp dword ptr [esp + POLY_X]
polygon_sum_done:
        fild dword ptr [esp + POLY_COUNT]
        fld dword ptr [esp + POLY_X]
        mov eax, dword ptr [esp + POLY_COUNT]
        xor ebx, ebx
        fdiv st(0), st(1)
        mov dword ptr [esp + POLY_X], ebx
        xor edi, edi
        mov esi, eax
        sub esi, 2
        fstp g_raceCollisionCenterX
        fdivr dword ptr [esp + POLY_Z]
        fstp g_raceCollisionCenterZ
        js polygon_yaw
        lea ecx, [eax - 1]
polygon_pair_a:
        mov ebp, edi
        cmp edi, ecx
        jg polygon_pair_advance_a
        mov edx, ebx
polygon_pair_b:
        fld dword ptr g_raceCollisionContactX[ebx]
        fsub dword ptr g_raceCollisionContactX[edx]
        fld dword ptr g_raceCollisionContactZ[ebx]
        fsub dword ptr g_raceCollisionContactZ[edx]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fcom dword ptr [esp + POLY_X]
        fstp dword ptr [esp + POLY_EDGE]
        fnstsw ax
        test ah, 041h
        jnz polygon_pair_advance_b
        mov eax, dword ptr [esp + POLY_EDGE]
        mov dword ptr [esp + POLY_FAR_A], edi
        mov dword ptr [esp + POLY_X], eax
        mov dword ptr [esp + POLY_FAR_B], ebp
polygon_pair_advance_b:
        add edx, POLY_WORD
        inc ebp
        cmp ecx, ebp
        jge polygon_pair_b
polygon_pair_advance_a:
        add ebx, POLY_WORD
        inc edi
        cmp edi, esi
        jle polygon_pair_a
polygon_yaw:
        mov eax, dword ptr [esp + POLY_FAR_A]
        mov ecx, dword ptr [esp + POLY_FAR_B]
        fld dword ptr g_raceCollisionContactZ[eax * 4]
        fsub dword ptr g_raceCollisionContactZ[ecx * 4]
        fld dword ptr g_raceCollisionContactX[eax * 4]
        fsub dword ptr g_raceCollisionContactX[ecx * 4]
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        fpatan
        pop ebx
        add esp, POLY_FRAME
        fstp g_raceCollisionAngle
        ret
    }
}

/* @original Race_CollisionFloatSignBits (IGN_WIN.EXE @ 0x00429A10, original source unknown)
 * @fidelity EXACT
 * The callers push rounded binary32 encodings. Both zero encodings return zero;
 * all other words are classified by sign bit, including either NaN sign.
 * The float parameter retains that four-byte cdecl encoding. The pinned VC4.2
 * fast float predicates compile to the original integer tests, including their
 * NaN-sign behavior; portable ordered floating-point semantics would differ.
 */
/* See docs/ghidra/windows_race_collision_impulse.md for caller/type evidence
 * and complete-owner C controls. No floating-to-integer conversion is used. */
typedef char RaceCollisionSignWord4[(sizeof(uint32_t) == 4 && sizeof(float) == 4) ? 1 : -1];
typedef char RaceCollisionSignPointer4[(sizeof(void *) == 4) ? 1 : -1];
int Race_CollisionFloatSignBits(float val)
{
    if (val < 0.0f) {
        return -1;
    }
    if (val > 0.0f) {
        return 1;
    }
    return 0;
}

/* Borrowed consumed packet, not a recovered allocation size. */
#pragma pack(push, 4)
typedef struct RaceCollisionImpulseBody {
    double position[2];
    double velocity[2];
    double angular_velocity;
    float mass;
    float inertia;
    float impact;
} RaceCollisionImpulseBody;
#pragma pack(pop)
typedef char RaceCollisionImpulseBody52[(sizeof(RaceCollisionImpulseBody) == 52) ? 1 : -1];
typedef char RaceCollisionImpulseVelocity16[(offsetof(RaceCollisionImpulseBody, velocity) == 16) ? 1 : -1];
typedef char RaceCollisionImpulseAngular32[(offsetof(RaceCollisionImpulseBody, angular_velocity) == 32) ? 1 : -1];
typedef char RaceCollisionImpulseMass40[(offsetof(RaceCollisionImpulseBody, mass) == 40) ? 1 : -1];
typedef char RaceCollisionImpulseInertia44[(offsetof(RaceCollisionImpulseBody, inertia) == 44) ? 1 : -1];
typedef char RaceCollisionImpulseImpact48[(offsetof(RaceCollisionImpulseBody, impact) == 48) ? 1 : -1];
extern const volatile double g_raceImpulseOne;
extern const volatile double g_raceImpulseRestitution;

/* Each local slot has an authenticated lifetime; unions expose reused spill
 * roles without allocating duplicate state or rounding an extended live value. */
typedef union RaceImpulseWork {
    double wide;
    float single;
    int32_t integer;
} RaceImpulseWork;
typedef struct RaceImpulseFrame {
    RaceImpulseWork work;
    float angle_a;
    float angle_b;
    double distance_a;
    RaceImpulseWork distance_b_or_mass_sum;
    float contact_vx_b;
    float contact_vz_b;
    float contact_vx_a;
    float contact_vz_a;
    float radius_a;
    float radius_b;
    RaceImpulseWork cos_a_or_impulse_a;
    double sin_a;
    double sin_b;
    double cos_b;
} RaceImpulseFrame;
typedef char RaceImpulseFrame88[(sizeof(RaceImpulseFrame) == 88) ? 1 : -1];
typedef char RaceImpulseAngles8[(offsetof(RaceImpulseFrame, angle_a) == 8 &&
    offsetof(RaceImpulseFrame, angle_b) == 12) ? 1 : -1];
typedef char RaceImpulseVelocities32[(offsetof(RaceImpulseFrame, contact_vx_b) == 32 &&
    offsetof(RaceImpulseFrame, contact_vx_a) == 40) ? 1 : -1];
typedef char RaceImpulseCosB80[(offsetof(RaceImpulseFrame, cos_b) == 80) ? 1 : -1];

/* @original sub_004292C0 (IGN_WIN.EXE @ 0x004292C0, original source unknown)
 * @fidelity EXACT
 * Hardware x87/ABI exception after the C formulation changes packet results,
 * access order and physical FP state. Keep selected spills, extended live
 * values across real calls, ordinary cdecl frame and partial publication faults.
 * See docs/ghidra/windows_race_collision_impulse_body.md.
 */
__declspec(naked)
int sub_004292C0(volatile RaceCollisionImpulseBody *a, volatile RaceCollisionImpulseBody *b)
{
    enum {
        IMP_FRAME = sizeof(RaceImpulseFrame),
        IMP_SAVED = 3 * sizeof(uint32_t),
        IMP_A = IMP_FRAME + IMP_SAVED + sizeof(void *),
        IMP_B = IMP_A + sizeof(void *),
        IMP_X = offsetof(RaceCollisionImpulseBody, position),
        IMP_Z = offsetof(RaceCollisionImpulseBody, position) + sizeof(double),
        IMP_VX = offsetof(RaceCollisionImpulseBody, velocity),
        IMP_VZ = offsetof(RaceCollisionImpulseBody, velocity) + sizeof(double),
        IMP_ANGULAR = offsetof(RaceCollisionImpulseBody, angular_velocity),
        IMP_MASS = offsetof(RaceCollisionImpulseBody, mass),
        IMP_INERTIA = offsetof(RaceCollisionImpulseBody, inertia),
        IMP_IMPACT = offsetof(RaceCollisionImpulseBody, impact),
        IMP_WORK = IMP_SAVED + offsetof(RaceImpulseFrame, work),
        IMP_ANGLE_A = IMP_SAVED + offsetof(RaceImpulseFrame, angle_a),
        IMP_ANGLE_B = IMP_SAVED + offsetof(RaceImpulseFrame, angle_b),
        IMP_DISTANCE_A = IMP_SAVED + offsetof(RaceImpulseFrame, distance_a),
        IMP_DISTANCE_B = IMP_SAVED + offsetof(RaceImpulseFrame, distance_b_or_mass_sum),
        IMP_VBX = IMP_SAVED + offsetof(RaceImpulseFrame, contact_vx_b),
        IMP_VBZ = IMP_SAVED + offsetof(RaceImpulseFrame, contact_vz_b),
        IMP_VAX = IMP_SAVED + offsetof(RaceImpulseFrame, contact_vx_a),
        IMP_VAZ = IMP_SAVED + offsetof(RaceImpulseFrame, contact_vz_a),
        IMP_RADIUS_A = IMP_SAVED + offsetof(RaceImpulseFrame, radius_a),
        IMP_RADIUS_B = IMP_SAVED + offsetof(RaceImpulseFrame, radius_b),
        IMP_COS_A = IMP_SAVED + offsetof(RaceImpulseFrame, cos_a_or_impulse_a),
        IMP_SIN_A = IMP_SAVED + offsetof(RaceImpulseFrame, sin_a),
        IMP_SIN_B = IMP_SAVED + offsetof(RaceImpulseFrame, sin_b),
        IMP_COS_B = IMP_SAVED + offsetof(RaceImpulseFrame, cos_b)
    };
    /* Contact A geometry: load shared center before allocating the local frame.
     * Keep coordinate differences extended; round angle/radius to binary32 and
     * the first normal projection to binary64 before the raw-float sign call. */
    __asm {
        fld g_raceCollisionCenterX
        fld g_raceCollisionCenterZ
        sub esp, IMP_FRAME
        push ebx
        push esi
        push edi
        mov edi, dword ptr [esp + IMP_A]
        fsub qword ptr [edi + IMP_Z]
        fxch st(1)
        fsub qword ptr [edi + IMP_X]
        fld st(1)
        fld st(1)
        fxch st(2)
        fmul st(0), st(0)
        fld st(1)
        fld st(3)
        fpatan
        fstp dword ptr [esp + IMP_ANGLE_A]
        fld st(3)
        fmul st(0), st(4)
        fld g_raceCollisionAngle
        fcos
        fxch st(1)
        faddp st(2), st(0)
        fmulp st(2), st(0)
        fsqrt
        sub esp, 4
        fstp dword ptr [esp + IMP_RADIUS_A + 4]
        fstp qword ptr [esp + IMP_WORK + 4]
        fld g_raceCollisionAngle
        fsin
        fmul st(0), st(1)
        fxch st(2)
        fstp st(0)
        fstp st(0)
        fsubr qword ptr [esp + IMP_WORK + 4]
        fstp dword ptr [esp]
        call Race_CollisionFloatSignBits
    }
    /* Contact B geometry, then both contact velocities. Retain rounded sin/cos
     * cells for later denominators without forcing their live twins to round. */
    __asm {
        fld g_raceCollisionCenterX
        fld g_raceCollisionCenterZ
        mov ebx, dword ptr [esp + IMP_B + 4]
        add esp, 4
        mov esi, eax
        fsub qword ptr [ebx + IMP_Z]
        fxch st(1)
        fsub qword ptr [ebx + IMP_X]
        fld st(1)
        fxch st(2)
        fmul st(0), st(0)
        fld st(1)
        fxch st(2)
        fmul st(0), st(0)
        fxch st(3)
        fxch st(1)
        fxch st(2)
        fpatan
        fstp dword ptr [esp + IMP_ANGLE_B]
        faddp st(1), st(0)
        fld dword ptr [esp + IMP_ANGLE_A]
        fsin
        fstp qword ptr [esp + IMP_SIN_A]
        fsqrt
        fstp dword ptr [esp + IMP_RADIUS_B]
        fld dword ptr [esp + IMP_RADIUS_A]
        fld qword ptr [edi + IMP_ANGULAR]
        fmul qword ptr [esp + IMP_SIN_A]
        fxch st(1)
        fstp qword ptr [esp + IMP_DISTANCE_A]
        fmul qword ptr [esp + IMP_DISTANCE_A]
        fld dword ptr [esp + IMP_ANGLE_A]
        fcos
        fxch st(1)
        fsubr qword ptr [edi + IMP_VX]
        fxch st(1)
        fst qword ptr [esp + IMP_COS_A]
        fmul qword ptr [edi + IMP_ANGULAR]
        fld dword ptr [esp + IMP_ANGLE_B]
        fsin
        fxch st(1)
        fmul qword ptr [esp + IMP_DISTANCE_A]
        fxch st(2)
        fstp dword ptr [esp + IMP_VAX]
        fstp qword ptr [esp + IMP_SIN_B]
        fadd qword ptr [edi + IMP_VZ]
        fld dword ptr [esp + IMP_RADIUS_B]
        fld qword ptr [ebx + IMP_ANGULAR]
        fmul qword ptr [esp + IMP_SIN_B]
        fxch st(2)
        fstp dword ptr [esp + IMP_VAZ]
        fstp qword ptr [esp + IMP_DISTANCE_B]
        fmul qword ptr [esp + IMP_DISTANCE_B]
        fld dword ptr [esp + IMP_ANGLE_B]
        fcos
        fxch st(1)
        fsubr qword ptr [ebx + IMP_VX]
        fxch st(1)
        fst qword ptr [esp + IMP_COS_B]
        fmul qword ptr [ebx + IMP_ANGULAR]
        fld dword ptr [esp + IMP_VAX]
        fxch st(2)
        fstp dword ptr [esp + IMP_VBX]
        fmul qword ptr [esp + IMP_DISTANCE_B]
        fxch st(1)
        fsub dword ptr [esp + IMP_VBX]
        fld dword ptr [esp + IMP_VAZ]
        fxch st(2)
        fadd qword ptr [ebx + IMP_VZ]
        fld g_raceCollisionAngle
        fcos
        fxch st(1)
        fstp dword ptr [esp + IMP_VBZ]
        fld g_raceCollisionAngle
        fxch st(3)
        fsub dword ptr [esp + IMP_VBZ]
        fxch st(3)
        fsin
        sub esp, 4
        fxch st(1)
        fmulp st(3), st(0)
        fmulp st(1), st(0)
        fxch st(1)
        fstp qword ptr [esp + IMP_WORK + 4]
        fsubr qword ptr [esp + IMP_WORK + 4]
        fstp dword ptr [esp]
        call Race_CollisionFloatSignBits
        add esp, 4
        cmp esi, eax
        je impulse_apply
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, IMP_FRAME
        ret
    }
    /* Retain the extended relative impact under FTOL's consumed ST0. The
     * integer absolute-value wraps INT_MIN. Publish A then B before reading
     * masses/inertias, preserving aliased packets and partial faults. */
    __asm {
impulse_apply:
        fld g_raceCollisionAngle
        fsin
        fld g_raceCollisionAngle
        fcos
        fld dword ptr [esp + IMP_VBX]
        fmul st(0), st(2)
        fld dword ptr [esp + IMP_VBZ]
        fmul st(0), st(2)
        fld dword ptr [esp + IMP_VAX]
        fmul st(0), st(4)
        fxch st(1)
        fsubp st(2), st(0)
        fld dword ptr [esp + IMP_VAZ]
        fmul st(0), st(3)
        fsubp st(1), st(0)
        fsubr st(0), st(1)
        fst st(1)
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + IMP_WORK], eax
        fild dword ptr [esp + IMP_WORK]
        fst dword ptr [edi + IMP_IMPACT]
        fstp dword ptr [ebx + IMP_IMPACT]
        fld g_raceCollisionAngle
        fsub dword ptr [esp + IMP_ANGLE_A]
        fld g_raceCollisionAngle
        fsub dword ptr [esp + IMP_ANGLE_B]
        fxch st(1)
        fcos
        fdiv dword ptr [edi + IMP_INERTIA]
        fmul dword ptr [edi + IMP_MASS]
        fxch st(1)
        fcos
        fxch st(1)
        fmul qword ptr [esp + IMP_DISTANCE_A]
        fxch st(1)
        fdiv dword ptr [ebx + IMP_INERTIA]
        fmul dword ptr [ebx + IMP_MASS]
        fld dword ptr [ebx + IMP_MASS]
        fadd dword ptr [edi + IMP_MASS]
        fxch st(1)
        fmul qword ptr [esp + IMP_DISTANCE_B]
        fld g_raceCollisionAngle
        fsin
        fstp qword ptr [esp + IMP_WORK]
        fxch st(1)
        fstp dword ptr [esp + IMP_DISTANCE_B]
        fld g_raceCollisionAngle
        fcos
        fstp qword ptr [esp + IMP_DISTANCE_A]
        fld qword ptr [esp + IMP_SIN_A]
        fmul qword ptr [esp + IMP_WORK]
        fld qword ptr [esp + IMP_COS_A]
        fmul qword ptr [esp + IMP_DISTANCE_A]
        faddp st(1), st(0)
        fld dword ptr [esp + IMP_RADIUS_A]
        fmul st(0), st(3)
        fmulp st(1), st(0)
        fld dword ptr [ebx + IMP_MASS]
        fdiv dword ptr [esp + IMP_DISTANCE_B]
        fmul st(0), st(4)
        fxch st(1)
        fadd g_raceImpulseOne
        fxch st(1)
        fmul g_raceImpulseRestitution
        fdivrp st(1), st(0)
        fstp dword ptr [esp + IMP_COS_A]
    }
    /* B's impulse remains extended while A angular and X/Z updates are
     * published. Spill B only for its final two linear-velocity operations. */
    __asm {
        fld qword ptr [esp + IMP_WORK]
        fmul qword ptr [esp + IMP_SIN_B]
        fld qword ptr [esp + IMP_DISTANCE_A]
        fmul qword ptr [esp + IMP_COS_B]
        faddp st(1), st(0)
        fld dword ptr [esp + IMP_RADIUS_B]
        fmul st(0), st(2)
        fmulp st(1), st(0)
        fld dword ptr [edi + IMP_MASS]
        fxch st(3)
        fmul dword ptr [esp + IMP_COS_A]
        fxch st(1)
        fadd g_raceImpulseOne
        fxch st(3)
        fdiv dword ptr [esp + IMP_DISTANCE_B]
        fmul st(0), st(4)
        fxch st(1)
        fadd qword ptr [edi + IMP_ANGULAR]
        fxch st(1)
        fmul g_raceImpulseRestitution
        fdivrp st(3), st(0)
        fstp qword ptr [edi + IMP_ANGULAR]
        fld dword ptr [esp + IMP_COS_A]
        fld g_raceCollisionAngle
        fsin
        fmul st(0), st(1)
        fsubr qword ptr [edi + IMP_VX]
        fxch st(2)
        fmul st(0), st(3)
        fxch st(2)
        fstp qword ptr [edi + IMP_VX]
        fld g_raceCollisionAngle
        fcos
        fmulp st(1), st(0)
        fxch st(2)
        fstp qword ptr [esp + IMP_WORK]
        fxch st(1)
        fadd qword ptr [edi + IMP_VZ]
        fstp qword ptr [edi + IMP_VZ]
        fsubr qword ptr [ebx + IMP_ANGULAR]
        fstp qword ptr [ebx + IMP_ANGULAR]
        fld g_raceCollisionAngle
        fsin
        fmul qword ptr [esp + IMP_WORK]
        fadd qword ptr [ebx + IMP_VX]
        mov eax, 1
        fxch st(1)
        fstp st(0)
        fstp qword ptr [ebx + IMP_VX]
        fstp st(0)
        fstp st(0)
        fld g_raceCollisionAngle
        fcos
        fmul qword ptr [esp + IMP_WORK]
        fsubr qword ptr [ebx + IMP_VZ]
        fstp qword ptr [ebx + IMP_VZ]
        pop edi
        pop esi
        pop ebx
        add esp, IMP_FRAME
        ret
    }
}

const volatile double g_raceWreckRise = 4.0; /* VA0047A2C8 */
const volatile double g_raceWreckFall = 10.0; /* VA0047A2D0 */
const volatile double g_raceWreckPitch = 0.2; /* VA0047A2D8 */
const volatile double g_raceWreckRoll = 0.25; /* VA0047A2E0 */
const volatile double g_raceWreckTrigger = 1.0; /* VA0047A2E8 */
const volatile double g_raceWreckAngleRange = 359.0; /* VA0047A2F0 */
const volatile double g_raceWreckFixedScale = 1024.0; /* VA0047A2F8 */
const volatile double g_raceWreckHalfPi = 1.5707963267949; /* VA0047A300 */
const volatile double g_raceWreckZero = 0.0; /* VA0047A308 */
const volatile double g_raceWreckFullTurn = 6.2831853071796; /* VA0047A310 */
const volatile double g_raceWreckPhaseScale = 0.025; /* VA0047A318 */
const volatile double g_raceWreckPi = 3.1415926535898; /* VA0047A320 */
const volatile double g_raceWreckNegativePi = -3.1415926535898; /* VA0047A328 */
const volatile double g_raceWreckSeparation = 120.0; /* VA0047A330 */
#define WRECK_RACER() ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset))
#define WRECK_WORD(p, n) (*(volatile int32_t *)((uint8_t *)(p) + (n)))
#define WRECK_ADD(a,b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define WRECK_SUB(a,b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)))
#define WRECK_DESCRIPTOR(base, off) ((volatile LisaObjectDescriptor *)((uint32_t)(base) + (off)))
#define WRECK_ROAD_ANGLE() \
    __asm { mov ecx, angle_address } \
    __asm { fld qword ptr [ecx] } \
    __asm { fsub g_raceWreckHalfPi } \
    __asm { fcom g_raceWreckZero }
#define WRECK_SAVE_ROAD_ANGLE() \
    __asm { fstp angle.value } \
    __asm { fnstsw status }
#define WRECK_ADD_TURN() \
    __asm { fld angle.value } \
    __asm { fadd g_raceWreckFullTurn } \
    __asm { fstp angle.value }
#define WRECK_EASE() \
    __asm { lea eax, fraction } \
    __asm { push dword ptr [eax + 4] } \
    __asm { push dword ptr [eax] } \
    __asm { call sub_004358E0 } \
    __asm { add esp, 8 }
/* @original sub_00432040 (IGN_WIN.EXE @ 0x00432040, original source unknown)
 * @fidelity EXACT
 * Complete crash timeline; selected x87 expressions retain native live precision.
 */
void sub_00432040(SceneryParticle *particle, int32_t slot)
{
    volatile SceneryParticle *p = particle;
    volatile uint8_t *racer, *other, *vertices, *polygon, *road, *angle_address, *reverse_address;
    /* VC4.2 otherwise delays the MSH-base read past the guarded PLC z read. */
    volatile uint8_t * volatile mesh;
    volatile RaceMovingPlacementView *placement;
    volatile LisaObjectDescriptor *descriptor;
    SoundVoice *voice;
    uint32_t racer_offset, descriptor_offset, wheel_offset, model_offset;
    int32_t x, y, z, index, age, lifetime, i, temporary, sound_x, sound_z;
    int32_t node, magnitude, section, skipped, sum_x, sum_y, sum_z, count;
    int32_t base_x, base_y, base_z, polygons, a, b, c, vx, vz, mean_x, mean_y, mean_z, blocked;
    RaceMovingDouble angle, target_angle, alternate_angle, step, fraction;
    unsigned short status;

    sum_x = 0; sum_z = 0; count = 0; sum_y = 0;
    x = p->pos_x; y = p->pos_y; z = p->pos_z;
    index = p->vel_x; age = p->vel_y; lifetime = p->vel_z;
    racer_offset = (uint32_t)index * 0x484cu;
    racer = WRECK_RACER(); WRECK_WORD(racer,0x534) = 0; WRECK_WORD(racer,0x538) = 0x40590000;
    racer = WRECK_RACER(); WRECK_WORD(racer,0x53c) = 0;
    descriptor_offset = (uint32_t)index * 32u; wheel_offset = (uint32_t)index * 128u;
    if (age == 0) {
        racer = WRECK_RACER(); temporary = WRECK_WORD(racer,4); WRECK_WORD(racer,0x388) = temporary; temporary = WRECK_WORD(racer,0); WRECK_WORD(racer,0x384) = temporary;
        racer = WRECK_RACER(); temporary = WRECK_WORD(racer,12); WRECK_WORD(racer,0x390) = temporary; temporary = WRECK_WORD(racer,8); WRECK_WORD(racer,0x38c) = temporary;
        racer = WRECK_RACER(); temporary = WRECK_WORD(racer,20); WRECK_WORD(racer,0x398) = temporary; temporary = WRECK_WORD(racer,16); WRECK_WORD(racer,0x394) = temporary;
        racer = WRECK_RACER(); temporary = WRECK_WORD(racer,0xfc); WRECK_WORD(racer,0x380) = temporary; temporary = WRECK_WORD(racer,0xf8); WRECK_WORD(racer,0x37c) = temporary;
        racer = WRECK_RACER(); WRECK_WORD(racer,0x270) = 1;
        racer = WRECK_RACER();
        if (WRECK_WORD(racer,0x298) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)WRECK_WORD(racer,0x99c));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            WRECK_WORD(racer,0x298) = 0;
        }
        racer = WRECK_RACER();
        if (WRECK_WORD(racer,0x29c) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)WRECK_WORD(racer,0x9a0));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            WRECK_WORD(racer,0x29c) = 0;
        }
    }
    if (age <= 30) {
        temporary = WRECK_SUB(30,age);
        if (temporary > 10) temporary = 10;
        racer = WRECK_RACER();
        __asm { fild temporary }
        __asm { fst step.value }
        __asm { mov ecx, racer }
        __asm { fadd qword ptr [ecx + 0x384] }
        __asm { fstp qword ptr [ecx + 0x384] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0x394] }
        __asm { fadd step.value }
        __asm { fstp qword ptr [ecx + 0x394] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx] }
        __asm { fadd step.value }
        __asm { fstp qword ptr [ecx] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 8] }
        if (age < 10) { __asm { fadd g_raceWreckRise } }
        else { __asm { fsub g_raceWreckFall } }
        __asm { mov ecx, racer }
        __asm { fstp qword ptr [ecx + 8] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 16] }
        __asm { fadd step.value }
        __asm { fstp qword ptr [ecx + 16] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0x108] }
        __asm { fadd g_raceWreckPitch }
        __asm { fstp qword ptr [ecx + 0x108] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0x110] }
        __asm { fadd g_raceWreckRoll }
        __asm { fstp qword ptr [ecx + 0x110] }
        __asm { call Random_GetUnitFloat }
        __asm { fcomp g_raceWreckTrigger }
        __asm { fnstsw status }
        if (status & 0x4000) {
            racer = WRECK_RACER();
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx + 16] }
            __asm { call _ftol }
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx] }
            __asm { push eax }
            __asm { fild dword ptr [esp] }
            __asm { fstp dword ptr [esp] }
            __asm { call _ftol }
            __asm { push eax }
            __asm { fild dword ptr [esp] }
            __asm { push 0 }
            __asm { push 22000 }
            __asm { push 0x10000 }
            __asm { push 0 }
            __asm { push 1 }
            __asm { push 2 }
            __asm { fstp dword ptr [esp + 24] }
            __asm { push 0 }
            __asm { call Race_PlaySpatialSound }
            __asm { add esp, 36 }
        }
        if (age == 30) {
            descriptor = WRECK_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
            if (descriptor->runtime_state != 0 && g_raceObjectUpdateSuppression54F930 == 0) sub_00447150((uint8_t *)descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset);
            if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
            if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
            if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
            if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset);
            if (descriptor->runtime_state != 0 && g_raceObjectUpdateSuppression54F930 == 0) sub_00447150((uint8_t *)descriptor);
            if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
                descriptor = WRECK_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
                if (descriptor->runtime_state != 0) sub_00447150((uint8_t *)descriptor);
            }
        }
    }
    if (WRECK_SUB(lifetime,age) == 20) {
        i = 10;
        do {
            g_raceParticleScratch.type = 11; g_raceParticleScratch.pos_x = index; g_raceParticleScratch.pos_y = 0;
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceWreckAngleRange }
            __asm { fmul g_raceWreckFixedScale }
            g_raceParticleScratch.pos_z = (int32_t)_ftol();
            __asm { call Random_GetUnitFloat }
            __asm { fmul g_raceWreckAngleRange }
            __asm { fmul g_raceWreckFixedScale }
            g_raceParticleScratch.vel_x = (int32_t)_ftol();
            g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_z = 0;
            g_raceParticleScratch.drag = 0x2800; g_raceParticleScratch.field_24 = 60; g_raceParticleScratch.gravity = 0;
            sub_00434380((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 16] }
        __asm { call _ftol }
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx] }
        __asm { push eax }
        __asm { fild dword ptr [esp] }
        __asm { fstp dword ptr [esp] }
        __asm { call _ftol }
        __asm { push eax }
        __asm { fild dword ptr [esp] }
        __asm { push 0 }
        __asm { push 0 }
        __asm { push 0xe000 }
        __asm { push 0 }
        __asm { push 3 }
        __asm { push 4 }
        __asm { fstp dword ptr [esp + 24] }
        __asm { push 0 }
        __asm { call Race_PlaySpatialSound }
        __asm { add esp, 36 }
    }
    if (age > WRECK_SUB(lifetime,40)) {
        racer = WRECK_RACER(); /* Retained through the first easing call. */
        node = WRECK_WORD(racer,0x364);
        temporary = node >> 31;
        magnitude = WRECK_SUB((uint32_t)node ^ (uint32_t)temporary,temporary);
        temporary = *(volatile int32_t *)&g_TrackSplineCount;
        if (WRECK_ADD(magnitude,2) < temporary) {
            if (node >= 0) {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                angle_address = road + 52;
                WRECK_ROAD_ANGLE();
                section = WRECK_WORD(road,48);
                WRECK_SAVE_ROAD_ANGLE();
                if (status & 0x100) { WRECK_ADD_TURN(); }
            } else {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)magnitude * 24u);
                angle_address = road + 64; reverse_address = road + 60;
                WRECK_ROAD_ANGLE();
                section = WRECK_WORD(reverse_address,0);
                WRECK_SAVE_ROAD_ANGLE();
                if (status & 0x100) { WRECK_ADD_TURN(); }
                if (section == 10000) {
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                    angle_address = road + 52;
                    WRECK_ROAD_ANGLE();
                    section = WRECK_WORD(road,48);
                    WRECK_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { WRECK_ADD_TURN(); }
                }
                if (section == -2) {
                    skipped = 0;
                    do {
                        section = WRECK_WORD(reverse_address,24);
                        reverse_address += 24;
                        ++skipped;
                    } while (section == -2);
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)WRECK_ADD(magnitude,skipped) * 24u);
                    angle_address = road + 52;
                    WRECK_ROAD_ANGLE();
                    section = WRECK_WORD(road,48);
                    WRECK_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { WRECK_ADD_TURN(); }
                }
            }
        } else {
            road = (volatile uint8_t *)g_pTrackRoadSequence; angle_address = road + 4;
            /* Native fallback fetches the section before the FP comparison. */
            __asm { mov ecx, angle_address }
            __asm { fld qword ptr [ecx] }
            __asm { fsub g_raceWreckHalfPi }
            section = WRECK_WORD(road,0);
            __asm { fcom g_raceWreckZero }
            WRECK_SAVE_ROAD_ANGLE();
            if (status & 0x100) { WRECK_ADD_TURN(); }
        }
        placement = (volatile RaceMovingPlacementView *)((uint32_t)g_pActivePLC + (uint32_t)section * 20u);
        base_x = WRECK_ADD(placement->x,25600); base_y = placement->y;
        mesh = (volatile uint8_t *)g_pActiveMSH;
        base_z = WRECK_ADD(placement->z,25600);
        model_offset = (uint32_t)placement->mesh_word_offset * 4u;
        mesh = (volatile uint8_t *)((uint32_t)mesh + model_offset);
        temporary = WRECK_WORD(mesh,0);
        polygons = WRECK_WORD(mesh,4);
        vertices = mesh + 8;
        polygon = (volatile uint8_t *)((uint32_t)mesh + (uint32_t)temporary * 12u + 8u);
        if (polygons > 0) {
            do {
                a = WRECK_WORD(polygon,4); b = WRECK_WORD(polygon,8); c = WRECK_WORD(polygon,12);
                if (((uint32_t)WRECK_WORD(polygon,0) & 0xffff0000u) < 0x280000u) {
                    temporary = WRECK_WORD(vertices,(uint32_t)a * 12u); sum_x = WRECK_ADD(sum_x,WRECK_ADD(temporary,base_x));
                    temporary = WRECK_WORD(vertices,(uint32_t)b * 12u); sum_x = WRECK_ADD(sum_x,WRECK_ADD(temporary,base_x));
                    temporary = WRECK_WORD(vertices,(uint32_t)c * 12u); sum_x = WRECK_ADD(sum_x,WRECK_ADD(temporary,base_x));
                    temporary = WRECK_WORD(vertices,(uint32_t)a * 12u + 4u); sum_y = WRECK_SUB(sum_y,temporary);
                    vx = WRECK_WORD(vertices,(uint32_t)a * 12u + 8u); sum_y = WRECK_ADD(sum_y,base_y);
                    temporary = WRECK_WORD(vertices,(uint32_t)b * 12u + 4u); sum_y = WRECK_SUB(sum_y,temporary);
                    vz = WRECK_WORD(vertices,(uint32_t)b * 12u + 8u); sum_y = WRECK_ADD(sum_y,base_y);
                    temporary = WRECK_WORD(vertices,(uint32_t)c * 12u + 4u); sum_y = WRECK_SUB(sum_y,temporary); sum_y = WRECK_ADD(sum_y,base_y);
                    sum_z = WRECK_ADD(sum_z,WRECK_ADD(vx,base_z)); sum_z = WRECK_ADD(sum_z,WRECK_ADD(vz,base_z));
                    temporary = WRECK_WORD(vertices,(uint32_t)c * 12u + 8u);
                    count = WRECK_ADD(count,3); sum_z = WRECK_ADD(sum_z,WRECK_ADD(temporary,base_z));
                }
                polygon += 44;
            } while (--polygons != 0);
        }
        mean_x = sum_x / count; mean_y = WRECK_ADD(sum_y / count,250);
        __asm { fldz }
        __asm { fcomp angle.value }
        mean_z = sum_z / count;
        target_angle.words.high = angle.words.high;
        __asm { fnstsw status }
        target_angle.words.low = angle.words.low;
        if (!(status & 0x4100)) {
            __asm { fld angle.value }
            __asm { fadd g_raceWreckFullTurn }
            __asm { fstp target_angle.value }
        }
        temporary = WRECK_ADD(WRECK_SUB(age,lifetime),40);
        __asm { fild temporary }
        __asm { fst step.value }
        __asm { fmul g_raceWreckPhaseScale }
        __asm { fstp fraction.value }
        WRECK_EASE();
        __asm { fild mean_x }
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x384] }
        __asm { fild mean_y }
        __asm { fxch st(1) }
        __asm { fmulp st(2),st(0) }
        __asm { fxch st(1) }
        __asm { fadd qword ptr [ecx + 0x384] }
        __asm { fstp qword ptr [ecx] }
        racer = WRECK_RACER();
        __asm { mov eax, racer }
        __asm { fsub qword ptr [eax + 0x38c] }
        __asm { fmul step.value }
        __asm { fmul g_raceWreckPhaseScale }
        __asm { fadd qword ptr [eax + 0x38c] }
        __asm { fstp qword ptr [eax + 8] }
        racer = WRECK_RACER();
        WRECK_EASE();
        __asm { fild mean_z }
        __asm { fld target_angle.value }
        __asm { fsub g_raceWreckFullTurn }
        __asm { fxch st(1) }
        __asm { mov edi, racer }
        __asm { fsub qword ptr [edi + 0x394] }
        __asm { fld target_angle.value }
        __asm { fxch st(1) }
        __asm { fmulp st(3),st(0) }
        __asm { fxch st(1) }
        __asm { fstp alternate_angle.value }
        __asm { fld alternate_angle.value }
        __asm { fxch st(2) }
        __asm { fadd qword ptr [edi + 0x394] }
        __asm { fstp qword ptr [edi + 16] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fxch st(1) }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fxch st(1) }
        __asm { fabs }
        __asm { fxch st(1) }
        __asm { fabs }
        __asm { fcompp }
        __asm { fnstsw status }
        if (status & 0x100) {
            target_angle.words.high = alternate_angle.words.high; target_angle.words.low = alternate_angle.words.low;
        }
        __asm { fld target_angle.value }
        __asm { mov ecx, racer }
        __asm { fsub qword ptr [ecx + 0x37c] }
        __asm { fmul step.value }
        __asm { fmul g_raceWreckPhaseScale }
        __asm { fadd qword ptr [ecx + 0x37c] }
        __asm { fstp qword ptr [ecx + 0xf8] }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0xf8] }
        __asm { fcomp g_raceWreckPi }
        __asm { fnstsw status }
        if (!(status & 0x4100)) {
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fsub g_raceWreckFullTurn }
            __asm { fstp qword ptr [ecx + 0xf8] }
        }
        racer = WRECK_RACER();
        __asm { mov ecx, racer }
        __asm { fld qword ptr [ecx + 0xf8] }
        __asm { fcomp g_raceWreckNegativePi }
        __asm { fnstsw status }
        if (status & 0x100) {
            __asm { mov ecx, racer }
            __asm { fld qword ptr [ecx + 0xf8] }
            __asm { fadd g_raceWreckFullTurn }
            __asm { fstp qword ptr [ecx + 0xf8] }
        }
    }
    age = WRECK_ADD(age,1);
    if (age >= lifetime) {
        blocked = 0; i = 0;
        if (*(volatile int32_t *)&g_NumRacers > 0) {
            other = (volatile uint8_t *)g_pGameRacerStates;
            do {
                if (i != index) {
                    racer = WRECK_RACER();
                    __asm { mov edi, other }
                    __asm { mov ecx, racer }
                    __asm { fld qword ptr [edi] }
                    __asm { fsub qword ptr [ecx] }
                    __asm { fabs }
                    __asm { fcomp g_raceWreckSeparation }
                    __asm { fnstsw status }
                    if (status & 0x100) {
                        __asm { mov edi, other }
                        __asm { mov ecx, racer }
                        __asm { fld qword ptr [edi + 8] }
                        __asm { fsub qword ptr [ecx + 8] }
                        __asm { fabs }
                        __asm { fcomp g_raceWreckSeparation }
                        __asm { fnstsw status }
                        if (status & 0x100) {
                            __asm { mov edi, other }
                            __asm { mov ecx, racer }
                            __asm { fld qword ptr [edi + 16] }
                            __asm { fsub qword ptr [ecx + 16] }
                            __asm { fabs }
                            __asm { fcomp g_raceWreckSeparation }
                            __asm { fnstsw status }
                            if ((status & 0x100) && WRECK_WORD(other,0x354) == 0 && WRECK_WORD(other,0x358) == 0 && WRECK_WORD(other,0x35c) == 0) blocked = 1;
                        }
                    }
                }
                other += 0x484c; ++i;
            } while (*(volatile int32_t *)&g_NumRacers > i);
        }
        if (!blocked) {
            racer = WRECK_RACER();
            if (WRECK_WORD(racer,0x528) != 0 && WRECK_WORD(racer,0x604) != 1) blocked = 1;
        }
        if (blocked) age = WRECK_SUB(age,1);
        else {
            p->type = 0;
            racer = WRECK_RACER(); WRECK_WORD(racer,0x350) = 1;
            racer = WRECK_RACER(); WRECK_WORD(racer,0x35c) = 0;
            racer = WRECK_RACER(); WRECK_WORD(racer,0x534) = 0; WRECK_WORD(racer,0x538) = 0x40590000;
            descriptor = WRECK_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 0u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
                descriptor = WRECK_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
                if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            }
            sub_0043D540(index);
        }
    }
    p->pos_y = y; p->pos_x = x; p->pos_z = z; p->vel_y = age;
}
#undef WRECK_EASE
#undef WRECK_ADD_TURN
#undef WRECK_SAVE_ROAD_ANGLE
#undef WRECK_ROAD_ANGLE
#undef WRECK_DESCRIPTOR
#undef WRECK_SUB
#undef WRECK_ADD
#undef WRECK_WORD
#undef WRECK_RACER

/* Canonical Windows checkpoint/collision storage, recovered before29A40.
 * These are real data definitions; the parent remains unsourced. No guessed
 * original rectangle-array bound or placeholder parent body is introduced.
 * See windows_race_checkpoint_data.md for constructor, read/write and load evidence.
 */
#include "race_checkpoint_collision.h"
extern RaceCheckpointRecord * volatile g_raceCheckpointRecords;
extern volatile float g_raceCheckpointCarPolygon[4][2];
extern volatile float g_raceCheckpointObjectPolygon[4][2];
char g_raceCheckpointMoveError[40] = "FEL VID LI_MOVEOBJECT COLLISION OBJECT\n";
/* Contiguous race line, heading and collision operands at VA 00479E38. */
const double g_raceLineEpsilon = 0.1; /* VA00479E38 */
const double g_raceHeadingQuarterTurn = 1.5707963267949;
const double g_raceHeadingZero = 0.0;
const double g_raceHeadingTurn = 6.2831853071796;
const volatile double g_raceImpulseOne = 1.0; /* VA00479E58 */
const volatile double g_raceImpulseRestitution = -1.5; /* VA00479E60 */
const volatile float g_raceCollisionParallelZero = 0.0f; /* VA00479E68 */
const double g_raceCheckpointHeightSeparation = 50.0; /* VA00479E70 */
const double g_raceCheckpointHorizontalSeparation = 150.0; /* VA00479E78 */
const double g_raceCheckpointPolygonHalfWidth = 30.0; /* VA00479E80 */
const double g_raceCheckpointTwo = 2.0; /* VA00479E88 */
const float g_raceCheckpointInitialSpinScale = 5.0f; /* VA00479E90 */
const double g_raceCheckpointSoundImpactThreshold = 10.0; /* VA00479E98 */
const double g_raceCheckpointSoundVolumeScale = 3000.0; /* VA00479EA0 */
const double g_raceCheckpointHorizontalDrag = 0.99; /* VA00479EA8 */
const double g_raceCheckpointGravity = 0.4; /* VA00479EB0 */
const double g_raceCheckpointAngleTurn = 3600.0; /* VA00479EC0 */
const double g_raceCheckpointAngleUpperBound = 3599.0; /* VA00479EC8 */
const double g_raceCheckpointAngularDrag = 0.98; /* VA00479ED0 */
const double g_raceCheckpointHorizontalLimit = 51200.0; /* VA00479ED8 */
const double g_raceCheckpointLowerHeight = -10000.0; /* VA00479EE0 */
const double g_raceCheckpointUpperHeight = 10000.0; /* VA00479EE8 */
const double g_raceCheckpointGroundClearance = 15.0; /* VA00479EF0 */
const double g_raceCheckpointHorizontalBounce = 0.9; /* VA00479EF8 */
const double g_raceCheckpointVerticalBounce = 0.6; /* VA00479F00 */
const double g_raceCheckpointMaximumRise = 20.0; /* VA00479F08 */
const double g_raceCheckpointBounceSpinScale = 5.0; /* VA00479F10 */
const double g_raceCheckpointParticlePositionScale = 1024.0; /* VA00479F18 */
const float g_raceCheckpointAnimationIncrement = 1.0f; /* VA00479F20 */

#include "menu_spatial_raycast.h"
#pragma pack(push, 4)
typedef union RaceCheckpointScratch { double scalar; int32_t words[2]; } RaceCheckpointScratch;
typedef union RaceCheckpointRowHeight { int32_t racer_index; double ground; } RaceCheckpointRowHeight;
typedef struct RaceCheckpointFrame {
    RaceCheckpointScratch scratch;
    int32_t checkpoint_index;
    RaceCheckpointRowHeight row_height;
    int32_t volume;
    uint32_t native_alignment; /* Actual unread word in the180-byte native frame. */
    RaceCollisionImpulseBody obstacle;
    RaceCollisionImpulseBody racer;
    RaceCollisionReflection reflection;
} RaceCheckpointFrame;
#pragma pack(pop)
typedef char RaceCheckpointCScalar64[(sizeof(double)==8 && sizeof(long double)==8)?1:-1];
typedef char RaceCheckpointFrame180[(sizeof(RaceCheckpointFrame)==180)?1:-1];
typedef char RaceCheckpointFrameObstacle28[(offsetof(RaceCheckpointFrame, obstacle)==28)?1:-1];
typedef char RaceCheckpointFrameRacer80[(offsetof(RaceCheckpointFrame, racer)==80)?1:-1];
typedef char RaceCheckpointFrameReflection132[(offsetof(RaceCheckpointFrame, reflection)==132)?1:-1];

extern int32_t g_raceCheckpointTextureRects[16][4];
typedef char RaceCheckpointRects256[(sizeof(g_raceCheckpointTextureRects)==256)?1:-1];

/* @original sub_00429A40 (IGN_WIN.EXE @ 0x00429A40, original source unknown)
 * @fidelity EXACT
 * Hardware x87/call-frame exception: retain native extended values, selected
 * spills, raw packet copies, unordered gates and the non-C ST0 FTOL ABI.
 * See windows_race_checkpoint_parent.md for the authenticated complete producer,
 * type/ABI limitations and controlled component boundaries. No byte payloads.
 */
__declspec(naked)
void sub_00429A40(void)
{
    enum {
        CP_FRAME=sizeof(RaceCheckpointFrame),
        CP_SCRATCH=offsetof(RaceCheckpointFrame,scratch),
        CP_INDEX=offsetof(RaceCheckpointFrame,checkpoint_index),
        CP_ROW_HEIGHT=offsetof(RaceCheckpointFrame,row_height),
        CP_VOLUME=offsetof(RaceCheckpointFrame,volume),
        CP_ALIGNMENT=offsetof(RaceCheckpointFrame,native_alignment),
        CP_OBSTACLE=offsetof(RaceCheckpointFrame,obstacle),
        CP_RACER=offsetof(RaceCheckpointFrame,racer),
        CP_REFLECTION=offsetof(RaceCheckpointFrame,reflection)
    };
    __asm {
        sub esp, CP_FRAME
        mov eax, dword ptr [g_raceCheckpointCount54F954]
        test eax, eax
        mov dword ptr [esp + 8], 0
        push ebx
        push esi
        push edi
        push ebp
        jle checkpoint_done
        xor esi, esi
    checkpoint_loop:
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        mov ecx, dword ptr [eax + 8]
        test ecx, ecx
        jne update_flight
        mov dword ptr [esp + CP_ROW_HEIGHT + 16], 0
        mov eax, dword ptr [g_NumRacers]
        test eax, eax
        jle update_animation
        xor ebx, ebx
        xor edi, edi
    racer_loop:
        /* Inactive obstacles: live racer gates, then ordered rotated corners. */
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + edi + 8]
        fsub qword ptr [ecx + esi + 0x14]
        fabs
        fcomp qword ptr [g_raceCheckpointHeightSeparation]
        fnstsw ax
        test ah, 1
        je next_racer
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, edi
        mov ecx, dword ptr [edx + 0x354]
        test ecx, ecx
        jne next_racer
        mov eax, dword ptr [edx + 0x358]
        test eax, eax
        jne next_racer
        mov eax, dword ptr [edx + 0x35c]
        test eax, eax
        jne next_racer
        fld qword ptr [edx]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        add ecx, esi
        fsub qword ptr [ecx + 0xc]
        fabs
        fcomp qword ptr [g_raceCheckpointHorizontalSeparation]
        fnstsw ax
        test ah, 1
        je next_racer
        fld qword ptr [edx + 0x10]
        fsub qword ptr [ecx + 0x1c]
        fabs
        fcomp qword ptr [g_raceCheckpointHorizontalSeparation]
        fnstsw ax
        test ah, 1
        je next_racer
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x2fc]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x31c]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fsubr qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx]
        fstp dword ptr [g_raceCheckpointCarPolygon]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x31c]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x2fc]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx + 0x10]
        fstp dword ptr [g_raceCheckpointCarPolygon + 4]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x304]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x324]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fsubr qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx]
        fstp dword ptr [g_raceCheckpointCarPolygon + 8]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x324]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x304]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx + 0x10]
        fstp dword ptr [g_raceCheckpointCarPolygon + 12]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x30c]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x32c]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fsubr qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx]
        fstp dword ptr [g_raceCheckpointCarPolygon + 16]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x32c]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x30c]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx + 0x10]
        fstp dword ptr [g_raceCheckpointCarPolygon + 20]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x314]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x334]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fsubr qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx]
        fstp dword ptr [g_raceCheckpointCarPolygon + 24]
        fld qword ptr [edx + 0xf8]
        fcos
        fmul qword ptr [edx + 0x334]
        fld qword ptr [edx + 0xf8]
        fsin
        fmul qword ptr [edx + 0x314]
        fxch st(1)
        fstp qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [esp + CP_SCRATCH + 16]
        fadd qword ptr [edx + 0x10]
        fstp dword ptr [g_raceCheckpointCarPolygon + 28]
        fld qword ptr [ecx + 0xc]
        fsub qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon]
        fld qword ptr [ecx + 0x1c]
        fsub qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 4]
        fld qword ptr [ecx + 0xc]
        fadd qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 8]
        fld qword ptr [ecx + 0x1c]
        fsub qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 12]
        fld qword ptr [ecx + 0xc]
        fadd qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 16]
        fld qword ptr [ecx + 0x1c]
        fadd qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 20]
        fld qword ptr [ecx + 0xc]
        fsub qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 24]
        fld qword ptr [ecx + 0x1c]
        fadd qword ptr [g_raceCheckpointPolygonHalfWidth]
        fstp dword ptr [g_raceCheckpointObjectPolygon + 28]
        push 4
        push offset g_raceCheckpointObjectPolygon
        push 4
        push offset g_raceCheckpointCarPolygon
        call sub_004295E0
        add esp, 0x10
        test eax, eax
        je next_racer
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, edi
        mov edx, dword ptr [ecx + 4]
        mov dword ptr [esp + CP_RACER + 20], edx
        mov eax, dword ptr [ecx]
        mov dword ptr [esp + CP_RACER + 16], eax
        mov ebp, dword ptr [ecx + 0x14]
        mov dword ptr [esp + CP_RACER + 28], ebp
        mov edx, dword ptr [ecx + 0x10]
        mov dword ptr [esp + CP_RACER + 24], edx
        mov eax, dword ptr [ecx + 0x644]
        mov dword ptr [esp + CP_RACER + 36], eax
        mov ebp, dword ptr [ecx + 0x640]
        mov dword ptr [esp + CP_RACER + 32], ebp
        mov edx, dword ptr [ecx + 0x64c]
        mov dword ptr [esp + CP_RACER + 44], edx
        mov eax, dword ptr [ecx + 0x648]
        mov dword ptr [esp + CP_RACER + 40], eax
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov edx, dword ptr [eax + ebx + 0x34]
        mov dword ptr [esp + CP_RACER + 52], edx
        mov ebp, dword ptr [eax + ebx + 0x30]
        mov dword ptr [esp + CP_RACER + 48], ebp
        mov eax, dword ptr [ecx + 0x634]
        mov dword ptr [esp + CP_RACER + 56], eax
        mov edx, dword ptr [ecx + 0x638]
        mov dword ptr [esp + CP_RACER + 60], edx
        mov ecx, dword ptr [ecx + 0x63c]
        mov dword ptr [esp + CP_RACER + 64], ecx
        mov ecx, dword ptr [g_raceCheckpointRecords]
        add ecx, esi
        mov edx, dword ptr [ecx + 0x10]
        mov dword ptr [esp + CP_OBSTACLE + 20], edx
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [esp + CP_OBSTACLE + 16], eax
        mov ebp, dword ptr [ecx + 0x20]
        mov dword ptr [esp + CP_OBSTACLE + 28], ebp
        mov edx, dword ptr [ecx + 0x1c]
        mov dword ptr [esp + CP_OBSTACLE + 24], edx
        mov eax, dword ptr [ecx + 0x70]
        mov dword ptr [esp + CP_OBSTACLE + 36], eax
        mov ebp, dword ptr [ecx + 0x6c]
        mov dword ptr [esp + CP_OBSTACLE + 32], ebp
        mov edx, dword ptr [ecx + 0x78]
        mov dword ptr [esp + CP_OBSTACLE + 44], edx
        mov eax, dword ptr [ecx + 0x74]
        mov dword ptr [esp + CP_OBSTACLE + 40], eax
        mov ebp, dword ptr [ecx + 0x80]
        mov dword ptr [esp + CP_OBSTACLE + 52], ebp
        mov edx, dword ptr [ecx + 0x7c]
        mov dword ptr [esp + CP_OBSTACLE + 48], edx
        lea edx, [esp + CP_RACER + 16]
        mov eax, dword ptr [ecx + 0x84]
        mov dword ptr [esp + CP_OBSTACLE + 56], eax
        lea eax, [esp + CP_OBSTACLE + 16]
        mov ebp, dword ptr [ecx + 0x88]
        push eax
        mov dword ptr [esp + CP_OBSTACLE + 64], ebp
        mov ecx, dword ptr [ecx + 0x8c]
        mov dword ptr [esp + CP_OBSTACLE + 68], ecx
        push edx
        call sub_004292C0
        add esp, 8
        test eax, eax
        je next_racer
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + CP_RACER + 20]
        mov dword ptr [ecx + edi + 4], eax
        mov edx, dword ptr [esp + CP_RACER + 16]
        mov dword ptr [ecx + edi], edx
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + CP_RACER + 28]
        mov dword ptr [ecx + edi + 0x14], eax
        mov edx, dword ptr [esp + CP_RACER + 24]
        mov dword ptr [ecx + edi + 0x10], edx
        mov ecx, dword ptr [g_pVehicleCameraStates]
        mov eax, dword ptr [esp + CP_RACER + 52]
        mov dword ptr [ecx + ebx + 0x34], eax
        mov edx, dword ptr [esp + CP_RACER + 48]
        mov dword ptr [ecx + ebx + 0x30], edx
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + CP_RACER + 56]
        mov dword ptr [ecx + edi + 0x634], eax
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + CP_RACER + 60]
        mov dword ptr [ecx + edi + 0x638], edx
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + CP_RACER + 64]
        mov dword ptr [ecx + edi + 0x63c], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 20]
        mov dword ptr [ecx + esi + 0x10], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 16]
        mov dword ptr [ecx + esi + 0xc], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 28]
        mov dword ptr [ecx + esi + 0x20], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 24]
        mov dword ptr [ecx + esi + 0x1c], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 36]
        mov dword ptr [ecx + esi + 0x70], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 32]
        mov dword ptr [ecx + esi + 0x6c], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 44]
        mov dword ptr [ecx + esi + 0x78], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 40]
        mov dword ptr [ecx + esi + 0x74], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 52]
        mov dword ptr [ecx + esi + 0x80], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 48]
        mov dword ptr [ecx + esi + 0x7c], eax
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 56]
        mov dword ptr [ecx + esi + 0x84], edx
        mov ecx, dword ptr [esp + CP_OBSTACLE + 60]
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x88], ecx
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov edx, dword ptr [esp + CP_OBSTACLE + 64]
        mov dword ptr [eax + esi + 0x8c], edx
        mov eax, dword ptr [esp + CP_OBSTACLE + 36]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [ecx + esi + 0x28], eax
        mov edx, dword ptr [esp + CP_OBSTACLE + 32]
        mov dword ptr [ecx + esi + 0x24], edx
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCheckpointTwo]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fadd qword ptr [g_raceCheckpointTwo]
        fstp qword ptr [ecx + esi + 0x2c]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov eax, dword ptr [esp + CP_OBSTACLE + 44]
        mov dword ptr [ecx + esi + 0x38], eax
        mov edx, dword ptr [esp + CP_OBSTACLE + 40]
        mov dword ptr [ecx + esi + 0x34], edx
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [ecx + esi + 8], 1
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld dword ptr [eax + 0x8c]
        fmul dword ptr [g_raceCheckpointInitialSpinScale]
        fstp qword ptr [eax + 0x54]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld dword ptr [eax + 0x8c]
        fmul dword ptr [g_raceCheckpointInitialSpinScale]
        fstp qword ptr [eax + 0x5c]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld dword ptr [eax + 0x8c]
        fmul dword ptr [g_raceCheckpointInitialSpinScale]
        fstp qword ptr [eax + 0x64]
        mov ebp, dword ptr [esp + CP_RACER + 64]
        /* Signed integer comparison of the binary32 impact bits is native. */
        cmp ebp, 0x41200000
        jle short next_racer
        fld dword ptr [esp + CP_RACER + 64]
        fabs
        fsub qword ptr [g_raceCheckpointSoundImpactThreshold]
        fmul qword ptr [g_raceCheckpointSoundVolumeScale]
        call _ftol
        mov dword ptr [esp + CP_VOLUME + 16], eax
        mov eax, 0x10000
        cmp dword ptr [esp + CP_VOLUME + 16], eax
        jle short impact_volume_ready
        mov dword ptr [esp + CP_VOLUME + 16], eax
    impact_volume_ready:
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, edi
        fld qword ptr [ebp + 0x10]
        call _ftol
        fld qword ptr [ebp]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        sub esp, 4
        fild dword ptr [esp + CP_SCRATCH + 20]
        fstp dword ptr [esp]
        call _ftol
        mov ecx, dword ptr [esp + CP_VOLUME + 20]
        mov dword ptr [esp + CP_SCRATCH + 20], eax
        fild dword ptr [esp + CP_SCRATCH + 20]
        sub esp, 4
        push 0
        push 0x55f0
        push ecx
        push 0
        fstp dword ptr [esp + 0x10]
        push 1
        push 2
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    next_racer:
        add ebx, 0x1d0
        add edi, 0x484c
        mov eax, dword ptr [esp + CP_ROW_HEIGHT + 16]
        mov ecx, dword ptr [g_NumRacers]
        inc eax
        mov dword ptr [esp + CP_ROW_HEIGHT + 16], eax
        cmp ecx, eax
        jg racer_loop
        jmp update_animation
    /* Active obstacles: native damping, gravity, angle wrapping and bounds. */
    update_flight:
        fld qword ptr [eax + 0x24]
        fmul qword ptr [g_raceCheckpointHorizontalDrag]
        fstp qword ptr [eax + 0x24]
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x2c]
        fsub qword ptr [g_raceCheckpointGravity]
        lea eax, [eax + esi + 0x2c]
        fstp qword ptr [eax]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [ecx + esi + 0x34]
        fmul qword ptr [g_raceCheckpointHorizontalDrag]
        lea eax, [ecx + esi + 0x34]
        fstp qword ptr [eax]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x54]
        fadd qword ptr [eax + 0x3c]
        fstp qword ptr [eax + 0x3c]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x5c]
        fadd qword ptr [eax + 0x44]
        fstp qword ptr [eax + 0x44]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x64]
        fadd qword ptr [eax + 0x4c]
        fldz
        fxch st(1)
        fstp qword ptr [eax + 0x4c]
        mov edx, dword ptr [g_raceCheckpointRecords]
        fcomp qword ptr [edx + esi + 0x3c]
        lea ecx, [edx + esi + 0x3c]
        fnstsw ax
        test ah, 0x41
        jne short wrap_x_upper
        fld qword ptr [ecx]
        fadd qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    wrap_x_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x3c]
        fcomp qword ptr [g_raceCheckpointAngleUpperBound]
        lea ecx, [eax + esi + 0x3c]
        fnstsw ax
        test ah, 0x41
        jne short wrap_y_lower
        fld qword ptr [ecx]
        fsub qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    wrap_y_lower:
        fldz
        mov eax, dword ptr [g_raceCheckpointRecords]
        fcomp qword ptr [eax + esi + 0x44]
        lea ecx, [eax + esi + 0x44]
        fnstsw ax
        test ah, 0x41
        jne short wrap_y_upper
        fld qword ptr [ecx]
        fadd qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    wrap_y_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x44]
        fcomp qword ptr [g_raceCheckpointAngleUpperBound]
        lea ecx, [eax + esi + 0x44]
        fnstsw ax
        test ah, 0x41
        jne short wrap_z_lower
        fld qword ptr [ecx]
        fsub qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    wrap_z_lower:
        fldz
        mov eax, dword ptr [g_raceCheckpointRecords]
        fcomp qword ptr [eax + esi + 0x4c]
        lea ecx, [eax + esi + 0x4c]
        fnstsw ax
        test ah, 0x41
        jne short wrap_z_upper
        fld qword ptr [ecx]
        fadd qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    wrap_z_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x4c]
        fcomp qword ptr [g_raceCheckpointAngleUpperBound]
        lea ecx, [eax + esi + 0x4c]
        fnstsw ax
        test ah, 0x41
        jne short damp_spin
        fld qword ptr [ecx]
        fsub qword ptr [g_raceCheckpointAngleTurn]
        fstp qword ptr [ecx]
    damp_spin:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x54]
        fmul qword ptr [g_raceCheckpointAngularDrag]
        lea eax, [eax + esi + 0x54]
        fstp qword ptr [eax]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [ecx + esi + 0x5c]
        fmul qword ptr [g_raceCheckpointAngularDrag]
        lea eax, [ecx + esi + 0x5c]
        fstp qword ptr [eax]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [ecx + esi + 0x64]
        fmul qword ptr [g_raceCheckpointAngularDrag]
        lea eax, [ecx + esi + 0x64]
        fstp qword ptr [eax]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x24]
        fadd qword ptr [eax + 0xc]
        fstp qword ptr [eax + 0xc]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x2c]
        fadd qword ptr [eax + 0x14]
        fstp qword ptr [eax + 0x14]
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0x34]
        fadd qword ptr [eax + 0x1c]
        fldz
        fxch st(1)
        fstp qword ptr [eax + 0x1c]
        mov edx, dword ptr [g_raceCheckpointRecords]
        fcomp qword ptr [edx + esi + 0xc]
        lea ecx, [edx + esi + 0xc]
        fnstsw ax
        test ah, 0x41
        jne short clamp_x_upper
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0
    clamp_x_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0xc]
        fcomp qword ptr [g_raceCheckpointHorizontalLimit]
        lea ecx, [eax + esi + 0xc]
        fnstsw ax
        test ah, 0x41
        jne short clamp_y_lower
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0x40e90000
    clamp_y_lower:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x14]
        fcomp qword ptr [g_raceCheckpointLowerHeight]
        lea ecx, [eax + esi + 0x14]
        fnstsw ax
        test ah, 1
        je short clamp_y_upper
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0xc0c38800
    clamp_y_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x14]
        fcomp qword ptr [g_raceCheckpointUpperHeight]
        lea ecx, [eax + esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jne short clamp_z_lower
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0x40c38800
    clamp_z_lower:
        fldz
        mov eax, dword ptr [g_raceCheckpointRecords]
        fcomp qword ptr [eax + esi + 0x1c]
        lea ecx, [eax + esi + 0x1c]
        fnstsw ax
        test ah, 0x41
        jne short clamp_z_upper
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0
    clamp_z_upper:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x1c]
        fcomp qword ptr [g_raceCheckpointHorizontalLimit]
        lea ecx, [eax + esi + 0x1c]
        fnstsw ax
        test ah, 0x41
        jne short query_ground
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0x40e90000
    /* Real raycast/FTOL interfaces; retain divide-by-zero and unordered behavior. */
    query_ground:
        mov edi, dword ptr [g_raceCheckpointRecords]
        add edi, esi
        fld qword ptr [edi + 0x1c]
        call _ftol
        fld qword ptr [edi + 0x14]
        push eax
        call _ftol
        fld qword ptr [edi + 0xc]
        add eax, 0x96
        push eax
        call _ftol
        push eax
        call Menu_RaycastSpatialGrid
        add esp, 0xc
        mov edx, eax
        cmp dword ptr [eax], -1
        je publish_descriptor
        fild dword ptr [edx + 8]
        fild dword ptr [edx + 0x10]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov ebx, dword ptr [edx + 0x10]
        add ecx, esi
        mov ebp, dword ptr [edx + 0x14]
        fild dword ptr [edx + 4]
        fxch st(1)
        fsubr qword ptr [ecx + 0xc]
        fild dword ptr [edx + 0x18]
        mov eax, dword ptr [edx + 0x1c]
        sub eax, ebx
        mov edi, dword ptr [edx + 0x18]
        fsubr qword ptr [ecx + 0x1c]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        mov eax, dword ptr [edx + 0x24]
        sub eax, edi
        fild dword ptr [esp + CP_SCRATCH + 16]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        fsubrp st(2), st(0)
        mov eax, dword ptr [edx + 0x20]
        fxch st(2)
        fmulp st(1), st(0)
        fild dword ptr [esp + CP_SCRATCH + 16]
        sub eax, ebp
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        fsubrp st(2), st(0)
        fild dword ptr [edx + 0xc]
        fild dword ptr [esp + CP_SCRATCH + 16]
        fxch st(1)
        fmulp st(3), st(0)
        fmul st(0), st(3)
        fxch st(2)
        faddp st(1), st(0)
        fild dword ptr [edx + 0x14]
        fxch st(2)
        faddp st(1), st(0)
        fdivrp st(2), st(0)
        faddp st(1), st(0)
        fchs
        fadd qword ptr [g_raceCheckpointGroundClearance]
        fcom qword ptr [ecx + 0x14]
        fstp qword ptr [esp + CP_ROW_HEIGHT + 16]
        fnstsw ax
        test ah, 0x41
        jne publish_descriptor
        fld qword ptr [ecx + 0x24]
        fmul qword ptr [ecx + 0x24]
        fld qword ptr [ecx + 0x2c]
        fmul qword ptr [ecx + 0x2c]
        fld qword ptr [ecx + 0x34]
        fmul qword ptr [ecx + 0x34]
        fxch st(1)
        faddp st(2), st(0)
        lea edi, [ecx + 0x24]
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [g_raceCheckpointTwo]
        fstp qword ptr [esp + CP_VOLUME + 16]
        fnstsw ax
        test ah, 0x41
        jne bounce_vertical_ready
        sub ebx, dword ptr [edx + 0x1c]
        mov eax, dword ptr [edx + 0x20]
        sub ebp, eax
        mov dword ptr [esp + CP_SCRATCH + 16], ebx
        fild dword ptr [esp + CP_SCRATCH + 16]
        mov eax, dword ptr [edx + 0x18]
        mov ebx, dword ptr [edx + 0x24]
        sub eax, ebx
        mov dword ptr [esp + CP_SCRATCH + 16], ebp
        fild dword ptr [esp + CP_SCRATCH + 16]
        mov ebx, dword ptr [edx + 0x1c]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        fild dword ptr [esp + CP_SCRATCH + 16]
        mov eax, dword ptr [edx + 0x28]
        sub eax, ebx
        mov ebx, dword ptr [edx + 0x20]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        mov eax, dword ptr [edx + 0x2c]
        fild dword ptr [esp + CP_SCRATCH + 16]
        sub eax, ebx
        mov ebx, dword ptr [edx + 0x24]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        mov eax, dword ptr [edx + 0x30]
        sub eax, ebx
        fild dword ptr [esp + CP_SCRATCH + 16]
        mov dword ptr [esp + CP_SCRATCH + 16], eax
        fild dword ptr [esp + CP_SCRATCH + 16]
        fld st(3)
        fmul st(0), st(2)
        fxch st(1)
        fst qword ptr [esp + CP_SCRATCH + 16]
        fmul st(0), st(5)
        fxch st(4)
        fmul st(0), st(3)
        fxch st(1)
        fsubp st(4), st(0)
        fld qword ptr [esp + CP_SCRATCH + 16]
        fmul st(0), st(6)
        fxch st(4)
        fstp qword ptr [esp + CP_REFLECTION + 16]
        fsubrp st(3), st(0)
        fmulp st(4), st(0)
        fxch st(1)
        fchs
        fstp qword ptr [esp + CP_REFLECTION + 24]
        fmulp st(1), st(0)
        fsubp st(1), st(0)
        fstp qword ptr [esp + CP_REFLECTION + 32]
        mov edx, dword ptr [edi + 4]
        mov dword ptr [esp + CP_REFLECTION + 44], edx
        mov eax, dword ptr [edi]
        mov dword ptr [esp + CP_REFLECTION + 40], eax
        mov ebx, dword ptr [ecx + 0x30]
        mov dword ptr [esp + CP_REFLECTION + 52], ebx
        mov edx, dword ptr [ecx + 0x2c]
        mov dword ptr [esp + CP_REFLECTION + 48], edx
        lea edx, [esp + CP_REFLECTION + 16]
        mov eax, dword ptr [ecx + 0x38]
        mov dword ptr [esp + CP_REFLECTION + 60], eax
        mov ecx, dword ptr [ecx + 0x34]
        mov dword ptr [esp + CP_REFLECTION + 56], ecx
        push edx
        call sub_0042A8D0
        fld qword ptr [esp + CP_REFLECTION + 44]
        fmul qword ptr [g_raceCheckpointHorizontalBounce]
        add esp, 4
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fstp qword ptr [ecx + esi + 0x24]
        fld qword ptr [esp + CP_REFLECTION + 48]
        fmul qword ptr [g_raceCheckpointVerticalBounce]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fstp qword ptr [ecx + esi + 0x2c]
        fld qword ptr [esp + CP_REFLECTION + 56]
        fmul qword ptr [g_raceCheckpointHorizontalBounce]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fstp qword ptr [ecx + esi + 0x34]
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x2c]
        fcomp qword ptr [g_raceCheckpointMaximumRise]
        lea ecx, [eax + esi + 0x2c]
        fnstsw ax
        test ah, 0x41
        jne short reflect_bounce
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0x40340000
    /* Rounded packet snapshots surround the actual reflection leaf. */
    reflect_bounce:
        fld qword ptr [esp + CP_VOLUME + 16]
        fmul qword ptr [g_raceCheckpointBounceSpinScale]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        mov eax, dword ptr [esp + CP_ROW_HEIGHT + 20]
        mov edx, dword ptr [esp + CP_ROW_HEIGHT + 16]
        mov dword ptr [ecx + esi + 0x18], eax
        mov dword ptr [ecx + esi + 0x14], edx
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fst qword ptr [ecx + esi + 0x54]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fst qword ptr [ecx + esi + 0x5c]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        fstp qword ptr [ecx + esi + 0x64]
        jmp publish_descriptor
    bounce_vertical_ready:
        mov dword ptr [edi], 0
        mov dword ptr [edi + 4], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x2c], 0
        mov dword ptr [eax + esi + 0x30], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x34], 0
        mov dword ptr [eax + esi + 0x38], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x54], 0
        mov dword ptr [eax + esi + 0x58], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x5c], 0
        mov dword ptr [eax + esi + 0x60], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 0x64], 0
        mov dword ptr [eax + esi + 0x68], 0
        mov eax, dword ptr [g_raceCheckpointRecords]
        mov dword ptr [eax + esi + 8], 0
    /* Publish six pose words before the actual spatial-grid update. */
    publish_descriptor:
        mov eax, dword ptr [g_raceCheckpointRecords]
        add eax, esi
        fld qword ptr [eax + 0xc]
        mov edi, dword ptr [eax + 4]
        call _ftol
        shl edi, 5
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 4], eax
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [eax + esi + 0x14]
        call _ftol
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 8], eax
        mov edx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [edx + esi + 0x1c]
        call _ftol
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 0xc], eax
        mov edx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [edx + esi + 0x3c]
        call _ftol
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 0x10], eax
        mov edx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [edx + esi + 0x44]
        call _ftol
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 0x14], eax
        mov edx, dword ptr [g_raceCheckpointRecords]
        fld qword ptr [edx + esi + 0x4c]
        call _ftol
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [ecx + edi + 0x18], eax
        mov eax, dword ptr [g_posAnimatedDescriptors]
        add eax, edi
        push eax
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short update_animation
        push offset g_raceCheckpointMoveError
        call Log_Printf
        add esp, 4
    /* Kind4 particles retain the trailing scratch words and native timer rules. */
    update_animation:
        mov ebx, dword ptr [g_raceCheckpointRecords]
        add ebx, esi
        fld dword ptr [ebx + 0x90]
        call _ftol
        mov ebp, eax
        mov eax, dword ptr [ebx]
        cmp eax, 4
        jne next_checkpoint
        mov ecx, 5
        mov eax, dword ptr [ebx + 0x94]
        cdq
        idiv ecx
        cmp eax, ebp
        jle advance_animation
        mov edi, 0x20
        test ebp, ebp
        jne short animation_first_ready
        xor edi, edi
    animation_first_ready:
        sub eax, ebp
        cmp eax, 1
        jne short animation_frame_ready
        mov edi, 0x40
    animation_frame_ready:
        mov dword ptr [g_raceParticleScratch.type], 1
        fld qword ptr [ebx + 0xc]
        fmul qword ptr [g_raceCheckpointParticlePositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch.pos_x], eax
        fld qword ptr [ebx + 0x14]
        fadd qword ptr [g_raceCheckpointMaximumRise]
        fmul qword ptr [g_raceCheckpointParticlePositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch.pos_y], eax
        fld qword ptr [ebx + 0x1c]
        fmul qword ptr [g_raceCheckpointParticlePositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch.vel_x], 0
        mov dword ptr [g_raceParticleScratch.vel_y], 0
        mov dword ptr [g_raceParticleScratch.vel_z], 0
        mov dword ptr [g_raceParticleScratch.drag], 0x400
        mov dword ptr [g_raceParticleScratch.gravity], 0
        mov dword ptr [g_raceParticleScratch.field_24], 3
        mov dword ptr [g_raceParticleScratch.field_28], 0
        add edi, offset g_raceCheckpointTextureRects
        mov dword ptr [g_raceParticleScratch.pos_z], eax
        mov dword ptr [g_raceParticleScratch.field_2c], 0
        mov dword ptr [g_raceParticleScratch.rot_x], 0x64000
        mov dword ptr [g_raceParticleScratch.rot_y], 0
        mov dword ptr [g_raceParticleScratch.field_3c], 0
        mov dword ptr [g_raceParticleScratch.field_40], 0
        mov dword ptr [g_raceParticleScratch.field_44], 0
        mov dword ptr [g_raceParticleScratch.field_48], 0
        mov dword ptr [g_raceParticleScratch.field_4c], 0
        push offset g_raceParticleScratch.type
        mov dword ptr [g_raceParticleScratch.rot_z], edi
        mov dword ptr [g_raceParticleScratch.life], 0
        mov dword ptr [g_raceParticleScratch.field_54], 0
        mov dword ptr [g_raceParticleScratch.field_58], 2
        call sub_00434380
        add esp, 4
    advance_animation:
        mov eax, dword ptr [g_raceCheckpointRecords]
        fld dword ptr [eax + esi + 0x90]
        fadd dword ptr [g_raceCheckpointAnimationIncrement]
        lea eax, [eax + esi + 0x90]
        fstp dword ptr [eax]
        mov ecx, dword ptr [g_raceCheckpointRecords]
        add ecx, esi
        fild dword ptr [ecx + 0x94]
        fcomp dword ptr [ecx + 0x90]
        fnstsw ax
        test ah, 0x41
        je short next_checkpoint
        mov dword ptr [ecx + 0x90], 0
    next_checkpoint:
        add esi, 0x98
        mov eax, dword ptr [esp + CP_INDEX + 16]
        inc eax
        mov ecx, dword ptr [g_raceCheckpointCount54F954]
        mov dword ptr [esp + CP_INDEX + 16], eax
        cmp ecx, eax
        jg checkpoint_loop
    checkpoint_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CP_FRAME
        ret
    }
}

#include "race_line_math.h"

/* @original sub_004290A0 (IGN_WIN.EXE @ 0x004290A0, original source unknown)
 * @fidelity EXACT
 * Hardware x87/ST0-FTOL exception: mixed live/spilled slopes, unordered gates,
 * argument overwrites and partial accumulator publication are intentional.
 * See windows_race_line_math.md; no original instruction-byte payload.
 */
__declspec(naked)
void sub_004290A0(double x0, double y0, double x1, double y1,
                 double x2, double y2, double x3, double y3, RaceLineAccumulator *result)
{
    enum {
        LR_LOAD_Y0=4+offsetof(RaceLineArguments,y0), LR_LOAD_Y1=4+offsetof(RaceLineArguments,y1), LR_LOAD_Y2=4+offsetof(RaceLineArguments,y2), LR_LOAD_Y3=4+offsetof(RaceLineArguments,y3),
        LR_TEMP=4+offsetof(RaceLineFrame,scratch), LR_SLOPE=4+offsetof(RaceLineFrame,first_slope),
        LR_X0=24+offsetof(RaceLineArguments,x0), LR_Y0=24+offsetof(RaceLineArguments,y0),
        LR_X1=24+offsetof(RaceLineArguments,x1), LR_Y1=24+offsetof(RaceLineArguments,y1),
        LR_X2=24+offsetof(RaceLineArguments,x2), LR_Y2=24+offsetof(RaceLineArguments,y2),
        LR_X3=24+offsetof(RaceLineArguments,x3), LR_Y3=24+offsetof(RaceLineArguments,y3),
        LR_RESULT=24+offsetof(RaceLineArguments,result)
    };
    __asm {
        fld qword ptr [esp + LR_LOAD_Y0]
        fld qword ptr [esp + LR_LOAD_Y2]
        fld qword ptr [esp + LR_LOAD_Y1]
        fld qword ptr [esp + LR_LOAD_Y3]
        sub esp, 0x10
        push esi
        fld qword ptr [esp + LR_X1]
        fcomp qword ptr [esp + LR_X0]
        fnstsw ax
        test ah, 0x40
        je perturb_first_height
        fld qword ptr [esp + LR_X1]
        fadd qword ptr [g_raceLineEpsilon]
        fstp qword ptr [esp + LR_X1]
    perturb_first_height:
        fld st(1)
        fcomp st(4)
        fnstsw ax
        test ah, 0x40
        je perturb_second_width
        fld qword ptr [g_raceLineEpsilon]
        faddp st(2), st(0)
    perturb_second_width:
        fld qword ptr [esp + LR_X2]
        fcomp qword ptr [esp + LR_X3]
        fnstsw ax
        test ah, 0x40
        je perturb_second_height
        fld qword ptr [esp + LR_X3]
        fadd qword ptr [g_raceLineEpsilon]
        fstp qword ptr [esp + LR_X3]
    perturb_second_height:
        fld st(0)
        fcomp st(3)
        fnstsw ax
        test ah, 0x40
        je sort_first_segment
        fadd qword ptr [g_raceLineEpsilon]
    sort_first_segment:
        fld st(1)
        fcomp st(4)
        fnstsw ax
        test ah, 1
        je sort_second_segment
        mov eax, dword ptr [esp + LR_X0 + 4]
        mov ecx, dword ptr [esp + LR_X0]
        mov edx, dword ptr [esp + LR_X1 + 4]
        mov dword ptr [esp + LR_TEMP + 4], eax
        mov eax, dword ptr [esp + LR_X1]
        mov dword ptr [esp + LR_TEMP], ecx
        fld st(3)
        mov ecx, dword ptr [esp + LR_TEMP + 4]
        mov dword ptr [esp + LR_X0 + 4], edx
        fld st(2)
        mov edx, dword ptr [esp + LR_TEMP]
        mov dword ptr [esp + LR_X0], eax
        fstp st(5)
        fstp qword ptr [esp + LR_TEMP]
        fld qword ptr [esp + LR_TEMP]
        mov dword ptr [esp + LR_X1 + 4], ecx
        fstp st(2)
        mov dword ptr [esp + LR_X1], edx
    sort_second_segment:
        fld st(0)
        fcomp st(3)
        fnstsw ax
        test ah, 1
        je intersect_lines
        mov eax, dword ptr [esp + LR_X2 + 4]
        mov ecx, dword ptr [esp + LR_X2]
        mov edx, dword ptr [esp + LR_X3 + 4]
        mov dword ptr [esp + LR_TEMP + 4], eax
        mov eax, dword ptr [esp + LR_X3]
        mov dword ptr [esp + LR_TEMP], ecx
        fld st(2)
        mov ecx, dword ptr [esp + LR_TEMP + 4]
        mov dword ptr [esp + LR_X2 + 4], edx
        mov edx, dword ptr [esp + LR_TEMP]
        mov dword ptr [esp + LR_X2], eax
        fstp qword ptr [esp + LR_TEMP]
        fst st(2)
        fld qword ptr [esp + LR_TEMP]
        fstp st(1)
        mov dword ptr [esp + LR_X3 + 4], ecx
        mov dword ptr [esp + LR_X3], edx
    intersect_lines:
        fld st(1)
        fsub st(0), st(4)
        fld qword ptr [esp + LR_X1]
        fsub qword ptr [esp + LR_X0]
        fld st(2)
        fsub st(0), st(5)
        fxch st(1)
        fdivp st(2), st(0)
        fxch st(1)
        fstp qword ptr [esp + LR_SLOPE]
        fld qword ptr [esp + LR_X3]
        fsub qword ptr [esp + LR_X2]
        fdivp st(1), st(0)
        fcom qword ptr [esp + LR_SLOPE]
        fstp qword ptr [esp + LR_TEMP]
        fnstsw ax
        test ah, 0x40
        jne restore_height_arguments
        fld qword ptr [esp + LR_X0]
        fmul qword ptr [esp + LR_SLOPE]
        fld qword ptr [esp + LR_X2]
        fmul qword ptr [esp + LR_TEMP]
        fxch st(1)
        fsubr st(0), st(5)
        fld qword ptr [esp + LR_TEMP]
        fsub qword ptr [esp + LR_SLOPE]
        fxch st(2)
        fsubr st(0), st(5)
        fsubr st(0), st(1)
        fdivrp st(2), st(0)
        fxch st(1)
        fst qword ptr [esp + LR_TEMP]
        fmul qword ptr [esp + LR_SLOPE]
        faddp st(1), st(0)
        fst qword ptr [esp + LR_SLOPE]
        fcomp st(4)
        fnstsw ax
        test ah, 0x41
        jne restore_height_arguments
        fld st(1)
        fcomp qword ptr [esp + LR_SLOPE]
        fnstsw ax
        test ah, 0x41
        jne restore_height_arguments
        fld qword ptr [esp + LR_SLOPE]
        fcomp st(3)
        fnstsw ax
        test ah, 0x41
        jne restore_height_arguments
        fcom qword ptr [esp + LR_SLOPE]
        fnstsw ax
        test ah, 0x41
        jne restore_height_arguments
        fld qword ptr [esp + LR_TEMP]
        mov esi, dword ptr [esp + LR_RESULT]
        inc dword ptr [esi]
        call _ftol
        fld qword ptr [esp + LR_SLOPE]
        add dword ptr [esi + 4], eax
        call _ftol
        add dword ptr [esi + 8], eax
    restore_height_arguments:
        fstp qword ptr [esp + LR_Y3]
        fstp qword ptr [esp + LR_Y1]
        fstp qword ptr [esp + LR_Y2]
        fstp qword ptr [esp + LR_Y0]
        pop esi
        add esp, 0x10
        ret
    }
}

#include "race_road_reset.h"
const double g_raceRoadResetQuarterTurn = 1.5707963267949; /* VA0047A540 */
const double g_raceRoadResetZero = 0.0; /* VA0047A548 */
const double g_raceRoadResetTurn = 6.2831853071796; /* VA0047A550 */
const double g_raceRoadResetAngleDegrees = 57.295779513082195; /* VA0047A560 */
const double g_raceRoadResetAngleUnits = 10.0; /* VA0047A568 */
const double g_raceRoadResetCameraScale = 0.04596; /* VA0047A570 */
char g_raceRoadResetMeshError[31] = "Error while changing car mesh\n"; /* VA00499248 */
char g_raceRoadResetGroundError[54] = "N\344 nu ger jag upp! Ingen yta under bilen vid restart!"; /* VA004994CC */

/* @original sub_00435910 (IGN_WIN.EXE @ 0x00435910, original source unknown)
 * @fidelity EXACT
 * Native x87/IDIV/ST0-call-frame exception. This is the complete road-reset,
 * body/wheel rebuild and camera/state publication root, not a camera shortcut.
 * Missing ground/cull callees and wheel backing remain actual external symbols.
 * See windows_race_road_reset.md. No original instruction-byte payload.
 */
__declspec(naked)
void sub_00435910(void)
{
    enum { RR_SCRATCH=offsetof(RaceRoadResetFrame,scratch), RR_SUM_X=offsetof(RaceRoadResetFrame,sum_x), RR_WHEEL=offsetof(RaceRoadResetFrame,wheel), RR_SECTION=offsetof(RaceRoadResetFrame,section), RR_POSITION=offsetof(RaceRoadResetFrame,position), RR_HEADING=offsetof(RaceRoadResetFrame,heading), RR_SUM_Z=offsetof(RaceRoadResetFrame,sum_z), RR_PLACEMENT=offsetof(RaceRoadResetFrame,placement), RR_POSITION_Y=offsetof(RaceRoadResetFrame,position_y), RR_SAMPLE_COUNT=offsetof(RaceRoadResetFrame,sample_count) };
    __asm {
        sub esp, 0x34
        xor ecx, ecx
        mov dword ptr [esp + RR_SUM_X], ecx
        push ebx
        push esi
        mov edx, dword ptr [g_ActiveVehicleIndex]
        push edi
        mov eax, edx
        shl edx, 8
        push ebp
        add edx, eax
        mov dword ptr [esp + RR_SUM_Z + 16], ecx
        mov dword ptr [esp + RR_SAMPLE_COUNT + 16], ecx
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edi, dword ptr [eax + ebp*4 + 0x364]
        mov eax, edi
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_TrackSplineCount]
        mov esi, eax
        lea eax, [eax + 2]
        cmp eax, edx
        jge fallback_road
        test edi, edi
        jl select_reverse_road
        lea eax, [edi + edi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        fld qword ptr [edx + eax*8 + 0x34]
        fsub qword ptr [g_raceRoadResetQuarterTurn]
        mov ebx, dword ptr [edx + eax*8 + 0x30]
        lea eax, [edx + eax*8]
        mov dword ptr [esp + RR_SECTION + 16], ebx
        fcom qword ptr [g_raceRoadResetZero]
        fstp qword ptr [esp + RR_HEADING + 16]
        fnstsw ax
        test ah, 1
        je select_geometry
        jmp wrap_road_heading
    select_reverse_road:
        lea eax, [esi + esi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        fld qword ptr [edx + eax*8 + 0x40]
        fsub qword ptr [g_raceRoadResetQuarterTurn]
        lea ebx, [edx + eax*8 + 0x3c]
        lea eax, [edx + eax*8]
        fcom qword ptr [g_raceRoadResetZero]
        mov edx, dword ptr [ebx]
        mov dword ptr [esp + RR_SECTION + 16], edx
        fstp qword ptr [esp + RR_HEADING + 16]
        fnstsw ax
        test ah, 1
        je reverse_road_marker
        fld qword ptr [esp + RR_HEADING + 16]
        fadd qword ptr [g_raceRoadResetTurn]
        fstp qword ptr [esp + RR_HEADING + 16]
    reverse_road_marker:
        mov eax, dword ptr [esp + RR_SECTION + 16]
        cmp eax, 0x2710
        jne skip_road_gaps
        lea eax, [edi + edi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        fld qword ptr [edx + eax*8 + 0x34]
        fsub qword ptr [g_raceRoadResetQuarterTurn]
        mov ebp, dword ptr [edx + eax*8 + 0x30]
        lea eax, [edx + eax*8]
        mov dword ptr [esp + RR_SECTION + 16], ebp
        fcom qword ptr [g_raceRoadResetZero]
        fstp qword ptr [esp + RR_HEADING + 16]
        fnstsw ax
        test ah, 1
        je skip_road_gaps
        fld qword ptr [esp + RR_HEADING + 16]
        fadd qword ptr [g_raceRoadResetTurn]
        fstp qword ptr [esp + RR_HEADING + 16]
    skip_road_gaps:
        mov eax, dword ptr [esp + RR_SECTION + 16]
        cmp eax, -2
        jne select_geometry
        xor eax, eax
    reset_phase_03:
        mov edx, dword ptr [ebx + 0x18]
        add ebx, 0x18
        inc eax
        cmp edx, -2
        je reset_phase_03
        add eax, esi
        mov edx, dword ptr [g_pTrackRoadSequence]
        lea eax, [eax + eax*2]
        fld qword ptr [edx + eax*8 + 0x34]
        fsub qword ptr [g_raceRoadResetQuarterTurn]
        mov ebx, dword ptr [edx + eax*8 + 0x30]
        lea eax, [edx + eax*8]
        mov dword ptr [esp + RR_SECTION + 16], ebx
        fcom qword ptr [g_raceRoadResetZero]
        fstp qword ptr [esp + RR_HEADING + 16]
        fnstsw ax
        test ah, 1
        je select_geometry
        jmp wrap_road_heading
    fallback_road:
        mov eax, dword ptr [g_pTrackRoadSequence]
        fld qword ptr [eax + 4]
        fsub qword ptr [g_raceRoadResetQuarterTurn]
        mov edx, dword ptr [eax]
        mov dword ptr [esp + RR_SECTION + 16], edx
        fcom qword ptr [g_raceRoadResetZero]
        fstp qword ptr [esp + RR_HEADING + 16]
        fnstsw ax
        test ah, 1
        je select_geometry
    wrap_road_heading:
        fld qword ptr [esp + RR_HEADING + 16]
        fadd qword ptr [g_raceRoadResetTurn]
        fstp qword ptr [esp + RR_HEADING + 16]
    select_geometry:
        mov edx, dword ptr [esp + RR_SECTION + 16]
        mov eax, dword ptr [g_pActivePLC]
        shl edx, 2
        lea edx, [edx + edx*4]
        add edx, eax
        mov eax, dword ptr [edx + 0xc]
        mov ebx, dword ptr [edx + 0x10]
        add eax, 0x6400
        mov dword ptr [esp + RR_WHEEL + 16], ebx
        mov ebp, dword ptr [g_pActiveMSH]
        mov dword ptr [esp + RR_POSITION + 16], eax
        mov eax, dword ptr [edx + 0x14]
        mov edx, dword ptr [edx + 4]
        add eax, 0x6400
        mov dword ptr [esp + RR_PLACEMENT + 16], eax
        mov eax, dword ptr [ebp + edx*4]
        lea edx, [ebp + edx*4]
        lea ebx, [eax + eax*2]
    }
road_reset_mesh_polygon_count:
    __asm {
        mov eax, dword ptr [edx + 4]
        test eax, eax
        /* Authenticated single-byte setup alignment before the LEA. */
        align 4
        lea esi, [edx + ebx*4 + 8]
        jle average_centroid
        mov dword ptr [esp + RR_SCRATCH + 16], eax
    polygon_centroid_loop:
        mov eax, dword ptr [esi + 4]
        mov ebp, dword ptr [esi + 8]
        lea edi, [eax + eax*2]
        lea ebx, [ebp + ebp*2]
        mov eax, dword ptr [esi + 0xc]
        mov ebp, dword ptr [esi]
        and ebp, 0xffff0000
        cmp ebp, 0x280000
        lea eax, [eax + eax*2]
        jae next_polygon
        mov ebp, dword ptr [edx + edi*4 + 8]
        add ebp, dword ptr [esp + RR_POSITION + 16]
        add dword ptr [esp + RR_SUM_X + 16], ebp
        mov ebp, dword ptr [edx + ebx*4 + 8]
        add ebp, dword ptr [esp + RR_POSITION + 16]
        add dword ptr [esp + RR_SUM_X + 16], ebp
        mov ebp, dword ptr [edx + eax*4 + 8]
        add ebp, dword ptr [esp + RR_POSITION + 16]
        add dword ptr [esp + RR_SUM_X + 16], ebp
        mov ebp, dword ptr [edx + edi*4 + 0xc]
        sub ecx, ebp
        mov edi, dword ptr [edx + edi*4 + 0x10]
        add ecx, dword ptr [esp + RR_WHEEL + 16]
        mov ebp, dword ptr [edx + ebx*4 + 0xc]
        sub ecx, ebp
        mov ebp, dword ptr [esp + RR_WHEEL + 16]
        add ecx, ebp
        mov ebp, dword ptr [edx + eax*4 + 0xc]
        sub ecx, ebp
        mov eax, dword ptr [edx + eax*4 + 0x10]
        add ecx, dword ptr [esp + RR_WHEEL + 16]
        mov ebp, dword ptr [esp + RR_PLACEMENT + 16]
        add edi, ebp
        mov ebp, dword ptr [esp + RR_SUM_Z + 16]
        add ebp, edi
        mov edi, dword ptr [edx + ebx*4 + 0x10]
        mov ebx, dword ptr [esp + RR_PLACEMENT + 16]
        mov dword ptr [esp + RR_SUM_Z + 16], ebp
        add edi, ebx
        add eax, ebx
        add ebp, edi
        mov dword ptr [esp + RR_SUM_Z + 16], ebp
        add ebp, eax
        mov eax, dword ptr [esp + RR_SAMPLE_COUNT + 16]
        mov dword ptr [esp + RR_SUM_Z + 16], ebp
        add eax, 3
        mov dword ptr [esp + RR_SAMPLE_COUNT + 16], eax
    next_polygon:
        add esi, 0x2c
        mov eax, dword ptr [esp + RR_SCRATCH + 16]
        dec eax
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        jne polygon_centroid_loop
    average_centroid:
        mov eax, dword ptr [esp + RR_SUM_X + 16]
        cdq
        idiv dword ptr [esp + RR_SAMPLE_COUNT + 16]
        mov dword ptr [esp + RR_SUM_X + 16], eax
        mov eax, ecx
        cdq
        idiv dword ptr [esp + RR_SAMPLE_COUNT + 16]
        mov dword ptr [esp + RR_POSITION_Y + 16], eax
        mov eax, dword ptr [esp + RR_SUM_Z + 16]
        cdq
        idiv dword ptr [esp + RR_SAMPLE_COUNT + 16]
        mov esi, eax
        mov edx, dword ptr [esp + RR_SECTION + 16]
        mov eax, dword ptr [esp + RR_POSITION_Y + 16]
        add eax, 0xfa
        lea ecx, [edx + edx*2]
        shl ecx, 2
        mov dword ptr [esp + RR_POSITION_Y + 16], eax
        mov eax, dword ptr [g_TrackSegmentTable]
        mov dword ptr [esp + RR_PLACEMENT + 16], ecx
        fild dword ptr [esp + RR_SUM_X + 16]
        mov edx, dword ptr [eax + ecx]
        mov eax, dword ptr [g_lisaCamera]
        xor ecx, ecx
        mov dword ptr [g_lisaVisibilityRegion], edx
        mov dword ptr [eax + 0x38], ecx
        mov eax, dword ptr [g_lisaCamera]
        fstp qword ptr [eax]
        mov eax, dword ptr [esp + RR_POSITION_Y + 16]
        mov edx, dword ptr [g_lisaCamera]
        add eax, 0x1f4
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        fild dword ptr [esp + RR_SCRATCH + 16]
        mov dword ptr [esp + RR_SCRATCH + 16], esi
        fild dword ptr [esp + RR_SCRATCH + 16]
        fxch st(1)
        fstp qword ptr [edx + 8]
        fstp qword ptr [esp + RR_POSITION + 16]
        mov edx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + RR_POSITION + 4 + 16]
        mov ebx, dword ptr [esp + RR_POSITION + 16]
        mov dword ptr [edx + 0x14], eax
        mov dword ptr [edx + 0x10], ebx
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x18], ecx
        mov dword ptr [eax + 0x1c], 0x408a9000
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x20], ecx
        mov dword ptr [eax + 0x24], ecx
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x28], ecx
        mov dword ptr [eax + 0x2c], ecx
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x7c], ecx
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [g_pVehicleConfigs]
        lea ebx, [edx + edx*4]
        mov edx, dword ptr [eax + ebx*8 + 0x58]
        mov dword ptr [ecx + 0x80], edx
        mov eax, dword ptr [g_ActiveVehicleIndex]
        lea edx, [eax + eax*4]
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [g_pVehicleConfigs]
        lea ebx, [edx + edx*4]
        mov edx, dword ptr [eax + ebx*8 + 0x5c]
        mov dword ptr [ecx + 0x84], edx
        mov eax, dword ptr [g_ActiveVehicleIndex]
        lea edx, [eax + eax*4]
        mov eax, dword ptr [g_pVehicleConfigs]
        lea ebx, [edx + edx*4]
        fld qword ptr [eax + ebx*8 + 0x60]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x88], eax
        call sub_00448C30
        mov eax, dword ptr [esp + RR_POSITION_Y + 16]
        push 0x32
        mov ecx, dword ptr [esp + RR_SUM_X + 20]
        push -1
        push esi
        push eax
        push ecx
        call sub_00427DC0
        add esp, 0x14
        mov edi, eax
        cmp dword ptr [eax], -1
        jne publish_contact_packet
        mov eax, dword ptr [esp + RR_SUM_X + 16]
        push 0x32
        sub eax, 0x14
        push -1
        mov ecx, dword ptr [esp + RR_POSITION_Y + 24]
        push esi
        mov dword ptr [esp + RR_SUM_X + 28], eax
        push ecx
        push eax
        call sub_00427DC0
        add esp, 0x14
        mov edi, eax
        cmp dword ptr [eax], -1
        jne publish_contact_packet
        push offset g_raceRoadResetGroundError
        call Log_Printf
        add esp, 4
    publish_contact_packet:
        xor ecx, ecx
    reset_phase_11:
        xor eax, eax
    reset_phase_12:
        mov ebx, dword ptr [edi + eax*4]
        mov ebp, dword ptr [g_ActiveVehicleIndex]
        mov edx, ebp
        shl ebp, 8
        add ebp, edx
        lea ebp, [ebp + ebp*8]
        lea ebp, [edx + ebp*2]
        mov edx, dword ptr [g_pGameRacerStates]
        add ebp, eax
        inc eax
        add ebp, ecx
        cmp eax, 0x10
        mov dword ptr [edx + ebp*4 + 0x170], ebx
        jl reset_phase_12
        add ecx, 0x10
        cmp ecx, 0x40
        jl reset_phase_11
        fild dword ptr [edi + 8]
        mov ebx, dword ptr [edi + 0x18]
        mov edx, dword ptr [edi + 0x10]
        mov eax, dword ptr [edi + 0x24]
        sub esi, ebx
        fild dword ptr [edi + 0xc]
        sub eax, ebx
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        mov eax, dword ptr [edi + 0x1c]
        fild dword ptr [esp + RR_SCRATCH + 16]
        sub eax, edx
        mov dword ptr [esp + RR_SCRATCH + 16], esi
        fild dword ptr [esp + RR_SCRATCH + 16]
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        mov eax, dword ptr [esp + RR_SUM_X + 16]
        sub eax, edx
        fsubp st(1), st(0)
        fild dword ptr [esp + RR_SCRATCH + 16]
        fxch st(2)
        fmulp st(1), st(0)
        fild dword ptr [edi + 4]
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        mov eax, dword ptr [edi + 0x20]
        sub eax, dword ptr [edi + 0x14]
        fild dword ptr [esp + RR_SCRATCH + 16]
        mov dword ptr [esp + RR_SCRATCH + 16], eax
        fsubp st(3), st(0)
        fild dword ptr [esp + RR_SCRATCH + 16]
        fxch st(1)
        fmulp st(3), st(0)
        fmul st(0), st(3)
        fxch st(2)
        faddp st(1), st(0)
        fild dword ptr [edi + 0x14]
        fxch st(2)
        faddp st(1), st(0)
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, eax
        fdivrp st(2), st(0)
        shl eax, 8
        mov ebp, dword ptr [g_pGameRacerStates]
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        lea eax, [ebp + eax*4]
        cmp dword ptr [eax + 0x558], 0
        faddp st(1), st(0)
        fstp qword ptr [esp + RR_SCRATCH + 16]
        je reset_racer_state
        mov dword ptr [eax + 0x55c], 0
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4 + 4]
        cmp eax, 2
        jne clear_secondary_mesh_state
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne replace_body_mesh
    clear_secondary_mesh_state:
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx*4 + 0x560], 0
    replace_body_mesh:
        push 0
        mov eax, dword ptr [g_ActiveVehicleIndex]
        add ax, 0x64
        push -1
        push 0
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        push eax
        mov edx, dword ptr [g_pGamePlayers]
        push 1
        lea eax, [ecx + ecx*8]
        mov ebx, dword ptr [g_pRaceCarDescriptors5DB02C]
        lea ecx, [ecx + eax*2]
        mov eax, dword ptr [edx + ecx*4]
        mov ecx, dword ptr g_ghostCarModels5DB000[eax*4]
        mov eax, dword ptr [g_ActiveVehicleIndex]
        shl eax, 5
        push ecx
        add eax, ebx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        test eax, eax
        je rebuild_wheel_vertices
        push offset g_raceRoadResetMeshError
        call Log_Printf
        add esp, 4
    rebuild_wheel_vertices:
        xor ecx, ecx
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov edx, eax
        shl eax, 6
        add eax, edx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        shl eax, 7
        mov ebx, dword ptr [g_pGamePlayers]
        add eax, offset g_raceWheelGeometryScratch + 8
        mov dword ptr [esp + RR_WHEEL + 16], eax
        lea eax, [edx + edx*8]
        lea edx, [edx + eax*2]
        lea edx, [ebx + edx*4]
    reset_phase_16:
        mov eax, dword ptr [edx]
        xor esi, esi
        lea eax, [ecx + eax*4]
        mov edi, dword ptr g_ghostWheelModels552E60[eax*4]
        lea ebx, [eax + eax*2]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        cmp dword ptr [eax + ebx*4], esi
        jle reset_phase_18
        add edi, 8
        mov ebx, dword ptr [esp + RR_WHEEL + 16]
    reset_phase_17:
        mov eax, dword ptr [edx]
        add edi, 0xc
        lea ebp, [ecx + eax*4]
        add ebx, 0xc
        inc esi
        mov eax, dword ptr g_ghostWheelOffsetX5533B0[ebp*4]
        mov ebp, dword ptr [edi - 0xc]
        add eax, ebp
        mov dword ptr [ebx - 0xc], eax
        mov eax, dword ptr [edi - 8]
        mov dword ptr [ebx - 8], eax
        mov ebp, dword ptr [edx]
        lea eax, [ecx + ebp*4]
        mov ebp, dword ptr [edi - 4]
        mov eax, dword ptr g_ghostWheelOffsetZ553300[eax*4]
        add eax, ebp
        mov dword ptr [ebx - 4], eax
        mov eax, dword ptr [edx]
        lea ebp, [ecx + eax*4]
        lea eax, [ebp + ebp*2]
        mov ebp, dword ptr [g_pRaceWheelModelGeometry563DA4]
        cmp dword ptr [ebp + eax*4], esi
        jg reset_phase_17
    reset_phase_18:
        mov eax, dword ptr [esp + RR_WHEEL + 16]
        inc ecx
        add eax, 0x820
        cmp ecx, 4
        mov dword ptr [esp + RR_WHEEL + 16], eax
        jl reset_phase_16
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx*4 + 0x558], 0
    reset_racer_state:
        fild dword ptr [esp + RR_SUM_X + 16]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        fild dword ptr [esp + RR_POSITION_Y + 16]
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fxch st(1)
        fstp qword ptr [eax + ebx*4]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fstp qword ptr [eax + ebx*4 + 8]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        mov ebx, dword ptr [esp + RR_POSITION + 16]
        add edx, eax
        lea ecx, [edx + edx*8]
        lea edx, [eax + ecx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + RR_POSITION + 4 + 16]
        mov dword ptr [ecx + edx*4 + 0x14], eax
        mov dword ptr [ecx + edx*4 + 0x10], ebx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ecx, [edx + edx*8]
        lea edx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        xor ecx, ecx
        mov dword ptr [eax + edx*4 + 0x18], ecx
        mov dword ptr [eax + edx*4 + 0x1c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x20], ecx
        mov dword ptr [eax + edx*4 + 0x24], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x28], ecx
        mov dword ptr [eax + edx*4 + 0x2c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x30], ecx
        mov dword ptr [eax + edx*4 + 0x34], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x38], ecx
        mov dword ptr [eax + edx*4 + 0x3c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x40], ecx
        mov dword ptr [eax + edx*4 + 0x44], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x108], ecx
        mov dword ptr [eax + edx*4 + 0x10c], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        mov ebx, dword ptr [esp + RR_HEADING + 16]
        add esi, eax
        lea edx, [esi + esi*8]
        lea esi, [eax + edx*2]
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + RR_HEADING + 4 + 16]
        mov dword ptr [edx + esi*4 + 0xfc], eax
        mov dword ptr [edx + esi*4 + 0xf8], ebx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x100], ecx
        mov dword ptr [eax + edx*4 + 0x104], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x110], ecx
        mov dword ptr [eax + edx*4 + 0x114], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edx*4 + 0x5b0]
        fld qword ptr [eax + edx*4 + 0xf8]
        fcos
        lea edx, [eax + edx*4]
        fmulp st(1), st(0)
        fsubr qword ptr [edx]
        fstp qword ptr [edx + 0x48]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edx*4 + 0x5b0]
        fld qword ptr [eax + edx*4 + 0xf8]
        fsin
        lea edx, [eax + edx*4]
        fmulp st(1), st(0)
        fsubr qword ptr [edx + 0x10]
        fstp qword ptr [edx + 0x50]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edx*4 + 0x5ac]
        fld qword ptr [eax + edx*4 + 0xf8]
        fcos
        lea edx, [eax + edx*4]
        fmulp st(1), st(0)
        fadd qword ptr [edx]
        fstp qword ptr [edx + 0x68]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edx*4 + 0x5ac]
        fld qword ptr [eax + edx*4 + 0xf8]
        fsin
        lea edx, [eax + edx*4]
        fmulp st(1), st(0)
        fadd qword ptr [edx + 0x10]
        fstp qword ptr [edx + 0x70]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x58], ecx
        mov dword ptr [eax + edx*4 + 0x5c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x60], ecx
        mov dword ptr [eax + edx*4 + 0x64], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x78], ecx
        mov dword ptr [eax + edx*4 + 0x7c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x80], ecx
        mov dword ptr [eax + edx*4 + 0x84], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea edx, [esi + esi*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, 0xffffffff
        mov dword ptr [eax + ebx*4 + 0x150], edx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x154], edx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x158], edx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        fld qword ptr [esp + RR_SCRATCH + 16]
        fchs
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x15c], edx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fst qword ptr [eax + ebp*4 + 0x120]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fstp qword ptr [eax + ebp*4 + 0x128]
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea edx, [esi + esi*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, 1
        mov dword ptr [eax + ebx*4 + 0x270], edx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x344], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x348], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x34c], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ebx, [esi + esi*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x27c], edx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov ebx, dword ptr [g_pGamePlayers]
        lea eax, [edx + edx*8]
        lea edx, [edx + eax*2]
        mov dword ptr [ebx + edx*4 + 0x10], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x350], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x298], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x29c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x118], ecx
        mov dword ptr [eax + edx*4 + 0x11c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x274], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x278], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x288], ecx
        mov dword ptr [eax + edx*4 + 0x28c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x2f8], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x33c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x344], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x348], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        mov edx, dword ptr [esp + RR_PLACEMENT + 16]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x34c], ecx
        mov ebx, dword ptr [g_roadPlacementLookup553784]
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        mov ebp, dword ptr [ebx + edx]
        add esi, eax
        lea edx, [esi + esi*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx*4 + 0x364], ebp
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [eax + edx*4 + 0x364]
        mov dword ptr [eax + edx*4 + 0x368], ebx
        lea edx, [eax + edx*4]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x88], ecx
        mov dword ptr [eax + edx*4 + 0x8c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x90], ecx
        mov dword ptr [eax + edx*4 + 0x94], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0x98], ecx
        mov dword ptr [eax + edx*4 + 0x9c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0xa0], ecx
        mov dword ptr [eax + edx*4 + 0xa4], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0xb0], ecx
        mov dword ptr [eax + edx*4 + 0xb4], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0xb8], ecx
        mov dword ptr [eax + edx*4 + 0xbc], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + edx*4 + 0xc0], ecx
        mov dword ptr [eax + edx*4 + 0xc4], ecx
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov edx, eax
        mov edi, dword ptr [g_pGameRacerStates]
        shl eax, 8
        add eax, edx
        lea ebx, [eax + eax*8]
        lea eax, [edx + ebx*2]
        fld qword ptr [edi + eax*4 + 0x108]
        fmul qword ptr [g_raceRoadResetAngleDegrees]
        lea eax, [edi + eax*4]
        fadd qword ptr [eax + 0xb8]
        fmul qword ptr [g_raceRoadResetAngleUnits]
        fstp qword ptr [eax + 0x584]
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov edi, dword ptr [g_pGameRacerStates]
        mov edx, eax
        shl eax, 8
        add eax, edx
        lea ebx, [eax + eax*8]
        lea eax, [edx + ebx*2]
        fld qword ptr [edi + eax*4 + 0x110]
        fmul qword ptr [g_raceRoadResetAngleDegrees]
        fadd qword ptr [edi + eax*4 + 0xc0]
        fmul qword ptr [g_raceRoadResetAngleUnits]
        fstp qword ptr [edi + eax*4 + 0x58c]
        mov esi, dword ptr [g_ActiveVehicleIndex]
        lea eax, [edi + eax*4]
        lea edx, [esi + esi*4]
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_pVehicleConfigs]
        mov dword ptr [edx + eax*8 + 0xc0], ecx
        mov dword ptr [edx + eax*8 + 0xc4], ecx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea edx, [esi + esi*8]
        lea esi, [eax + edx*2]
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, edi
        mov ebx, dword ptr [g_pVehicleCameraStates]
        shl edi, 3
        sub edi, eax
        lea edi, [eax + edi*4]
        mov eax, dword ptr [edx + esi*4 + 0xfc]
        shl edi, 4
        mov dword ptr [edi + ebx + 0x2c], eax
        mov edx, dword ptr [edx + esi*4 + 0xf8]
        mov dword ptr [edi + ebx + 0x28], edx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        shl edx, 4
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov dword ptr [edx + eax + 0x30], ecx
        mov dword ptr [edx + eax + 0x34], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebp*4]
        fmul qword ptr [g_raceRoadResetCameraScale]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        fstp qword ptr [edx + eax + 0x68]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebp*4 + 0x10]
        fmul qword ptr [g_raceRoadResetCameraScale]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        fstp qword ptr [edx + eax + 0x70]
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0x78], ecx
        mov dword ptr [edx + eax + 0x7c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0x80], ecx
        mov dword ptr [edx + eax + 0x84], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        shl edx, 4
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov dword ptr [edx + eax + 0x88], ecx
        mov dword ptr [edx + eax + 0x8c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0x90], ecx
        mov dword ptr [edx + eax + 0x94], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0x98], ecx
        mov dword ptr [edx + eax + 0x9c], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0xac], ecx
        mov dword ptr [edx + eax + 0xb0], ecx
        mov edx, dword ptr [g_ActiveVehicleIndex]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl edx, 4
        mov dword ptr [edx + eax + 0xd4], ecx
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        push ecx
        call sub_0043D540
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x34
        ret
    }
}

#include "race_dynamics_leaves.h"
const double g_raceDynamicsLandingMargin = 5.0; /* VA00479BA8 */
const double g_raceDynamicsTrackingStep = 0.013888888888888888; /* VA00479BB0 */

/* @original sub_00423EA0 (IGN_WIN.EXE @ 0x00423EA0, original source unknown) */
__declspec(naked)
void sub_00423EA0(int32_t index)
{
    __asm {
        mov eax, [esp+4]
        push ebx
        mov ecx, eax
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx+ecx*8]
        mov ecx, [g_pGameRacerStates]
        lea eax, [eax+edx*2]
        lea edx, [eax*4]
        add ecx, edx
        fld qword ptr [ecx+0x120]
        fadd qword ptr [g_raceDynamicsLandingMargin]
        fcomp qword ptr [ecx+8]
        fnstsw ax
        test ah, 0x41
        jne landing_exit
        mov eax, [ecx+0x270]
        cmp eax, 1
        jne landing_exit
        mov dword ptr [ecx+0x270], 0
        mov eax, [g_pGameRacerStates]
        mov dword ptr [eax+edx+0x278], 1
    landing_exit:
        pop ebx
        ret
    }
}

/* @original sub_00423F00 (IGN_WIN.EXE @ 0x00423F00, original source unknown) */
__declspec(naked)
void sub_00423F00(int32_t index)
{
    __asm {
        mov eax, [esp+4]
        push ebx
        push ebp
        mov ecx, eax
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx+ecx*8]
        mov ecx, [g_pGameRacerStates]
        lea ebx, [eax+edx*2]
        mov ebp, [ecx+ebx*4+0x4848]
        test ebp, ebp
        jne tracking_exit
        lea ecx, [eax*8]
        sub ecx, eax
        lea ecx, [eax+ecx*4]
        mov eax, [g_pVehicleCameraStates]
        shl ecx, 4
        add eax, ecx
        fld qword ptr [eax+0x78]
        fmul qword ptr [g_raceDynamicsTrackingStep]
        fadd qword ptr [eax+0x68]
        fstp qword ptr [eax+0x68]
        mov eax, [g_pVehicleCameraStates]
        add eax, ecx
        fld qword ptr [eax+0x80]
        fmul qword ptr [g_raceDynamicsTrackingStep]
        fadd qword ptr [eax+0x70]
        fstp qword ptr [eax+0x70]
    tracking_exit:
        pop ebp
        pop ebx
        ret
    }
}

/* @original sub_0040FEE0 (IGN_WIN.EXE @ 0x0040FEE0, original source unknown) */
__declspec(naked)
void sub_0040FEE0(RaceDynamicsCameraView *camera, double scale)
{
    enum { RD_X=offsetof(RaceDynamicsFrame,x), RD_Z=offsetof(RaceDynamicsFrame,z), RD_SIN=offsetof(RaceDynamicsFrame,sine), RD_COS=offsetof(RaceDynamicsFrame,cosine), RD_SCALE=offsetof(RaceDynamicsEntry,scale)+sizeof(RaceDynamicsFrame)+4 };
    __asm {
        mov edx, [esp+4]
        sub esp, 32
        push ebx
        mov eax, [edx+0x6c]
        mov ecx, [edx+0x68]
        mov ebx, [edx+0x74]
        fld qword ptr [edx+0x28]
        add edx, 0xf0
        mov [esp+RD_X+8], eax
        fld st(0)
        fcos
        mov [esp+RD_Z+8], ebx
        mov eax, [edx-0x80]
        mov [esp+RD_X+4], ecx
        mov [esp+RD_Z+4], eax
        mov ecx, 4
        lea eax, [edx+0x48]
        fstp qword ptr [esp+RD_COS+4]
        fsin
        fstp qword ptr [esp+RD_SIN+4]
        fld qword ptr [esp+RD_SCALE]
    point_loop:
        fld qword ptr [edx]
        fld qword ptr [edx+0x20]
        fld qword ptr [esp+RD_COS+4]
        fmul st(0), st(2)
        fld qword ptr [esp+RD_SIN+4]
        fmul st(0), st(2)
        fxch st(2)
        fmul qword ptr [esp+RD_COS+4]
        fxch st(1)
        fsub st(0), st(2)
        fxch st(3)
        fmul qword ptr [esp+RD_SIN+4]
        fxch st(2)
        fstp st(0)
        fld qword ptr [esp+RD_X+4]
        fadd st(0), st(3)
        fxch st(2)
        fadd st(0), st(1)
        fxch st(3)
        fmul st(0), st(4)
        fxch st(2)
        fstp qword ptr [eax]
        fxch st(2)
        fst st(2)
        fadd qword ptr [esp+RD_Z+4]
        fxch st(1)
        fadd qword ptr [esp+RD_X+4]
        fxch st(2)
        fmul st(0), st(3)
        fxch st(1)
        fstp qword ptr [eax+8]
        fadd qword ptr [esp+RD_Z+4]
        fxch st(1)
        fstp qword ptr [eax+0x40]
        fstp qword ptr [eax+0x48]
        add eax, 16
        add edx, 8
        dec ecx
        jne point_loop
        fstp st(0)
        pop ebx
        add esp, 32
        ret
    }
}

#include "race_collision_capture.h"
const double g_raceCollisionAverage = 0.5; /* VA00479C00 */
const double g_raceCollisionVolumeScale = 30.0; /* VA00479C08 */
const double g_raceCollisionContactFixed = 22282.24; /* VA00479C10 */
const double g_raceCollisionFixed = 1024.0; /* VA00479C18 */
const double g_raceCollisionSpread = 6.0; /* VA00479C20 */
const double g_raceCollisionBias = 3.0; /* VA00479C28 */
const double g_raceCollisionSpinRange = 100.0; /* VA00479C30 */
const double g_raceCollisionSpinBias = 50.0; /* VA00479C38 */
const double g_raceCaptureOrigin = 25600.0; /* VA0047AD38 */
const double g_raceCaptureHeightOffset = 5000.0; /* VA0047AD40 */
const double g_raceCaptureAngleScale = 1024.0; /* VA0047AD48 */

/* @original sub_004242B0 (IGN_WIN.EXE @ 0x004242B0, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_capture.md. */
__declspec(naked)
void sub_004242B0(int32_t first_index, int32_t second_index)
{
    enum { RC_CAMERA=offsetof(RaceCollisionFrame,first_camera_offset), RC_RACER=offsetof(RaceCollisionFrame,second_racer_offset), RC_REMAIN=offsetof(RaceCollisionFrame,remaining) };
    __asm {
        sub esp, 0xc
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        mov edi, dword ptr [esp + 0x20]
        push ebp
        lea eax, [esi*8]
        sub eax, esi
        lea eax, [esi + eax*4]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        shl eax, 4
        mov dword ptr [esp + RC_CAMERA + 16], eax
        lea eax, [edi*8]
        sub eax, edi
        lea eax, [edi + eax*4]
        shl eax, 4
        fld qword ptr [eax + ecx + 0x1b8]
        mov eax, dword ptr [esp + RC_CAMERA + 16]
        fadd qword ptr [ecx + eax + 0x1b8]
        fabs
        fmul qword ptr [g_raceCollisionAverage]
        fmul qword ptr [g_raceCollisionVolumeScale]
        call _ftol
        cmp eax, 0x10000
        jle collision_sound
        mov eax, 0x10000
    collision_sound:
        mov ecx, esi
        shl ecx, 8
        add ecx, esi
        sub esp, 4
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_pGameRacerStates]
        sub esp, 4
        /* Authenticated original scheduling NOP at0042432E; not extent padding. */
        nop
        lea ebx, [esi + edx*2]
        /* Authenticated original scheduling NOP at00424332; not extent padding. */
        nop
        push 0
        push 0x55f0
        lea esi, [ebx*4]
        push eax
        add ecx, esi
        push 0
        push 0
        push 2
        fld qword ptr [ecx + 0x10]
        fld qword ptr [ecx]
        fxch st(1)
        fstp dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        mov eax, edi
        shl eax, 8
        add eax, edi
        mov dword ptr [esp + RC_REMAIN + 16], 6
        lea ecx, [eax + eax*8]
        lea edx, [edi + ecx*2]
        shl edx, 2
        mov dword ptr [esp + RC_RACER + 16], edx
    collision_particle_loop:
        mov dword ptr [g_raceParticleScratch], 5
        mov edi, dword ptr [g_pVehicleCameraStates]
        add edi, dword ptr [esp + RC_CAMERA + 16]
        fld qword ptr [edi + 0x1c0]
        fmul qword ptr [g_raceCollisionContactFixed]
        call _ftol
        mov ebx, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebx, dword ptr [esp + RC_RACER + 16]
        add ebp, esi
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebx + 8]
        fadd qword ptr [ebp + 8]
        fmul qword ptr [g_raceCollisionAverage]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [edi + 0x1c8]
        fmul qword ptr [g_raceCollisionContactFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionSpread]
        fld qword ptr [ebx + 0x640]
        fadd qword ptr [ebp + 0x640]
        fmul qword ptr [g_raceCollisionAverage]
        faddp st(1), st(0)
        fsub qword ptr [g_raceCollisionBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionBias]
        fadd qword ptr [g_raceCollisionBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 20], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionSpread]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + RC_RACER + 16]
        fld qword ptr [edx + ecx + 0x648]
        fadd qword ptr [edx + esi + 0x648]
        fmul qword ptr [g_raceCollisionAverage]
        faddp st(1), st(0)
        fsub qword ptr [g_raceCollisionBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 28], 0x400
        mov dword ptr [g_raceParticleScratch + 32], 0xfffffd9a
        mov dword ptr [g_raceParticleScratch + 36], 0
        mov dword ptr [g_raceParticleScratch + 40], 0
        mov dword ptr [g_raceParticleScratch + 44], 0
        mov dword ptr [g_raceParticleScratch + 24], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionSpinRange]
        fsub qword ptr [g_raceCollisionSpinBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionSpinRange]
        fsub qword ptr [g_raceCollisionSpinBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_raceCollisionSpinRange]
        fsub qword ptr [g_raceCollisionSpinBias]
        fmul qword ptr [g_raceCollisionFixed]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 56], eax
        mov dword ptr [g_raceParticleScratch + 60], 0
        mov dword ptr [g_raceParticleScratch + 64], 1
        mov dword ptr [g_raceParticleScratch + 68], 0
        mov dword ptr [g_raceParticleScratch + 72], 0
        mov dword ptr [g_raceParticleScratch + 76], 0xf
        call sub_00434380
        mov ecx, dword ptr [esp + RC_REMAIN + 20]
        add esp, 4
        dec ecx
        mov dword ptr [esp + RC_REMAIN + 16], ecx
        jne collision_particle_loop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0xc
        ret
    }
}

/* @original sub_00445C10 (IGN_WIN.EXE @ 0x00445C10, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_capture.md. */
__declspec(naked)
void sub_00445C10(void)
{
    __asm {
        push ebx
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        push esi
        cmp eax, 1
        push edi
        je capture_exit
        fldz
        fcomp qword ptr [g_raceOrderingElapsedTime5285D8]
        fnstsw ax
        test ah, 0x41
        je capture_exit
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax]
        fsub qword ptr [g_raceCaptureOrigin]
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2], ax
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [eax + 0x354]
        test ebx, ebx
        jne capture_alternate_height
        fld qword ptr [eax + 8]
        jmp capture_height_convert
    capture_alternate_height:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + 8]
        fadd qword ptr [g_raceCaptureHeightOffset]
    capture_height_convert:
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2 + 2], ax
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + 0x10]
        fsub qword ptr [g_raceCaptureOrigin]
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2 + 4], ax
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + 0x10c]
        mov ecx, dword ptr [eax + 0x108]
        push edx
        push ecx
        call Math_NormalizeAngleRadians
        fmul qword ptr [g_raceCaptureAngleScale]
        add esp, 8
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2 + 6], ax
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + 0xfc]
        mov ecx, dword ptr [eax + 0xf8]
        push edx
        push ecx
        call Math_NormalizeAngleRadians
        fmul qword ptr [g_raceCaptureAngleScale]
        add esp, 8
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2 + 8], ax
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x114]
        mov edx, dword ptr [ecx + 0x110]
        push eax
        push edx
        call Math_NormalizeAngleRadians
        fmul qword ptr [g_raceCaptureAngleScale]
        add esp, 8
        call _ftol
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov ecx, edx
        shl edx, 3
        sub edx, ecx
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [ecx + edx*2 + 0xa], ax
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x374]
        mov eax, dword ptr [g_TrackSplineCount]
        add eax, 0xa
        imul ecx, eax
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + 0x364]
        cdq
        xor eax, edx
        sub eax, edx
        mov edi, eax
        mov eax, dword ptr [g_TrackSplineCount]
        cdq
        lea esi, [edi + ecx]
        and edx, 3
        add eax, edx
        sar eax, 2
        cmp eax, edi
        jg capture_progress
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + 0x378]
        test edx, edx
        jne capture_progress
        mov esi, ecx
    capture_progress:
        mov ecx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, ecx
        shl ecx, 3
        sub ecx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [eax + ecx*2 + 0xc], si
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        inc edx
        mov dword ptr [g_raceOrderingTrackIndex552F54], edx
        cmp edx, 0x5460
        jl capture_exit
        mov dword ptr [g_raceOrderingTrackIndex552F54], 0
        mov dword ptr [g_variable5530B8], 1
    capture_exit:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

#include "race_vertical_body.h"
const double g_raceVerticalSlowLimit = 50.0; /* VA00479B30 */
const double g_raceVerticalSlopeLimit = 4.0; /* VA00479B38 */
const double g_raceVerticalSlopeScale = 0.05; /* VA00479B48 */
const double g_raceVerticalGravity = 0.2; /* VA00479B50 */
const double g_raceVerticalRideHeight = 5.0; /* VA00479B58 */
const double g_raceVerticalBounceThreshold = 8.0; /* VA00479B60 */
const double g_raceVerticalHardBounce = -0.2; /* VA00479B68 */
const double g_raceVerticalSoftBounce = 0.5; /* VA00479B70 */
const double g_raceVerticalBounceFloor = -15.0; /* VA00479B78 */
const double g_raceVerticalFatalSlope = -35.0; /* VA00479B80 */
const double g_raceVerticalFixed = 1024.0; /* VA00479B88 */
const double g_raceVerticalVolumeScale = 64.0; /* VA00479B90 */
const double g_raceVerticalVolumeBias = 4096.0; /* VA00479B98 */
const double g_raceBodyAccelerationMaximum = 0.5; /* VA00479BB8 */
const double g_raceBodyAccelerationMinimum = -0.5; /* VA00479BC0 */
const double g_raceBodyTurn = 6.2831853071796; /* VA00479BC8 */
const double g_raceBodyLateralScale = -3.0; /* VA00479BD0 */
const double g_raceBodyLongitudinalScale = 3.0; /* VA00479BD8 */
const double g_raceBodyInnerProjection = 0.15; /* VA00479BE0 */
const double g_raceBodyProjectionX = 15.0; /* VA00479BE8 */
const double g_raceBodyProjectionY = 10.0; /* VA00479BF0 */
const double g_raceBodyOuterProjection = 0.4; /* VA00479BF8 */

/* @original sub_00423AA0 (IGN_WIN.EXE @ 0x00423AA0, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_vertical_body.md. */
__declspec(naked)
void sub_00423AA0(int32_t index)
{
    enum { VB_DELTA=offsetof(RaceVerticalFrame,delta), VB_SPILL=offsetof(RaceVerticalFrame,spill) };
    __asm {
        sub esp, 0x10
        push ebx
        push esi
        push edi
        push ebp
        mov edi, dword ptr [esp + 0x24]
        mov eax, edi
        shl eax, 8
        add eax, edi
        lea ecx, [eax + eax*8]
        lea edx, [edi + ecx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea esi, [edx*4]
        add ecx, esi
        fld qword ptr [ecx + 0x128]
        fsub qword ptr [ecx + 0x120]
        fld qword ptr [ecx + 0x118]
        fabs
        fxch st(1)
        fstp qword ptr [esp + VB_DELTA + 16]
        fcomp qword ptr [g_raceVerticalSlowLimit]
        fnstsw ax
        test ah, 1
        je capture_phase_0
        fld qword ptr [esp + VB_DELTA + 16]
        fabs
        fcomp qword ptr [g_raceVerticalSlopeLimit]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_0
        xor eax, eax
        mov dword ptr [esp + VB_DELTA + 16], eax
        mov dword ptr [esp + VB_DELTA + 20], eax
    capture_phase_0:
        fld qword ptr [ecx + 0x118]
        fmul qword ptr [g_raceVerticalSlopeScale]
        fabs
        fcomp qword ptr [esp + VB_DELTA + 16]
        fnstsw ax
        test ah, 1
        je capture_phase_1
        xor eax, eax
        mov dword ptr [esp + VB_DELTA + 16], eax
        mov dword ptr [esp + VB_DELTA + 20], eax
    capture_phase_1:
        fld qword ptr [ecx + 0x20]
        fadd qword ptr [g_raceVerticalGravity]
        fstp qword ptr [ecx + 0x20]
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, esi
        fld qword ptr [eax + 8]
        fsub qword ptr [eax + 0x20]
        fstp qword ptr [eax + 8]
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        fld qword ptr [ecx + 0x120]
        fadd qword ptr [g_raceVerticalRideHeight]
        fcom qword ptr [ecx + 8]
        fstp qword ptr [esp + VB_SPILL + 16]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_16
        mov eax, dword ptr [esp + VB_SPILL + 20]
        mov edx, dword ptr [esp + VB_SPILL + 16]
        mov dword ptr [ecx + 0xc], eax
        mov dword ptr [ecx + 8], edx
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x270]
        test eax, eax
        jne capture_phase_2
        mov eax, dword ptr [esp + VB_DELTA + 20]
        mov edx, dword ptr [esp + VB_DELTA + 16]
        mov dword ptr [ecx + 0x24], eax
        mov dword ptr [ecx + 0x20], edx
        jmp capture_phase_16
    capture_phase_2:
        cmp eax, 1
        jne capture_phase_16
        fld qword ptr [ecx + 0x20]
        fcomp qword ptr [g_raceVerticalBounceThreshold]
        add ecx, 0x20
        fnstsw ax
        fld qword ptr [ecx]
        test ah, 0x41
        jne capture_phase_3
        fmul qword ptr [g_raceVerticalHardBounce]
        jmp capture_phase_4
    capture_phase_3:
        fmul qword ptr [g_raceVerticalSoftBounce]
    capture_phase_4:
        fstp qword ptr [ecx]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi + 0x20]
        fcomp qword ptr [g_raceVerticalBounceFloor]
        lea ecx, [eax + esi + 0x20]
        fnstsw ax
        test ah, 1
        je capture_phase_5
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0xc02e0000
    capture_phase_5:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + esi + 0x270], 0
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + esi + 0x278], 1
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x170]
        cmp eax, 0x64
        je capture_phase_9
        cmp eax, 0x6e
        jl capture_phase_6
        cmp eax, 0x82
        jle capture_phase_7
    capture_phase_6:
        cmp eax, 0x14
        jl capture_phase_8
        cmp eax, 0x1e
        jge capture_phase_8
    capture_phase_7:
        mov eax, dword ptr [ecx + 0x274]
        cmp eax, 1
        je capture_phase_9
    capture_phase_8:
        fld qword ptr [esp + VB_DELTA + 16]
        fcomp qword ptr [g_raceVerticalFatalSlope]
        fnstsw ax
        test ah, 1
        je capture_phase_10
    capture_phase_9:
        mov ebx, 1
        mov dword ptr [ecx + 0x354], ebx
        mov dword ptr [g_raceParticleScratch], 3
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, esi
        fld qword ptr [ebp + 0x48]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebp + 0x50]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 16], edi
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 28], ebx
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        call sub_00434380
        add esp, 4
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + esi + 0x4844], 0xffffffff
    capture_phase_10:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x170]
        cmp eax, 0x65
        je capture_phase_13
        cmp eax, 0x82
        jl capture_phase_11
        cmp eax, 0x96
        jle capture_phase_12
    capture_phase_11:
        cmp eax, 0x1e
        jl capture_phase_14
        cmp eax, 0x28
        jge capture_phase_14
    capture_phase_12:
        mov eax, dword ptr [ecx + 0x274]
        cmp eax, 1
        jne capture_phase_14
    capture_phase_13:
        mov dword ptr [ecx + 0x358], 1
        mov dword ptr [g_raceParticleScratch], 7
        mov ebx, dword ptr [g_pGameRacerStates]
        add ebx, esi
        fld qword ptr [ebx + 0x48]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebx + 8]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebx + 0x50]
        fmul qword ptr [g_raceVerticalFixed]
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        mov dword ptr [g_raceParticleScratch + 16], edi
        call sub_00434380
        add esp, 4
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + esi + 0x4844], 0xfffffffe
    capture_phase_14:
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, esi
        fld qword ptr [edi + 0x20]
        fmul qword ptr [g_raceVerticalVolumeScale]
        fabs
        fadd qword ptr [g_raceVerticalVolumeBias]
        call _ftol
        cmp eax, 0x10000
        mov esi, eax
        jle capture_phase_15
        mov esi, 0x10000
    capture_phase_15:
        fld qword ptr [edi + 0x10]
        call _ftol
        fld qword ptr [edi]
        mov dword ptr [esp + VB_SPILL + 16], eax
        sub esp, 4
        fild dword ptr [esp + VB_SPILL + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + VB_SPILL + 20], eax
        sub esp, 4
        fild dword ptr [esp + VB_SPILL + 24]
        push 0
        push 0x55f0
        push esi
        push 0
        push 3
        push 2
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    capture_phase_16:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne capture_phase_18
        mov ecx, dword ptr [eax + 0x604]
        cmp ecx, 1
        jne capture_phase_18
        mov eax, 1
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle capture_phase_18
        mov ecx, 0x484c
        xor edx, edx
        mov esi, 0x409c2000
    capture_phase_17:
        mov edi, dword ptr [g_pGameRacerStates]
        add ecx, 0x484c
        inc eax
        mov dword ptr [edi + ecx - 0x4844], edx
        mov dword ptr [edi + ecx - 0x4840], esi
        cmp dword ptr [g_NumRacers], eax
        jg capture_phase_17
    capture_phase_18:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x10
        ret
    }
}

/* @original sub_00423F70 (IGN_WIN.EXE @ 0x00423F70, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_vertical_body.md. */
__declspec(naked)
void sub_00423F70(int32_t index)
{
    enum { BV_SPILL=offsetof(RaceBodyFrame,spill), BV_DZ=offsetof(RaceBodyFrame,dz), BV_DX=offsetof(RaceBodyFrame,dx) };
    __asm {
        mov edx, dword ptr [esp + 4]
        sub esp, 0x18
        mov eax, edx
        shl eax, 8
        push ebx
        push esi
        add eax, edx
        push edi
        mov esi, dword ptr [g_pGameRacerStates]
        push ebp
        lea ecx, [eax + eax*8]
        lea ebx, [edx + ecx*2]
        lea ecx, [ebx*4]
        add esi, ecx
        fld qword ptr [esi + 0x18]
        fsub qword ptr [esi + 0x30]
        fld qword ptr [esi + 0x28]
        fsub qword ptr [esi + 0x40]
        fxch st(1)
        fstp qword ptr [esp + BV_DX + 16]
        fstp qword ptr [esp + BV_DZ + 16]
        fld qword ptr [esp + BV_DX + 16]
        fcomp qword ptr [g_raceBodyAccelerationMaximum]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_0
        mov dword ptr [esp + BV_DX + 16], 0
        mov dword ptr [esp + BV_DX + 20], 0x3fe00000
    capture_phase_0:
        fld qword ptr [esp + BV_DX + 16]
        fcomp qword ptr [g_raceBodyAccelerationMinimum]
        fnstsw ax
        test ah, 1
        je capture_phase_1
        mov dword ptr [esp + BV_DX + 16], 0
        mov dword ptr [esp + BV_DX + 20], 0xbfe00000
    capture_phase_1:
        fld qword ptr [esp + BV_DZ + 16]
        fcomp qword ptr [g_raceBodyAccelerationMaximum]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_2
        mov dword ptr [esp + BV_DZ + 16], 0
        mov dword ptr [esp + BV_DZ + 20], 0x3fe00000
    capture_phase_2:
        fld qword ptr [esp + BV_DZ + 16]
        fcomp qword ptr [g_raceBodyAccelerationMinimum]
        fnstsw ax
        test ah, 1
        je capture_phase_3
        mov dword ptr [esp + BV_DZ + 16], 0
        mov dword ptr [esp + BV_DZ + 20], 0xbfe00000
    capture_phase_3:
        fld qword ptr [g_raceBodyTurn]
        fsub qword ptr [esi + 0xf8]
        fld st(0)
        fsin
        fmul qword ptr [esp + BV_DX + 16]
        fxch st(1)
        fcos
        fmul qword ptr [esp + BV_DZ + 16]
        fxch st(1)
        fstp qword ptr [esp + BV_SPILL + 16]
        fadd qword ptr [esp + BV_SPILL + 16]
        fld qword ptr [g_raceBodyTurn]
        fxch st(1)
        fmul qword ptr [g_raceBodyLateralScale]
        fadd qword ptr [esi + 0xb8]
        fstp qword ptr [esi + 0xb8]
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ecx
        fsub qword ptr [eax + 0xf8]
        fld st(0)
        fsin
        fmul qword ptr [esp + BV_DZ + 16]
        fxch st(1)
        fcos
        fmul qword ptr [esp + BV_DX + 16]
        fxch st(1)
        fstp qword ptr [esp + BV_SPILL + 16]
        fsubr qword ptr [esp + BV_SPILL + 16]
        fmul qword ptr [g_raceBodyLongitudinalScale]
        fadd qword ptr [eax + 0xc0]
        fstp qword ptr [eax + 0xc0]
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ecx
        fld qword ptr [eax + 0xd0]
        fmul qword ptr [eax + 0xc0]
        fstp qword ptr [eax + 0xc0]
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ecx
        fld qword ptr [eax + 0xc8]
        fmul qword ptr [eax + 0xb8]
        fstp qword ptr [eax + 0xb8]
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0xe0]
        fcomp qword ptr [esi + 0xc0]
        fnstsw ax
        test ah, 1
        je capture_phase_4
        mov eax, dword ptr [esi + 0xe4]
        mov dword ptr [esi + 0xc4], eax
        mov ebx, dword ptr [esi + 0xe0]
        mov dword ptr [esi + 0xc0], ebx
    capture_phase_4:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0xe0]
        fchs
        fcom qword ptr [esi + 0xc0]
        fstp qword ptr [esp + BV_SPILL + 16]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_5
        mov eax, dword ptr [esp + BV_SPILL + 20]
        mov ebx, dword ptr [esp + BV_SPILL + 16]
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc0], ebx
    capture_phase_5:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0xd8]
        fcomp qword ptr [esi + 0xb8]
        fnstsw ax
        test ah, 1
        je capture_phase_6
        mov eax, dword ptr [esi + 0xdc]
        mov dword ptr [esi + 0xbc], eax
        mov ebx, dword ptr [esi + 0xd8]
        mov dword ptr [esi + 0xb8], ebx
    capture_phase_6:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0xd8]
        fchs
        fcom qword ptr [esi + 0xb8]
        fstp qword ptr [esp + BV_SPILL + 16]
        fnstsw ax
        test ah, 0x41
        jne capture_phase_7
        mov eax, dword ptr [esp + BV_SPILL + 20]
        mov ebx, dword ptr [esp + BV_SPILL + 16]
        mov dword ptr [esi + 0xbc], eax
        mov dword ptr [esi + 0xb8], ebx
    capture_phase_7:
        lea eax, [edx + edx*8]
        mov esi, dword ptr [g_pGamePlayers]
        lea ebx, [edx + eax*2]
        cmp dword ptr [esi + ebx*4], 7
        jne capture_phase_8
        lea eax, [edx + edx*4]
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, ecx
        lea edx, [eax + eax*4]
        fld qword ptr [edi + 0xc0]
        fmul qword ptr [g_raceBodyInnerProjection]
        lea esi, [edx*8]
        fadd qword ptr [g_raceBodyProjectionX]
        call _ftol
        mov dword ptr [g_raceBodyProjection + esi], eax
        fld qword ptr [edi + 0xb8]
        fmul qword ptr [g_raceBodyInnerProjection]
        fadd qword ptr [g_raceBodyProjectionY]
        call _ftol
        mov dword ptr [g_raceBodyProjection + esi + 8], eax
        fld qword ptr [edi + 0xc0]
        fmul qword ptr [g_raceBodyOuterProjection]
        fadd qword ptr [g_raceBodyProjectionX]
        call _ftol
        mov dword ptr [g_raceBodyProjection + esi + 12], eax
        fld qword ptr [edi + 0xb8]
        fmul qword ptr [g_raceBodyOuterProjection]
        fadd qword ptr [g_raceBodyProjectionY]
        call _ftol
        mov dword ptr [g_raceBodyProjection + esi + 20], eax
        fld qword ptr [edi + 0xc0]
        fadd qword ptr [g_raceBodyProjectionX]
        call _ftol
        mov dword ptr [g_raceBodyProjection + esi + 24], eax
        fld qword ptr [edi + 0xb8]
        fadd qword ptr [g_raceBodyProjectionY]
        call _ftol
        mov ecx, dword ptr [g_raceProjectionWidth552D80]
        mov dword ptr [g_raceBodyProjection + esi + 32], eax
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_raceProjectionHeight552F5C]
        lea eax, [eax + eax*4]
        lea edx, [ecx + ecx*4]
        add eax, eax
        mov dword ptr [g_raceBodyProjection + esi + 112], eax
        lea eax, [edx + edx*4]
        add eax, eax
        mov dword ptr [g_raceBodyProjection + esi + 116], eax
    capture_phase_8:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x18
        ret
    }
}

#include "race_elimination.h"
const double g_raceEliminationSpawnScale=1024.0; /* VA00479B20 */
char g_raceEliminationFrench[]="%s EST ELIMINE"; /* VA004991D0 */
char g_raceEliminationSwedish[]="%s bR UTE"; /* VA004991E0 */
char g_raceEliminationSpanish[]="%s ESTA FUERA"; /* VA004991EC */
char g_raceEliminationItalian[]="%s \310 FUORI"; /* VA004991FC */
char g_raceEliminationGerman[]="%s IST AUSGESCHIEDEN"; /* VA00499208 */
char g_raceEliminationEnglish[]="%s IS OUT"; /* VA00499220 */
char g_raceEliminationLogFormat[]="BIL %d RACEEND %d BLOW %.3f"; /* VA0049922C */

/* @original sub_00423620 (IGN_WIN.EXE @ 0x00423620, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_elimination.md. */
__declspec(naked)
void sub_00423620(void)
{
    enum { EL_TEXT=offsetof(RaceEliminationFrame,text) };
    __asm {
        sub esp, 0x64
        mov eax, dword ptr [g_NumRacers]
        push ebx
        push esi
        push edi
        xor ebx, ebx
        push ebp
        xor edi, edi
        cmp eax, ebx
        jle elimination_phase_2
        mov ecx, dword ptr [g_pGameRacerStates]
        xor esi, esi
        add ecx, 0x374
    elimination_phase_0:
        mov edx, dword ptr [ecx + 0x1b4]
        test edx, edx
        jne elimination_phase_1
        mov edx, dword ptr [ecx]
        cmp edx, ebx
        jle elimination_phase_1
        mov ebx, edx
    elimination_phase_1:
        add ecx, 0x484c
        dec eax
        jne elimination_phase_0
    elimination_phase_2:
        xor eax, eax
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle elimination_phase_5
        mov ecx, dword ptr [g_pGameRacerStates]
        mov esi, dword ptr [esp + EL_TEXT + 16]
        add ecx, 0x528
    elimination_phase_3:
        mov edx, dword ptr [ecx]
        test edx, edx
        jne elimination_phase_4
        mov edx, dword ptr [ecx - 0x1b4]
        cmp edx, ebx
        jge elimination_phase_4
        inc edi
        mov esi, eax
    elimination_phase_4:
        add ecx, 0x484c
        inc eax
        cmp dword ptr [g_NumRacers], eax
        jg elimination_phase_3
        jmp elimination_phase_6
    elimination_phase_5:
        mov esi, dword ptr [esp + EL_TEXT + 16]
    elimination_phase_6:
        cmp edi, 1
        jne elimination_phase_7
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        jne elimination_phase_8
    elimination_phase_7:
        mov eax, dword ptr [g_gameNetworkEventCode]
        cmp eax, 3
        jne elimination_phase_28
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        jne elimination_phase_28
    elimination_phase_8:
        mov eax, dword ptr [g_gameNetworkEventCode]
        cmp eax, 3
        jne elimination_phase_9
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        jne elimination_phase_9
        mov esi, dword ptr [g_gameQuittingPlayerIndex]
    elimination_phase_9:
        mov eax, esi
        shl eax, 8
        add eax, esi
        lea ecx, [eax + eax*8]
        lea edx, [esi + ecx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea edi, [edx*4]
        add ecx, edi
        mov eax, dword ptr [ecx + 0x610]
        mov ebx, dword ptr [ecx + 0x60c]
        and eax, 0x7fffffff
        or eax, ebx
        jne elimination_phase_28
        mov eax, dword ptr [ecx + 0x610]
        mov ecx, dword ptr [ecx + 0x528]
        push eax
        push ebx
        push ecx
        mov ebx, 1
        push esi
        push offset g_raceEliminationLogFormat
        call Log_Printf
        add esp, 0x14
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + edi + 0x354], ebx
        mov dword ptr [g_raceParticleScratch], 3
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, edi
        fld qword ptr [ebp + 0x48]
        fmul qword ptr [g_raceEliminationSpawnScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_raceEliminationSpawnScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebp + 0x50]
        fmul qword ptr [g_raceEliminationSpawnScale]
        xor ebp, ebp
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 16], esi
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 20], ebp
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        mov dword ptr [g_raceParticleScratch + 28], ebx
        call sub_00434380
        add esp, 4
        mov eax, dword ptr [g_pGameRacerStates]
        sub esp, 4
        sub esp, 4
        mov dword ptr [eax + edi + 0x60c], ebp
        mov dword ptr [eax + edi + 0x610], 0x3ff00000
        mov eax, dword ptr [g_pGameRacerStates]
        push ebp
        push 0x55f0
        push 0xc000
        fld qword ptr [eax + 0x10]
        push ebp
        push 4
        fstp dword ptr [esp + 0x18]
        fld qword ptr [eax]
        push 2
        push ebp
        fstp dword ptr [esp + 0x1c]
        call Race_PlaySpatialSound
        add esp, 0x24
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + edi + 0x528], ebx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, edi
        mov edx, dword ptr [eax + 0x39c]
        mov dword ptr [eax + 0x3a0], edx
        cmp dword ptr [g_IsSplitScreen], ebp
        jne elimination_phase_10
        mov eax, dword ptr [g_pGameRacerStates]
        cmp dword ptr [eax + 0x528], ebx
        je elimination_phase_11
    elimination_phase_10:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne elimination_phase_12
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne elimination_phase_12
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne elimination_phase_12
    elimination_phase_11:
        fldz
        fcomp qword ptr [g_RaceTimer]
        fnstsw ax
        test ah, 0x41
        jne elimination_phase_12
        xor eax, eax
        mov dword ptr [g_RaceTimer], eax
        mov dword ptr [g_resetShake527F40], eax
        mov dword ptr [g_RaceTimer + 4], eax
        mov dword ptr [g_resetShake527F40 + 4], eax
    elimination_phase_12:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        test eax, eax
        jne elimination_phase_13
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationEnglish
        jmp elimination_phase_18
    elimination_phase_13:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 1
        jne elimination_phase_14
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationGerman
        jmp elimination_phase_18
    elimination_phase_14:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 2
        jne elimination_phase_15
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationItalian
        jmp elimination_phase_18
    elimination_phase_15:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 3
        jne elimination_phase_16
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationSpanish
        jmp elimination_phase_18
    elimination_phase_16:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 4
        jne elimination_phase_17
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationSwedish
        jmp elimination_phase_18
    elimination_phase_17:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 5
        jne elimination_phase_19
        lea eax, [esi + esi*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [esi + eax*2]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_raceEliminationFrench
    elimination_phase_18:
        lea edx, [esp + EL_TEXT + 24]
        push edx
        call sprintf
        add esp, 0xc
    elimination_phase_19:
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne elimination_phase_20
        push -1
        jmp elimination_phase_21
    elimination_phase_20:
        lea eax, [esp + EL_TEXT + 16]
        push 0
        push 8
        push 0x50
        push eax
        call Race_AddNotification
        add esp, 0x10
        push 1
    elimination_phase_21:
        lea eax, [esp + EL_TEXT + 20]
        push 8
        push 0x50
        push eax
        call Race_AddNotification
        add esp, 0x10
        mov eax, dword ptr [g_variable553280]
        inc eax
        mov ecx, dword ptr [g_resetEliminationCount527F24]
        dec ecx
        mov dword ptr [g_variable553280], eax
        mov dword ptr [g_resetEliminationCount527F24], ecx
        cmp ecx, 1
        jne elimination_phase_25
        xor ebx, ebx
        xor edi, edi
        cmp dword ptr [g_NumRacers], ebx
        jle elimination_phase_25
        mov edx, offset g_resetShake527F40
        xor ecx, ecx
    elimination_phase_22:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [eax + ecx + 0x528]
        lea eax, [eax + ecx + 0x528]
        test ebp, ebp
        jne elimination_phase_24
        fldz
        mov dword ptr [eax], 1
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ecx
        mov ebp, dword ptr [eax + 0x39c]
        mov dword ptr [eax + 0x3a0], ebp
        fcomp qword ptr [g_RaceTimer]
        fnstsw ax
        test ah, 0x41
        jne elimination_phase_23
        mov dword ptr [g_RaceTimer], ebx
        mov dword ptr [edx], ebx
        mov dword ptr [g_RaceTimer + 4], ebx
    elimination_phase_23:
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [g_variable553280], eax
    elimination_phase_24:
        add edx, 4
        add ecx, 0x484c
        inc edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jg elimination_phase_22
    elimination_phase_25:
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 3
        jne elimination_phase_26
        mov dword ptr [g_gameNetworkEventCode], 3
        mov dword ptr [g_gameQuittingPlayerIndex], esi
    elimination_phase_26:
        test esi, esi
        je elimination_phase_27
        cmp esi, 1
        jne elimination_phase_28
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne elimination_phase_28
    elimination_phase_27:
        mov dword ptr [g_CinematicCameraAngleState], 3
        mov dword ptr [g_leaderDebounceTimer4949A8], 0x64
        xor eax, eax
        mov dword ptr [g_RaceTimer], eax
        mov dword ptr [g_resetShake527F40 + esi*4], eax
        mov dword ptr [g_RaceTimer + 4], eax
    elimination_phase_28:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x64
        ret
    }
}

#include "race_collision_math.h"
const double g_raceCollisionGravity = 9.81; /* VA004792C8 */
const double g_raceCollisionGripTurn = 0.041666666666666664; /* VA004792D0 */
const double g_raceCollisionDriftScale = 0.2; /* VA004792E0 */
const double g_raceCollisionDriftTurn = 0.027777777777777776; /* VA004792E8 */
const double g_raceCollisionStep = 0.013888888888888888; /* VA004792F0 */
const double g_raceCollisionQuarterTurn = 1.570798; /* VA004792F8 */
const double g_raceCollisionPairZero = 0.0; /* VA00479300 */
const double g_raceCollisionPairTwo = 2.0; /* VA00479308 */
const double g_raceCollisionPairOne = 1.0; /* VA00479310 */
const double g_raceCollisionPairNegativeNudge = -0.25; /* VA00479318 */
const double g_raceCollisionPairPositiveNudge = 0.25; /* VA00479320 */
const double g_raceCollisionContactZero = 0.0; /* VA00479328 */
const double g_raceCollisionSceneRestitution = 0.3; /* VA00479338 */
const double g_raceCollisionSceneZero = 0.0; /* VA00479340 */
const double g_raceCollisionSceneTwo = 2.0; /* VA00479348 */
const double g_raceCollisionSceneHalf = 0.5; /* VA00479350 */
const double g_raceCollisionSceneTorqueMaximum = 0.1; /* VA00479358 */
const double g_raceCollisionSceneTorqueMinimum = -0.1; /* VA00479360 */
const double g_raceCollisionSceneOne = 1.0; /* VA00479368 */
const double g_raceCollisionSceneNegativeNudge = -0.25; /* VA00479370 */
const double g_raceCollisionScenePositiveNudge = 0.25; /* VA00479378 */
const double g_raceCollisionSegmentScale = 0.04596; /* VA00479380 */
const double g_raceCollisionSceneContactZero = 0.0; /* VA00479388 */
volatile int32_t g_raceCollisionPairEdges[4][2]={{0,1},{1,2},{2,3},{3,0}};
volatile int32_t g_raceCollisionSceneEdges[4][2]={{0,1},{1,2},{2,3},{3,0}};
extern volatile double g_raceCollisionPairZ[8]; /* loader-zero, eight-contact guard */
extern volatile double g_raceCollisionPairX[8]; /* loader-zero, eight-contact guard */
extern volatile double g_raceCollisionSceneZ[8]; /* loader-zero, eight-contact guard */
extern volatile double g_raceCollisionSceneX[8]; /* loader-zero, eight-contact guard */

/* @original sub_0040E6B0 (IGN_WIN.EXE @ 0x0040E6B0, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_math.md. */
__declspec(naked)
void sub_0040E6B0(RaceCollisionMathState *state,int32_t airborne,double gravity_scale)
{
    enum { CM_FRAME=sizeof(RaceCollisionIntegrateFrame) };
    __asm {
        mov ecx, dword ptr [esp + 4]
        sub esp, CM_FRAME
        push ebx
        mov eax, dword ptr [ecx + 0xdc]
        mov edx, dword ptr [ecx + 0xd8]
        mov ebx, dword ptr [ecx + 0x2c]
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x18], ebx
        mov eax, dword ptr [ecx + 0x28]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x14], eax
        test edx, edx
        jne math_phase_14
        fld qword ptr [ecx + 0xb4]
        fcos
        fstp qword ptr [esp + 4]
        fld qword ptr [ecx + 0xbc]
        fcos
        fmul qword ptr [esp + 4]
        fld qword ptr [ecx + 0xc4]
        fmul qword ptr [ecx]
        fld qword ptr [ecx + 0xcc]
        fmul qword ptr [ecx]
        fld qword ptr [ecx + 0x28]
        fxch st(2)
        fmul st(0), st(3)
        fxch st(2)
        fcos
        fmul qword ptr [ecx + 0x78]
        fxch st(1)
        fmulp st(3), st(0)
        fld qword ptr [ecx + 0x28]
        fxch st(2)
        fmul qword ptr [g_raceCollisionGravity]
        fxch st(1)
        fstp qword ptr [esp + 4]
        fstp qword ptr [ecx + 0xe0]
        fsin
        mov edx, dword ptr [ecx + 0xd4]
        test edx, edx
        fmul qword ptr [ecx + 0x80]
        fxch st(1)
        fmul qword ptr [g_raceCollisionGravity]
        fxch st(1)
        fadd qword ptr [esp + 4]
        fxch st(1)
        fstp qword ptr [ecx + 0xe8]
        fstp qword ptr [ecx + 0x98]
        jne math_phase_0
        fld qword ptr [ecx + 0xac]
        fptan
        fstp st(0)
        fld qword ptr [ecx + 0x18]
        fadd qword ptr [ecx + 0x20]
        fdivp st(1), st(0)
        fmul qword ptr [ecx + 0x98]
        fstp qword ptr [esp + 0x14]
        fld qword ptr [ecx + 0xe0]
        fdiv qword ptr [ecx + 8]
        fmul qword ptr [g_raceCollisionGripTurn]
        jmp math_phase_3
    math_phase_0:
        mov eax, dword ptr [ecx + 0x84]
        mov ebx, dword ptr [ecx + 0x80]
        and eax, 0x7fffffff
        or eax, ebx
        jne math_phase_1
        mov eax, dword ptr [ecx + 0x7c]
        mov ebx, dword ptr [ecx + 0x78]
        and eax, 0x7fffffff
        or eax, ebx
        jne math_phase_1
        xor eax, eax
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], eax
        jmp math_phase_2
    math_phase_1:
        fld qword ptr [ecx + 0x80]
        fld qword ptr [ecx + 0x78]
        fpatan
        fstp qword ptr [esp + 0x2c]
    math_phase_2:
        fld qword ptr [ecx + 0x80]
        fmul qword ptr [ecx + 0x80]
        fld qword ptr [ecx + 0x78]
        fmul qword ptr [ecx + 0x78]
        fld qword ptr [esp + 0x14]
        fsub qword ptr [esp + 0x2c]
        fxch st(1)
        faddp st(2), st(0)
        fld qword ptr [ecx + 0xe0]
        fdiv qword ptr [ecx + 8]
        fmul qword ptr [g_raceCollisionDriftTurn]
        fxch st(2)
        fsqrt
        fstp qword ptr [esp + 0x24]
        fsin
        fmul qword ptr [esp + 0x24]
        fmul qword ptr [g_raceCollisionDriftScale]
        fstp qword ptr [esp + 0x14]
    math_phase_3:
        fstp qword ptr [esp + 4]
        fld qword ptr [ecx + 0x30]
        fsub qword ptr [esp + 0x14]
        fabs
        fcomp qword ptr [esp + 4]
        fnstsw ax
        test ah, 0x41
        je math_phase_4
        mov eax, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x34], eax
        mov dword ptr [ecx + 0x30], ebx
        jmp math_phase_7
    math_phase_4:
        fld qword ptr [ecx + 0x30]
        fcomp qword ptr [esp + 0x14]
        fnstsw ax
        fld qword ptr [ecx + 0x30]
        test ah, 1
        je math_phase_5
        fadd qword ptr [esp + 4]
        jmp math_phase_6
    math_phase_5:
        fsub qword ptr [esp + 4]
    math_phase_6:
        fstp qword ptr [ecx + 0x30]
    math_phase_7:
        fld qword ptr [ecx + 0x30]
        fmul qword ptr [g_raceCollisionStep]
        mov dword ptr [ecx + 0xa8], 0
        test edx, edx
        fadd qword ptr [ecx + 0x28]
        jne math_phase_11
        fstp qword ptr [ecx + 0x28]
        fld qword ptr [ecx + 0xe0]
        fcomp qword ptr [esp + 0x1c]
        fnstsw ax
        test ah, 0x41
        je math_phase_8
        mov eax, dword ptr [ecx + 0xe4]
        mov edx, dword ptr [ecx + 0xe0]
        mov dword ptr [ecx + 0xa8], 1
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x1c], edx
    math_phase_8:
        fld qword ptr [ecx + 0xb4]
        fsin
        fmul qword ptr [esp + 0x50]
        fld qword ptr [esp + 0x1c]
        fdiv qword ptr [ecx]
        fxch st(1)
        fmul qword ptr [g_raceCollisionGravity]
        fld qword ptr [ecx + 0x28]
        fcos
        fxch st(2)
        faddp st(1), st(0)
        fxch st(1)
        fstp qword ptr [esp + 0x3c]
        fld qword ptr [ecx + 0x28]
        fadd qword ptr [g_raceCollisionQuarterTurn]
        fld st(0)
        fcos
        fstp qword ptr [esp + 0x24]
        fld qword ptr [ecx + 0xbc]
        fsin
        fld qword ptr [esp + 0x24]
        fmul st(0), st(1)
        fld qword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fxch st(1)
        fmul qword ptr [esp + 0x50]
        fld qword ptr [ecx + 0x28]
        fsin
        fxch st(1)
        fmul qword ptr [g_raceCollisionGravity]
        fxch st(4)
        fsin
        fxch st(2)
        faddp st(4), st(0)
        fstp qword ptr [esp + 0x34]
        fst qword ptr [esp + 0x14]
        fxch st(2)
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x78]
        fxch st(3)
        fmul qword ptr [esp + 0x34]
        fxch st(3)
        fstp qword ptr [ecx + 0x78]
        fmulp st(1), st(0)
        fmul qword ptr [esp + 0x50]
        fmul qword ptr [g_raceCollisionGravity]
        faddp st(1), st(0)
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x80]
        fstp qword ptr [ecx + 0x80]
        fld qword ptr [ecx + 0x80]
        fmul qword ptr [esp + 0x14]
        fld qword ptr [ecx + 0x78]
        fmul qword ptr [esp + 0x24]
        fld qword ptr [ecx + 0xe8]
        fdiv qword ptr [ecx]
        fmul qword ptr [g_raceCollisionStep]
        fxch st(1)
        faddp st(2), st(0)
        fstp qword ptr [esp + 0xc]
        fstp qword ptr [esp + 0x1c]
        fld qword ptr [esp + 0x1c]
        fabs
        fcom qword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0xa4], eax
        mov dword ptr [ecx + 0xa0], edx
        fstp qword ptr [esp + 4]
        fnstsw ax
        test ah, 1
        je math_phase_9
        mov eax, dword ptr [esp + 8]
        mov edx, dword ptr [esp + 4]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0xc], edx
    math_phase_9:
        fldz
        fcomp qword ptr [esp + 0x1c]
        fnstsw ax
        test ah, 0x41
        jne math_phase_10
        fld qword ptr [esp + 0xc]
        fchs
        fstp qword ptr [esp + 0xc]
    math_phase_10:
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x24]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x14]
        fxch st(1)
        fsubr qword ptr [ecx + 0x78]
        jmp math_phase_13
    math_phase_11:
        fstp qword ptr [ecx + 0x28]
        fld qword ptr [ecx + 0x28]
        fadd qword ptr [g_raceCollisionQuarterTurn]
        fld qword ptr [ecx + 0xbc]
        fsin
        fld qword ptr [ecx + 0xb4]
        fsin
        fld qword ptr [ecx + 0x28]
        fcos
        fstp qword ptr [esp + 0x3c]
        fld st(2)
        fcos
        fmul st(0), st(2)
        fld qword ptr [esp + 0x3c]
        fmul st(0), st(2)
        fxch st(1)
        fmul qword ptr [g_raceCollisionGravity]
        fxch st(1)
        fmul qword ptr [g_raceCollisionGravity]
        fld qword ptr [ecx + 0x28]
        fsin
        fxch st(1)
        faddp st(2), st(0)
        fstp qword ptr [esp + 0x34]
        fmul qword ptr [esp + 0x50]
        fxch st(3)
        fsin
        fmulp st(2), st(0)
        fld qword ptr [esp + 0x34]
        fxch st(3)
        fmul qword ptr [g_raceCollisionStep]
        fxch st(2)
        fmul qword ptr [g_raceCollisionGravity]
        fxch st(2)
        fadd qword ptr [ecx + 0x78]
        fstp qword ptr [ecx + 0x78]
        fmul st(2), st(0)
        fld qword ptr [ecx + 0xe8]
        fdiv qword ptr [ecx]
        fmul qword ptr [g_raceCollisionStep]
        fxch st(3)
        fmul qword ptr [g_raceCollisionGravity]
        faddp st(2), st(0)
        fxch st(1)
        fmul qword ptr [esp + 0x50]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x80]
        fstp qword ptr [ecx + 0x80]
        fxch st(1)
        fcom qword ptr [esp + 0x24]
        fstp qword ptr [esp + 0xc]
        fnstsw ax
        fstp st(0)
        test ah, 0x41
        jne math_phase_12
        mov eax, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0xc], edx
    math_phase_12:
        fld qword ptr [esp + 0x2c]
        fcos
        fmul qword ptr [esp + 0xc]
        fld qword ptr [esp + 0x2c]
        fsin
        fmul qword ptr [esp + 0xc]
        fxch st(1)
        fsubr qword ptr [ecx + 0x78]
    math_phase_13:
        fstp qword ptr [ecx + 0x78]
        fsubr qword ptr [ecx + 0x80]
        fstp qword ptr [ecx + 0x80]
        fld qword ptr [ecx + 0xb4]
        fptan
        fstp st(0)
        fld qword ptr [ecx + 0xbc]
        fptan
        fstp st(0)
        fld qword ptr [esp + 0x3c]
        fmul st(0), st(2)
        fld qword ptr [esp + 0x34]
        fmul st(0), st(2)
        faddp st(1), st(0)
        fld1
        fpatan
        fcos
        fmul qword ptr [ecx + 0x78]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x68]
        fstp qword ptr [ecx + 0x68]
        fxch st(1)
        fmul qword ptr [esp + 0x34]
        fld qword ptr [esp + 0x3c]
        fmulp st(2), st(0)
        faddp st(1), st(0)
        fld1
        fpatan
        pop ebx
        fcos
        fmul qword ptr [ecx + 0x80]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x70]
        fstp qword ptr [ecx + 0x70]
        add esp, CM_FRAME
        ret
    math_phase_14:
        fld qword ptr [ecx + 0x28]
        fadd qword ptr [g_raceCollisionQuarterTurn]
        fld st(0)
        fsin
        fmul qword ptr [ecx + 0x80]
        fstp qword ptr [esp + 4]
        fcos
        fmul qword ptr [ecx + 0x78]
        fadd qword ptr [esp + 4]
        fstp qword ptr [ecx + 0xa0]
        fld qword ptr [ecx + 0x28]
        fcos
        fmul qword ptr [ecx + 0x78]
        fstp qword ptr [esp + 4]
        fld qword ptr [ecx + 0x28]
        fsin
        xor eax, eax
        mov dword ptr [ecx + 0xe0], eax
        mov dword ptr [ecx + 0xe8], eax
        mov dword ptr [ecx + 0xa8], 1
        mov dword ptr [ecx + 0xec], eax
        mov dword ptr [ecx + 0xe4], eax
        fmul qword ptr [ecx + 0x80]
        fadd qword ptr [esp + 4]
        fstp qword ptr [ecx + 0x98]
        fld qword ptr [ecx + 0x30]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x28]
        fstp qword ptr [ecx + 0x28]
        fld qword ptr [ecx + 0xb4]
        fptan
        fstp st(0)
        fld qword ptr [ecx + 0x28]
        fcos
        fld qword ptr [ecx + 0x28]
        fsin
        fld qword ptr [ecx + 0xbc]
        fptan
        fstp st(0)
        fld st(3)
        fmul st(0), st(3)
        fld st(2)
        fmul st(0), st(2)
        faddp st(1), st(0)
        fld1
        fpatan
        fcos
        fmul qword ptr [ecx + 0x78]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x68]
        fstp qword ptr [ecx + 0x68]
        fxch st(3)
        fmulp st(1), st(0)
        fxch st(1)
        fmulp st(2), st(0)
        faddp st(1), st(0)
        fld1
        fpatan
        pop ebx
        fcos
        fmul qword ptr [ecx + 0x80]
        fmul qword ptr [g_raceCollisionStep]
        fadd qword ptr [ecx + 0x70]
        fstp qword ptr [ecx + 0x70]
        add esp, CM_FRAME
        ret
    }
}

/* @original sub_0040EC20 (IGN_WIN.EXE @ 0x0040EC20, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_math.md. */
__declspec(naked)
int32_t sub_0040EC20(RaceCollisionMathState *a,RaceCollisionMathState *b,double x,double z,double angle)
{
    enum { CM_FRAME=sizeof(RaceCollisionPairResponseFrame) };
    __asm {
        fld qword ptr [esp + 0x1c]
        sub esp, CM_FRAME
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x88]
        push edi
        mov edi, dword ptr [esp + 0x88]
        fld qword ptr [edi + 0x10]
        fmul qword ptr [esi + 0x10]
        fld qword ptr [esp + 0x90]
        fsub qword ptr [edi + 0x68]
        fld qword ptr [esp + 0x98]
        fsub qword ptr [edi + 0x70]
        fxch st(2)
        fstp qword ptr [esp + 0x1c]
        fstp qword ptr [esp + 0x14]
        fcom qword ptr [g_raceCollisionPairZero]
        fstp qword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x40
        je math_phase_0
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x14]
        and eax, 0x7fffffff
        or eax, ecx
        jne math_phase_0
        xor eax, eax
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x40], eax
        jmp math_phase_1
    math_phase_0:
        fld qword ptr [esp + 0xc]
        fld qword ptr [esp + 0x14]
        fpatan
        fstp qword ptr [esp + 0x3c]
    math_phase_1:
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x14]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0xc]
        faddp st(1), st(0)
        fsqrt
        fstp qword ptr [esp + 0x4c]
        fld st(0)
        fcos
        fstp qword ptr [esp + 0x2c]
        fld st(0)
        fsin
        sub esp, 8
        fstp qword ptr [esp + 0x2c]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x34]
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x2c]
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        fstp st(0)
        call Menu_SignDouble
        fld qword ptr [esp + 0x98]
        fsub qword ptr [esi + 0x68]
        fstp qword ptr [esp + 0x1c]
        fld qword ptr [esp + 0xa0]
        fsub qword ptr [esi + 0x70]
        fcom qword ptr [g_raceCollisionPairZero]
        fstp qword ptr [esp + 0x14]
        add esp, 8
        mov ebx, eax
        fnstsw ax
        test ah, 0x40
        je math_phase_2
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x14]
        and eax, 0x7fffffff
        or eax, ecx
        jne math_phase_2
        xor eax, eax
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x48], eax
        jmp math_phase_3
    math_phase_2:
        fld qword ptr [esp + 0xc]
        fld qword ptr [esp + 0x14]
        fpatan
        fstp qword ptr [esp + 0x44]
    math_phase_3:
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x14]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0xc]
        fld qword ptr [esp + 0x3c]
        fsin
        fxch st(1)
        faddp st(2), st(0)
        fstp qword ptr [esp + 0x74]
        fsqrt
        fstp qword ptr [esp + 0x54]
        fld qword ptr [edi + 0x30]
        fmul qword ptr [esp + 0x4c]
        fld qword ptr [esp + 0x3c]
        fcos
        fxch st(1)
        fmul qword ptr [esp + 0x74]
        fxch st(1)
        fstp qword ptr [esp + 0x7c]
        fsubr qword ptr [edi + 0x78]
        fld qword ptr [edi + 0x30]
        fmul qword ptr [esp + 0x4c]
        fld qword ptr [esp + 0x44]
        fsin
        fxch st(1)
        fmul qword ptr [esp + 0x7c]
        fxch st(2)
        fstp qword ptr [esp + 0x64]
        fst qword ptr [esp + 0xc]
        fmul qword ptr [esi + 0x30]
        fxch st(1)
        fadd qword ptr [edi + 0x80]
        fld qword ptr [esp + 0x44]
        fxch st(2)
        fmul qword ptr [esp + 0x54]
        fxch st(2)
        fcos
        fxch st(2)
        fsubr qword ptr [esi + 0x78]
        fxch st(1)
        fstp qword ptr [esp + 0x6c]
        fstp qword ptr [esp + 0x34]
        fst qword ptr [esp + 0x14]
        fmul qword ptr [esi + 0x30]
        fld qword ptr [esp + 0x64]
        fsub qword ptr [esp + 0x34]
        fxch st(1)
        fmul qword ptr [esp + 0x54]
        fld qword ptr [esp + 0x6c]
        fxch st(2)
        fmul qword ptr [esp + 0x24]
        fxch st(1)
        fadd qword ptr [esi + 0x80]
        sub esp, 8
        fstp qword ptr [esp + 0x64]
        fxch st(1)
        fsub qword ptr [esp + 0x64]
        fmul qword ptr [esp + 0x34]
        fsubrp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        add esp, 8
        cmp eax, ebx
        je math_phase_4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_4:
        fld qword ptr [esp + 0x34]
        fmul qword ptr [esp + 0x24]
        fld qword ptr [esp + 0x5c]
        fmul qword ptr [esp + 0x2c]
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x64]
        fxch st(1)
        fsubp st(2), st(0)
        fld qword ptr [esp + 0x2c]
        fmul qword ptr [esp + 0x6c]
        fld qword ptr [esp + 0xa0]
        fsub qword ptr [esp + 0x3c]
        fxch st(1)
        fsubp st(2), st(0)
        fcos
        fxch st(1)
        fsubr st(0), st(2)
        fst st(2)
        fabs
        fld qword ptr [esp + 0xa0]
        fsub qword ptr [esp + 0x44]
        fxch st(1)
        fst qword ptr [edi + 0x1b8]
        fstp qword ptr [esi + 0x1b8]
        fcos
        fdiv qword ptr [esi + 8]
        fmul qword ptr [esi]
        fxch st(1)
        fdiv qword ptr [edi + 8]
        fmul qword ptr [edi]
        fld qword ptr [esi]
        fadd qword ptr [edi]
        fxch st(1)
        fmul qword ptr [esp + 0x4c]
        fxch st(2)
        fmul qword ptr [esp + 0x54]
        fxch st(2)
        fmul qword ptr [g_raceCollisionPairTwo]
        fxch st(2)
        fmul qword ptr [g_raceCollisionPairTwo]
        fld1
        fadd qword ptr [esp + 0x1c]
        fxch st(1)
        fstp qword ptr [esp + 0x34]
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x74]
        fld qword ptr [esp + 0x7c]
        fmul qword ptr [esp + 0x2c]
        fld qword ptr [esi]
        fdiv st(0), st(4)
        fmul st(0), st(6)
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(2)
        fxch st(1)
        fmul qword ptr [esp + 0x4c]
        fxch st(1)
        fchs
        fxch st(1)
        fmul st(0), st(4)
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x24]
        fxch st(1)
        fadd qword ptr [g_raceCollisionPairOne]
        fdivp st(2), st(0)
        fxch st(1)
        fstp qword ptr [esp + 0x1c]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x2c]
        fld qword ptr [edi]
        fdiv st(0), st(4)
        fmul st(0), st(6)
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(2)
        fxch st(1)
        fmul qword ptr [esp + 0x34]
        fxch st(1)
        fchs
        fxch st(4)
        fmul qword ptr [esp + 0x1c]
        fxch st(1)
        fmul qword ptr [esp + 0x54]
        fxch st(1)
        fadd qword ptr [edi + 0x30]
        fxch st(1)
        fadd qword ptr [g_raceCollisionPairOne]
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x1c]
        fxch st(5)
        fdivrp st(1), st(0)
        fxch st(4)
        fsubr qword ptr [edi + 0x78]
        fxch st(4)
        fstp qword ptr [esp + 0xc]
        fstp qword ptr [edi + 0x30]
        fxch st(2)
        fstp qword ptr [edi + 0x78]
        fld qword ptr [esp + 0x2c]
        fmul qword ptr [esp + 0x1c]
        fxch st(1)
        fstp st(0)
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x1c]
        fadd qword ptr [edi + 0x80]
        fxch st(1)
        fstp st(0)
        fxch st(1)
        fstp st(0)
        fstp qword ptr [edi + 0x80]
        push eax
        push ecx
        call Menu_SignDouble
        mov dword ptr [esp + 0x1c], eax
        add esp, 8
        fild dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        fmul qword ptr [esp + 0x2c]
        fmul qword ptr [g_raceCollisionPairNegativeNudge]
        fadd qword ptr [edi + 0x68]
        fstp qword ptr [edi + 0x68]
        call Menu_SignDouble
        mov dword ptr [esp + 0x24], eax
        add esp, 8
        fild dword ptr [esp + 0x1c]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x34]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x24]
        fxch st(2)
        fmul qword ptr [esp + 0x2c]
        fmul qword ptr [g_raceCollisionPairPositiveNudge]
        fld qword ptr [esp + 0xc]
        fmul qword ptr [esp + 0x2c]
        fxch st(1)
        fadd qword ptr [edi + 0x70]
        fstp qword ptr [edi + 0x70]
        fsubr qword ptr [esi + 0x80]
        fxch st(1)
        fsubr qword ptr [esi + 0x30]
        fxch st(2)
        fadd qword ptr [esi + 0x78]
        fxch st(1)
        fstp qword ptr [esi + 0x80]
        fstp qword ptr [esi + 0x78]
        fstp qword ptr [esi + 0x30]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0xc]
        push ecx
        push edx
        call Menu_SignDouble
        mov dword ptr [esp + 0x24], eax
        add esp, 8
        fild dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0xc]
        push ecx
        push edx
        fmul qword ptr [esp + 0x2c]
        fmul qword ptr [g_raceCollisionPairPositiveNudge]
        fadd qword ptr [esi + 0x68]
        fstp qword ptr [esi + 0x68]
        call Menu_SignDouble
        mov dword ptr [esp + 0x24], eax
        add esp, 8
        mov eax, 1
        fild dword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x2c]
        pop edi
        fmul qword ptr [g_raceCollisionPairNegativeNudge]
        fadd qword ptr [esi + 0x70]
        fstp qword ptr [esi + 0x70]
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    }
}

/* @original sub_0040F050 (IGN_WIN.EXE @ 0x0040F050, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_math.md. */
__declspec(naked)
int32_t sub_0040F050(RaceCollisionMathState *a,RaceCollisionMathState *b)
{
    enum { CM_FRAME=sizeof(RaceCollisionContactFrame) };
    __asm {
        mov ecx, dword ptr [esp + 4]
        sub esp, CM_FRAME
        add ecx, 0x138
        mov dword ptr [esp + 0x6c], ecx
        push ebx
        push esi
        xor eax, eax
        mov ecx, dword ptr [esp + 0xac]
        push edi
        push ebp
        mov edi, dword ptr [esp + 0xb8]
        mov edx, dword ptr [esp + 0xb8]
        add edi, 0x138
        mov dword ptr [ecx + 0x1b8], eax
        mov dword ptr [ecx + 0x1bc], eax
        mov dword ptr [edx + 0x1b8], eax
        mov dword ptr [edx + 0x1bc], eax
        mov dword ptr [ecx + 0x1c0], eax
        mov dword ptr [ecx + 0x1c8], eax
        mov dword ptr [ecx + 0x1c4], eax
        mov dword ptr [ecx + 0x1cc], eax
        mov dword ptr [edx + 0x1c0], eax
        mov dword ptr [edx + 0x1c8], eax
        mov dword ptr [edx + 0x1c4], eax
        mov dword ptr [edx + 0x1cc], eax
        fld qword ptr [ecx + 0x68]
        fsub qword ptr [edx + 0x68]
        fld qword ptr [ecx + 0x70]
        fsub qword ptr [edx + 0x70]
        fxch st(1)
        fmul st(0), st(0)
        fld qword ptr [edx + 0x130]
        fadd qword ptr [ecx + 0x130]
        fxch st(2)
        fmul st(0), st(0)
        fxch st(2)
        fmul st(0), st(0)
        fxch st(2)
        faddp st(1), st(0)
        fxch st(1)
        fst qword ptr [esp + 0x80]
        fcomp st(1)
        fnstsw ax
        fstp st(0)
        test ah, 1
        je math_phase_0
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_0:
        mov dword ptr [esp + 0x38], offset g_raceCollisionPairEdges
        xor esi, esi
    math_phase_1:
        mov eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [eax]
        shl eax, 4
        add ecx, eax
        mov eax, dword ptr [ecx + 4]
        mov edx, dword ptr [ecx]
        mov ebx, dword ptr [ecx + 0xc]
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [ecx + 8]
        mov dword ptr [esp + 0x5c], edx
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x70], ebx
        mov dword ptr [esp + 0x6c], eax
        /* Authenticated original scheduling NOP at0040F14E; not extent padding. */
        nop
        mov eax, dword ptr [ecx + 4]
        mov ecx, dword ptr [esp + 0x7c]
        shl eax, 4
        add ecx, eax
        mov eax, dword ptr [ecx + 4]
        mov edx, dword ptr [ecx]
        mov ebx, dword ptr [ecx + 0xc]
        mov dword ptr [esp + 0x84], eax
        fld qword ptr [esp + 0x5c]
        mov eax, dword ptr [ecx + 8]
        mov ebp, offset g_raceCollisionPairEdges
        fld qword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x80], edx
        mov dword ptr [esp + 0x48], ebx
        fxch st(1)
        fsub qword ptr [esp + 0x80]
        lea ebx, [esi*8]
        mov dword ptr [esp + 0x44], eax
        fxch st(1)
        fsub qword ptr [esp + 0x44]
        fxch st(1)
        fstp qword ptr [esp + 0x88]
        fstp qword ptr [esp + 0x90]
    math_phase_2:
        fld qword ptr [esp + 0x5c]
        fld qword ptr [esp + 0x6c]
        fld qword ptr [esp + 0x5c]
        fld qword ptr [esp + 0x6c]
        mov eax, dword ptr [ebp]
        sub esp, 8
        shl eax, 4
        mov edx, dword ptr [eax + edi + 4]
        lea ecx, [eax + edi]
        mov dword ptr [esp + 0x70], edx
        /* Authenticated original scheduling NOP at0040F1D3; not extent padding. */
        nop
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [ecx]
        mov ecx, dword ptr [ecx + 8]
        mov dword ptr [esp + 0x6c], eax
        fxch st(3)
        fsub qword ptr [esp + 0x6c]
        mov eax, dword ptr [ebp + 4]
        mov dword ptr [esp + 0x80], edx
        shl eax, 4
        mov dword ptr [esp + 0x7c], ecx
        fxch st(2)
        fsub qword ptr [esp + 0x7c]
        fxch st(2)
        fstp qword ptr [esp + 0x28]
        fxch st(1)
        fstp qword ptr [esp + 0x20]
        fld qword ptr [esp + 0x20]
        fmul qword ptr [esp + 0x90]
        fld qword ptr [esp + 0x28]
        fmul qword ptr [esp + 0x98]
        mov edx, dword ptr [eax + edi + 4]
        lea ecx, [eax + edi]
        mov dword ptr [esp + 0x1c], edx
        /* Authenticated original scheduling NOP at0040F22A; not extent padding. */
        nop
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [ecx]
        mov ecx, dword ptr [ecx + 8]
        mov dword ptr [esp + 0x18], eax
        fxch st(2)
        fsub qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x30], ecx
        fxch st(3)
        fsub qword ptr [esp + 0x30]
        fxch st(3)
        fstp qword ptr [esp + 0x54]
        fxch st(2)
        fstp qword ptr [esp + 0x38]
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        fld qword ptr [esp + 0x38]
        fmul qword ptr [esp + 0x90]
        fld qword ptr [esp + 0x54]
        fmul qword ptr [esp + 0x98]
        mov dword ptr [esp + 0x5c], eax
        add esp, 8
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        mov ecx, dword ptr [esp + 0x5c]
        add esp, 8
        cmp ecx, eax
        je math_phase_3
        fld qword ptr [esp + 0x64]
        fsub qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x74]
        fsub qword ptr [esp + 0x28]
        fld qword ptr [esp + 0x64]
        fsub qword ptr [esp + 0x5c]
        fxch st(2)
        fstp qword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x10]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x74]
        fsub qword ptr [esp + 0x6c]
        fld qword ptr [esp + 0x64]
        fsub qword ptr [esp + 0x80]
        fxch st(1)
        fmul qword ptr [esp + 0x3c]
        fld qword ptr [esp + 0x74]
        fsub qword ptr [esp + 0x44]
        fxch st(2)
        fstp qword ptr [esp + 0x4c]
        fxch st(1)
        fstp qword ptr [esp + 0x30]
        fsubrp st(1), st(0)
        sub esp, 8
        fstp qword ptr [esp]
        call Menu_SignDouble
        fld qword ptr [esp + 0x38]
        fmul qword ptr [esp + 0x44]
        fld qword ptr [esp + 0x54]
        fmul qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x5c], eax
        add esp, 8
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        mov ecx, dword ptr [esp + 0x5c]
        add esp, 8
        cmp ecx, eax
        je math_phase_3
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0xac], eax
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0xa8], ecx
        fld qword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x94]
        fmul qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x58], eax
        mov eax, dword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x98]
        mov ecx, dword ptr [esp + 0x9c]
        mov edx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esp + 0x90]
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x54], ecx
        fld qword ptr [esp + 0x54]
        fld qword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x28], eax
        fxch st(1)
        fmul qword ptr [esp + 0x28]
        fstp qword ptr [esp + 0xa0]
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x30], edx
        fsub qword ptr [esp + 0x30]
        fcom qword ptr [g_raceCollisionContactZero]
        fstp qword ptr [esp + 0x3c]
        fnstsw ax
        test ah, 0x40
        jne math_phase_3
        fld qword ptr [esp + 0x18]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x5c]
        fmul qword ptr [esp + 0xa0]
        fld qword ptr [esp + 0x98]
        fmul qword ptr [esp + 0x64]
        fld qword ptr [esp + 0x30]
        fsub qword ptr [esp + 0x4c]
        fxch st(3)
        fmul qword ptr [esp + 0x28]
        fsubrp st(2), st(0)
        faddp st(1), st(0)
        fdiv qword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x18]
        fcom qword ptr [g_raceCollisionContactZero]
        fstp qword ptr [esp + 0x3c]
        fnstsw ax
        test ah, 0x40
        jne math_phase_3
        fld qword ptr [esp + 0x20]
        fmul qword ptr [esp + 0x54]
        fld qword ptr [esp + 0x6c]
        fmul qword ptr [esp + 0x98]
        fld qword ptr [esp + 0x74]
        fmul qword ptr [esp + 0xa0]
        fxch st(2)
        fmul qword ptr [esp + 0xa8]
        cmp ebx, 0x40
        fsubrp st(1), st(0)
        faddp st(1), st(0)
        fdiv qword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x20]
        jge math_phase_4
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [g_raceCollisionPairX + ebx + 4], eax
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [g_raceCollisionPairX + ebx], ecx
        mov dword ptr [g_raceCollisionPairZ + ebx + 4], edx
        mov eax, dword ptr [esp + 0x20]
        add ebx, 8
        inc esi
        mov dword ptr [g_raceCollisionPairZ + ebx - 8], eax
    math_phase_3:
        add ebp, 8
        cmp ebp, offset g_raceCollisionPairEdges + 32
        jb math_phase_2
        mov eax, dword ptr [esp + 0x38]
        add eax, 8
        mov dword ptr [esp + 0x38], eax
        cmp eax, offset g_raceCollisionPairEdges + 32
        jb math_phase_1
        cmp esi, 1
        jge math_phase_5
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_4:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_5:
        xor ecx, ecx
        test esi, esi
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x24], ecx
        jle math_phase_7
        fld qword ptr [esp + 0x18]
        fld qword ptr [esp + 0x20]
        mov eax, esi
    math_phase_6:
        fld qword ptr [g_raceCollisionPairX + ecx]
        faddp st(2), st(0)
        fadd qword ptr [g_raceCollisionPairZ + ecx]
        add ecx, 8
        dec eax
        jne math_phase_6
        fstp qword ptr [esp + 0x20]
        fstp qword ptr [esp + 0x18]
    math_phase_7:
        fld qword ptr [esp + 0x18]
        xor ebx, ebx
        mov dword ptr [esp + 0x10], esi
        fild dword ptr [esp + 0x10]
        xor edx, edx
        lea eax, [esi - 2]
        test eax, eax
        fdiv st(1), st(0)
        fdivr qword ptr [esp + 0x20]
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x24], ebx
        fstp qword ptr [esp + 0x10]
        fstp qword ptr [esp + 0x28]
        jl math_phase_12
        lea edi, [esi - 1]
    math_phase_8:
        mov ecx, edx
        cmp edx, edi
        jg math_phase_11
        mov ebp, ebx
    math_phase_9:
        fld qword ptr [g_raceCollisionPairZ + ebx]
        fsub qword ptr [g_raceCollisionPairZ + ebp]
        fld qword ptr [g_raceCollisionPairX + ebx]
        fsub qword ptr [g_raceCollisionPairX + ebp]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fcom qword ptr [esp + 0x20]
        fstp qword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x41
        jne math_phase_10
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x30], ecx
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], eax
    math_phase_10:
        add ebp, 8
        inc ecx
        cmp ecx, edi
        jle math_phase_9
    math_phase_11:
        add ebx, 8
        inc edx
        lea eax, [esi - 2]
        cmp edx, eax
        jle math_phase_8
    math_phase_12:
        mov eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x30]
        fld qword ptr [g_raceCollisionPairZ + eax*8]
        fsub qword ptr [g_raceCollisionPairZ + ecx*8]
        fcom qword ptr [g_raceCollisionContactZero]
        fstp qword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x40
        je math_phase_13
        mov eax, dword ptr [esp + 0x44]
        fld qword ptr [g_raceCollisionPairX + eax*8]
        fsub qword ptr [g_raceCollisionPairX + ecx*8]
        fcomp qword ptr [g_raceCollisionContactZero]
        fnstsw ax
        test ah, 0x40
        je math_phase_13
        xor eax, eax
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x1c], eax
        jmp math_phase_14
    math_phase_13:
        fld qword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x30]
        fld qword ptr [g_raceCollisionPairX + eax*8]
        fsub qword ptr [g_raceCollisionPairX + ecx*8]
        fpatan
        fstp qword ptr [esp + 0x18]
    math_phase_14:
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0x28]
        /* Authenticated original scheduling NOP at0040F62D; not extent padding. */
        nop
        mov dword ptr [ecx + 0x1c4], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x1c0], edx
        mov dword ptr [ecx + 0x1cc], eax
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x2c]
        mov ebx, dword ptr [esp + 0x28]
        mov dword ptr [ecx + 0x1c8], edx
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [edx + 0x1c4], eax
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x1c0], ebx
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [edx + 0x1cc], eax
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x1c8], ebx
        mov edx, dword ptr [esp + 0x14]
        push eax
        mov eax, dword ptr [esp + 0x30]
        push ecx
        mov ecx, dword ptr [esp + 0x30]
        push edx
        mov edx, dword ptr [esp + 0xc4]
        push ebx
        push eax
        push ecx
        mov eax, dword ptr [esp + 0xcc]
        push edx
        push eax
        call sub_0040EC20
        mov ecx, dword ptr [esp + 0xd4]
        add esp, 0x20
        push 0x3ff00000
        push 0
        push ecx
        call sub_0040FEE0
        mov ecx, dword ptr [esp + 0xc4]
        add esp, 0xc
        push 0x3ff00000
        push 0
        push ecx
        call sub_0040FEE0
        add esp, 0xc
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    }
}

/* @original sub_0040F6F0 (IGN_WIN.EXE @ 0x0040F6F0, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_math.md. */
__declspec(naked)
int32_t sub_0040F6F0(RaceCollisionMathState *state,double x,double z,double angle)
{
    enum { CM_FRAME=sizeof(RaceCollisionSceneResponseFrame) };
    __asm {
        fld qword ptr [esp + 0x18]
        sub esp, CM_FRAME
        push esi
        push edi
        mov esi, dword ptr [esp + 0x54]
        fld qword ptr [esi + 0x10]
        fmul qword ptr [g_raceCollisionSceneRestitution]
        fld qword ptr [esp + 0x58]
        fsub qword ptr [esi + 0x68]
        fld qword ptr [esp + 0x60]
        fsub qword ptr [esi + 0x70]
        fxch st(2)
        fstp qword ptr [esp + 0x38]
        fstp qword ptr [esp + 0x10]
        fcom qword ptr [g_raceCollisionSceneZero]
        fstp qword ptr [esp + 8]
        fnstsw ax
        test ah, 0x40
        je math_phase_0
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x10]
        and eax, 0x7fffffff
        or eax, ecx
        jne math_phase_0
        xor eax, eax
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x1c], eax
        jmp math_phase_1
    math_phase_0:
        fld qword ptr [esp + 8]
        fld qword ptr [esp + 0x10]
        fpatan
        fstp qword ptr [esp + 0x18]
    math_phase_1:
        fld qword ptr [esp + 0x10]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 8]
        fmul qword ptr [esp + 8]
        faddp st(1), st(0)
        fsqrt
        fstp qword ptr [esp + 0x30]
        fld st(0)
        fcos
        fstp qword ptr [esp + 0x28]
        fld st(0)
        fsin
        sub esp, 8
        fstp qword ptr [esp + 0x28]
        fld qword ptr [esp + 0x10]
        fmul qword ptr [esp + 0x30]
        fld qword ptr [esp + 0x18]
        fmul qword ptr [esp + 0x28]
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        fstp st(0)
        call Menu_SignDouble
        fld qword ptr [esp + 0x20]
        fsin
        mov edi, eax
        add esp, 8
        fstp qword ptr [esp + 0x40]
        fld qword ptr [esi + 0x30]
        fmul qword ptr [esp + 0x30]
        fmul qword ptr [esp + 0x40]
        fsubr qword ptr [esi + 0x78]
        fld qword ptr [esp + 0x18]
        fcos
        fstp qword ptr [esp + 0x48]
        fld qword ptr [esi + 0x30]
        fmul qword ptr [esp + 0x30]
        fmul qword ptr [esp + 0x48]
        fadd qword ptr [esi + 0x80]
        fmul qword ptr [esp + 0x28]
        fstp qword ptr [esp + 0x10]
        fmul qword ptr [esp + 0x20]
        fst qword ptr [esp + 8]
        fsubr qword ptr [esp + 0x10]
        sub esp, 8
        fstp qword ptr [esp]
        call Menu_SignDouble
        add esp, 8
        cmp edi, eax
        je math_phase_2
        xor eax, eax
        pop edi
        pop esi
        add esp, CM_FRAME
        ret
    math_phase_2:
        fld qword ptr [esp + 8]
        fsub qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x68]
        fsub qword ptr [esp + 0x18]
        fxch st(1)
        fchs
        fxch st(1)
        fcos
        fdiv qword ptr [esi + 8]
        fmul qword ptr [esi]
        fxch st(1)
        fst qword ptr [esp + 8]
        fabs
        fxch st(1)
        fmul qword ptr [esp + 0x30]
        fxch st(1)
        fstp qword ptr [esi + 0x1b8]
        fmul qword ptr [g_raceCollisionSceneTwo]
        fmul qword ptr [g_raceCollisionSceneHalf]
        fcom qword ptr [g_raceCollisionSceneTorqueMaximum]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jne math_phase_3
        mov dword ptr [esp + 0x10], 0x9999999a
        mov dword ptr [esp + 0x14], 0x3fb99999
    math_phase_3:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_raceCollisionSceneTorqueMinimum]
        fnstsw ax
        test ah, 1
        je math_phase_4
        mov dword ptr [esp + 0x10], 0x9999999a
        mov dword ptr [esp + 0x14], 0xbfb99999
    math_phase_4:
        fld qword ptr [esp + 0x20]
        fmul qword ptr [esp + 0x40]
        fld qword ptr [esp + 0x48]
        fmul qword ptr [esp + 0x28]
        fld1
        fadd qword ptr [esp + 0x38]
        fxch st(1)
        faddp st(2), st(0)
        fmul qword ptr [esp + 8]
        fxch st(1)
        fmul qword ptr [esp + 0x10]
        fxch st(1)
        fchs
        fxch st(1)
        fmul qword ptr [esp + 0x30]
        fadd qword ptr [g_raceCollisionSceneOne]
        fdivp st(1), st(0)
        fst qword ptr [esp + 8]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 8]
        fmul qword ptr [esp + 0x20]
        fxch st(1)
        fadd qword ptr [esi + 0x30]
        fld qword ptr [esp + 8]
        fmul qword ptr [esp + 0x28]
        fxch st(2)
        fsubr qword ptr [esi + 0x78]
        fxch st(1)
        fstp qword ptr [esi + 0x30]
        fstp qword ptr [esi + 0x78]
        fadd qword ptr [esi + 0x80]
        mov eax, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 8]
        push eax
        push ecx
        fstp qword ptr [esi + 0x80]
        call Menu_SignDouble
        mov dword ptr [esp + 0x40], eax
        add esp, 8
        fild dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 8]
        push ecx
        push edx
        fmul qword ptr [esp + 0x28]
        fmul qword ptr [g_raceCollisionSceneNegativeNudge]
        fadd qword ptr [esi + 0x68]
        fstp qword ptr [esi + 0x68]
        call Menu_SignDouble
        mov dword ptr [esp + 0x10], eax
        add esp, 8
        mov eax, 1
        fild dword ptr [esp + 8]
        fmul qword ptr [esp + 0x28]
        pop edi
        fmul qword ptr [g_raceCollisionScenePositiveNudge]
        fadd qword ptr [esi + 0x70]
        fstp qword ptr [esi + 0x70]
        pop esi
        add esp, CM_FRAME
        ret
    }
}

/* @original sub_0040F960 (IGN_WIN.EXE @ 0x0040F960, original source unknown) */
/* Native ST0/call/publication schedule exception: windows_race_collision_math.md. */
__declspec(naked)
int32_t sub_0040F960(RaceCollisionMathState *state,const RaceCollisionMathSegment *segments,int32_t count)
{
    enum { CM_FRAME=sizeof(RaceCollisionContactFrame) };
    __asm {
        sub esp, CM_FRAME
        push ebx
        push esi
        push edi
        xor esi, esi
        mov edi, dword ptr [esp + 0xb0]
        push ebp
        add edi, 0x178
        mov ecx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x5c], esi
        cmp ecx, esi
        jle math_phase_3
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x30], eax
    math_phase_0:
        mov eax, dword ptr [esp + 0x30]
        fld qword ptr [eax]
        fmul qword ptr [g_raceCollisionSegmentScale]
        fld qword ptr [eax + 8]
        fmul qword ptr [g_raceCollisionSegmentScale]
        fld qword ptr [eax + 0x10]
        fmul qword ptr [g_raceCollisionSegmentScale]
        fxch st(2)
        fstp qword ptr [esp + 0x78]
        fstp qword ptr [esp + 0x80]
        fstp qword ptr [esp + 0x20]
        fld qword ptr [eax + 0x18]
        fmul qword ptr [g_raceCollisionSegmentScale]
        fld qword ptr [esp + 0x78]
        fsub qword ptr [esp + 0x20]
        fld qword ptr [esp + 0x80]
        fxch st(2)
        fstp qword ptr [esp + 0x70]
        fstp qword ptr [esp + 0x88]
        fsub qword ptr [esp + 0x70]
        lea ebx, [esi*8]
        mov ebp, offset g_raceCollisionSceneEdges
        fstp qword ptr [esp + 0x90]
    math_phase_1:
        fld qword ptr [esp + 0x78]
        fld qword ptr [esp + 0x80]
        fld qword ptr [esp + 0x78]
        fld qword ptr [esp + 0x80]
        mov eax, dword ptr [ebp]
        sub esp, 8
        shl eax, 4
        mov edx, dword ptr [eax + edi + 4]
        lea ecx, [eax + edi]
        mov dword ptr [esp + 0x6c], edx
        /* Authenticated original scheduling NOP at0040FA2C; not extent padding. */
        nop
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [ecx]
        mov ecx, dword ptr [ecx + 8]
        mov dword ptr [esp + 0x68], eax
        fxch st(3)
        fsub qword ptr [esp + 0x68]
        mov eax, dword ptr [ebp + 4]
        mov dword ptr [esp + 0x74], edx
        shl eax, 4
        mov dword ptr [esp + 0x70], ecx
        fxch st(2)
        fsub qword ptr [esp + 0x70]
        fxch st(2)
        fstp qword ptr [esp + 0x20]
        fxch st(1)
        fstp qword ptr [esp + 0x30]
        fld qword ptr [esp + 0x30]
        fmul qword ptr [esp + 0x90]
        fld qword ptr [esp + 0x20]
        fmul qword ptr [esp + 0x98]
        mov edx, dword ptr [eax + edi + 4]
        lea ecx, [eax + edi]
        mov dword ptr [esp + 0x1c], edx
        /* Authenticated original scheduling NOP at0040FA80; not extent padding. */
        nop
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [ecx]
        mov ecx, dword ptr [ecx + 8]
        mov dword ptr [esp + 0x18], eax
        fxch st(2)
        fsub qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x3c], ecx
        fxch st(3)
        fsub qword ptr [esp + 0x3c]
        fxch st(3)
        fstp qword ptr [esp + 0x54]
        fxch st(2)
        fstp qword ptr [esp + 0x4c]
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        fld qword ptr [esp + 0x4c]
        fmul qword ptr [esp + 0x90]
        fld qword ptr [esp + 0x54]
        fmul qword ptr [esp + 0x98]
        mov dword ptr [esp + 0x5c], eax
        add esp, 8
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        mov ecx, dword ptr [esp + 0x5c]
        add esp, 8
        cmp ecx, eax
        je math_phase_2
        fld qword ptr [esp + 0x60]
        fsub qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x68]
        fsub qword ptr [esp + 0x34]
        fld qword ptr [esp + 0x60]
        fsub qword ptr [esp + 0x78]
        fxch st(2)
        fstp qword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x10]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x68]
        fsub qword ptr [esp + 0x80]
        fld qword ptr [esp + 0x60]
        fsub qword ptr [esp + 0x20]
        fxch st(1)
        fmul qword ptr [esp + 0x3c]
        fld qword ptr [esp + 0x68]
        fsub qword ptr [esp + 0x70]
        fxch st(2)
        fstp qword ptr [esp + 0x4c]
        fxch st(1)
        fstp qword ptr [esp + 0x44]
        fsubrp st(1), st(0)
        sub esp, 8
        fstp qword ptr [esp]
        call Menu_SignDouble
        fld qword ptr [esp + 0x4c]
        fmul qword ptr [esp + 0x44]
        fld qword ptr [esp + 0x54]
        fmul qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x5c], eax
        add esp, 8
        sub esp, 8
        fsubp st(1), st(0)
        fstp qword ptr [esp]
        call Menu_SignDouble
        mov ecx, dword ptr [esp + 0x5c]
        add esp, 8
        cmp ecx, eax
        je math_phase_2
        mov eax, dword ptr [esp + 0x8c]
        mov ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x34], ecx
        fld qword ptr [esp + 0x34]
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x54], eax
        mov eax, dword ptr [esp + 0x40]
        fmul qword ptr [esp + 0x54]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x90]
        fstp qword ptr [esp + 0x98]
        mov ecx, dword ptr [esp + 0x9c]
        mov edx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x10], ecx
        fld qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x3c], eax
        fxch st(1)
        fmul qword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0xa0]
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x48], ecx
        mov dword ptr [esp + 0x44], edx
        fsub qword ptr [esp + 0x44]
        fcom qword ptr [g_raceCollisionSceneContactZero]
        fstp qword ptr [esp + 0xa8]
        fnstsw ax
        test ah, 0x40
        jne math_phase_2
        fld qword ptr [esp + 0x28]
        fmul qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x78]
        fmul qword ptr [esp + 0xa0]
        fld qword ptr [esp + 0x98]
        fmul qword ptr [esp + 0x60]
        fld qword ptr [esp + 0x44]
        fsub qword ptr [esp + 0x4c]
        fxch st(3)
        fmul qword ptr [esp + 0x34]
        fsubrp st(2), st(0)
        faddp st(1), st(0)
        fdiv qword ptr [esp + 0xa8]
        fstp qword ptr [esp + 0x28]
        fcom qword ptr [g_raceCollisionSceneContactZero]
        fstp qword ptr [esp + 0xa8]
        fnstsw ax
        test ah, 0x40
        jne math_phase_2
        fld qword ptr [esp + 0x18]
        fmul qword ptr [esp + 0x54]
        fld qword ptr [esp + 0x80]
        fmul qword ptr [esp + 0x98]
        fld qword ptr [esp + 0xa0]
        fmul qword ptr [esp + 0x68]
        fxch st(2)
        fmul qword ptr [esp + 0x3c]
        cmp ebx, 0x40
        fsubrp st(1), st(0)
        faddp st(1), st(0)
        fdiv qword ptr [esp + 0xa8]
        fstp qword ptr [esp + 0x18]
        jge math_phase_4
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [g_raceCollisionSceneX + ebx + 4], eax
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [g_raceCollisionSceneX + ebx], ecx
        mov dword ptr [g_raceCollisionSceneZ + ebx + 4], edx
        mov eax, dword ptr [esp + 0x18]
        add ebx, 8
        inc esi
        mov dword ptr [g_raceCollisionSceneZ + ebx - 8], eax
    math_phase_2:
        add ebp, 8
        cmp ebp, offset g_raceCollisionSceneEdges + 32
        jb math_phase_1
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x5c]
        add eax, 0x20
        inc ecx
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x5c], ecx
        cmp ecx, edx
        jl math_phase_0
    math_phase_3:
        cmp esi, 1
        jg math_phase_5
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_4:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    math_phase_5:
        xor ecx, ecx
        test esi, esi
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x1c], ecx
        jle math_phase_7
        fld qword ptr [esp + 0x28]
        fld qword ptr [esp + 0x18]
        mov eax, esi
    math_phase_6:
        fld qword ptr [g_raceCollisionSceneX + ecx]
        faddp st(2), st(0)
        fadd qword ptr [g_raceCollisionSceneZ + ecx]
        add ecx, 8
        dec eax
        jne math_phase_6
        fstp qword ptr [esp + 0x18]
        fstp qword ptr [esp + 0x28]
    math_phase_7:
        fld qword ptr [esp + 0x28]
        xor ebx, ebx
        mov dword ptr [esp + 0x20], esi
        fild dword ptr [esp + 0x20]
        xor edi, edi
        lea eax, [esi - 2]
        test eax, eax
        fdiv st(1), st(0)
        fdivr qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x18], ebx
        mov dword ptr [esp + 0x1c], ebx
        fstp qword ptr [esp + 0x70]
        fstp qword ptr [esp + 0x28]
        jl math_phase_12
        lea edx, [esi - 1]
    math_phase_8:
        mov ecx, edi
        cmp edi, edx
        jg math_phase_11
        mov ebp, ebx
    math_phase_9:
        fld qword ptr [g_raceCollisionSceneX + ebx]
        fsub qword ptr [g_raceCollisionSceneX + ebp]
        fld qword ptr [g_raceCollisionSceneZ + ebx]
        fsub qword ptr [g_raceCollisionSceneZ + ebp]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fcom qword ptr [esp + 0x18]
        fstp qword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jne math_phase_10
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x10], edi
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x34], ecx
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x18], eax
    math_phase_10:
        add ebp, 8
        inc ecx
        cmp ecx, edx
        jle math_phase_9
    math_phase_11:
        add ebx, 8
        inc edi
        lea eax, [esi - 2]
        cmp edi, eax
        jle math_phase_8
    math_phase_12:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x34]
        fld qword ptr [g_raceCollisionSceneZ + eax*8]
        fsub qword ptr [g_raceCollisionSceneZ + ecx*8]
        fcom qword ptr [g_raceCollisionSceneContactZero]
        fstp qword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x40
        je math_phase_13
        mov eax, dword ptr [esp + 0x10]
        fld qword ptr [g_raceCollisionSceneX + eax*8]
        fsub qword ptr [g_raceCollisionSceneX + ecx*8]
        fcomp qword ptr [g_raceCollisionSceneContactZero]
        fnstsw ax
        test ah, 0x40
        je math_phase_13
        xor eax, eax
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x24], eax
        jmp math_phase_14
    math_phase_13:
        fld qword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x34]
        fld qword ptr [g_raceCollisionSceneX + eax*8]
        fsub qword ptr [g_raceCollisionSceneX + ecx*8]
        fpatan
        fstp qword ptr [esp + 0x20]
    math_phase_14:
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x74]
        push eax
        mov eax, dword ptr [esp + 0x74]
        push ecx
        mov ecx, dword ptr [esp + 0x34]
        push edx
        mov edx, dword ptr [esp + 0x34]
        push eax
        mov eax, dword ptr [esp + 0xc4]
        push ecx
        push edx
        push eax
        call sub_0040F6F0
        mov ecx, dword ptr [esp + 0xd0]
        add esp, 0x1c
        push 0x3ff00000
        push 0
        push ecx
        call sub_0040FEE0
        add esp, 0xc
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CM_FRAME
        ret
    }
}

typedef char RaceNotificationNativeLayout[(sizeof(RaceNotification)==120 && offsetof(RaceNotification,active)==0 && offsetof(RaceNotification,duration_ticks)==104 && offsetof(RaceNotification,elapsed_ticks)==112 && sizeof(g_pRaceNotifications)==4 && RACE_MAX_NOTIFICATIONS==5)?1:-1];

/* Remaining original insertion fields;the prior120-byte layout check remains. */
typedef char Race_NotificationInsertionFields[(offsetof(RaceNotification,text)==4 && offsetof(RaceNotification,y_offset)==108 && offsetof(RaceNotification,target_player)==116)?1:-1];

/* Native presentation mode and signed dimension operand widths. */
typedef char Race_PresentationViews[(sizeof(g_raceViewportMode4949C4)==4 && sizeof(g_gameWidth553000)==4 && sizeof(g_gameHeight563C10)==4)?1:-1];

/* Writable format strings at VA 004995EC, in original address order. */
struct RaceTelemetryFormats {
    char speed[12], difference[16], type2[12], type1[12], squashed[16];
    char road[16], roll[12], recording[12], fps[8];
} g_raceTelemetryFormats = {
    "SPEED %.3f", "SKILLNAD %.3f", "TYPE2 %d", "TYPE1 %d", "SQUASHED2 %d",
    "OLDROADNR %d", "ROLL %.1f", "RECORDING!", "FPS %d"
};
typedef char Race_TelemetryFormatsSize[(sizeof(g_raceTelemetryFormats) == 116) ? 1 : -1];

volatile int32_t g_raceShowFps = 0;       /* VA 004949B4 */
volatile int32_t g_raceShowRecording = 0; /* VA 004949DC */
extern volatile uint32_t g_viewportDebugFlags;

/* @original Race_DrawTelemetryOverlay (IGN_WIN.EXE @ 0x0043E9C0, original source unknown)
 * @fidelity EXACT
 */
void Race_DrawTelemetryOverlay(void)
{
    char text[32];

#define DRAW_TELEMETRY(x, y) Menu_DrawHUDText(x, y, text, g_gameSurfaceBuffer563DB0, \
    g_gameWidth553000, g_pHudFontData525E58, 20)
    if (g_raceShowFps) {
        sprintf(text, g_raceTelemetryFormats.fps, g_timerFrameRateEstimate);
        DRAW_TELEMETRY(270, 0);
    }
    if (g_raceShowRecording == 1) {
        sprintf(text, g_raceTelemetryFormats.recording);
        DRAW_TELEMETRY(150, 10);
    }
    if (g_variable5532B0 == 1) {
        sprintf(text, g_raceTelemetryFormats.roll, (double)((int32_t)g_viewportDebugFlags / 10));
        DRAW_TELEMETRY(5, 30);
        return;
    }

    sprintf(text, g_raceTelemetryFormats.road, *(int32_t *)(g_pGameRacerStates + 0x364));
    DRAW_TELEMETRY(5, 10);
    sprintf(text, g_raceTelemetryFormats.squashed, *(int32_t *)(g_pGameRacerStates + 0x4dac));
    DRAW_TELEMETRY(5, 20);
    sprintf(text, g_raceTelemetryFormats.type1, *(int32_t *)(g_pGamePlayers + 4));
    DRAW_TELEMETRY(0, 40);
    sprintf(text, g_raceTelemetryFormats.type2, *(int32_t *)(g_pGamePlayers + 0x50));
    DRAW_TELEMETRY(0, 50);
    {
        /* Both fields use one native snapshot of the racer pointer. Keeping
         * the cell view in this expression lets VC4.2 share that load. */
        const RaceVerticalBodyView *const *racer =
            (const RaceVerticalBodyView *const *)&g_pGameRacerStates;
        sprintf(text, g_raceTelemetryFormats.difference,
            fabs((*racer)->old_ground_y - (*racer)->ground_y));
    }
    DRAW_TELEMETRY(0, 60);
    sprintf(text, g_raceTelemetryFormats.speed, fabs(*(const double *)(g_pGameRacerStates + 0x118)));
    DRAW_TELEMETRY(0, 70);
#undef DRAW_TELEMETRY
}

typedef struct RaceLapClock {
    uint32_t low, high;
    double elapsed;
    uint8_t gap[32];
    double start;
} RaceLapClock;
enum {
    LAP_COUNT = offsetof(RaceStandingFields, completed_laps),
    LAP_QUIT = offsetof(RaceStandingFields, has_quit_or_finished),
    LAP_CLOCK = offsetof(RaceStandingFields, race_time_snapshot_low),
    LAP_HIGH = LAP_CLOCK + offsetof(RaceLapClock, high),
    LAP_ELAPSED = LAP_CLOCK + offsetof(RaceLapClock, elapsed),
    LAP_START = LAP_CLOCK + offsetof(RaceLapClock, start),
    LAP_STRIDE = 0x484c
};
typedef char RaceLapClockLayout[(LAP_COUNT == 0x374 && LAP_QUIT == 0x528 &&
    LAP_CLOCK == 0x3a4 && LAP_HIGH == 0x3a8 && LAP_ELAPSED == 0x3ac && LAP_START == 0x3d4) ? 1 : -1];
typedef union RaceLapRecord {
    RaceStandingFields standings;
    uint8_t bytes[LAP_STRIDE];
} RaceLapRecord;
typedef char RaceLapStrideLayout[sizeof(RaceLapRecord) == LAP_STRIDE ? 1 : -1];

/*
 * @original Race_UpdateLapTimes (IGN_WIN.EXE @ 0x004410C0, race.c)
 * @fidelity EXACT
 */
void Race_UpdateLapTimes(void) {
    int32_t i;
    volatile RaceStandingFields *racer;
    double now;
    uint8_t *active;

    for (i = 0; i < *(volatile int32_t *)&g_NumRacers; ++i) {
        /* The mode-three path tests the quit flag twice through the live root. */
        if (g_gameMode527F6C != 3) {
            racer = &((RaceLapRecord *)g_pGameRacerStates)[i].standings;
            if (racer->completed_laps < 3) goto eligible;
            if (g_gameMode527F6C != 3) continue;
        }
        racer = &((RaceLapRecord *)g_pGameRacerStates)[i].standings;
        if (racer->has_quit_or_finished) continue;
eligible:
        racer = &((RaceLapRecord *)g_pGameRacerStates)[i].standings;
        if (!racer->has_quit_or_finished) {
            racer->race_time_snapshot_high = ((const volatile uint32_t *)&g_raceTime553090)[1];
            racer->race_time_snapshot_low = ((const volatile uint32_t *)&g_raceTime553090)[0];
            now = g_raceTime553090;
            active = ((RaceLapRecord *)g_pGameRacerStates)[i].bytes;
            *(double *)(active + LAP_ELAPSED) = now - *(double *)(active + LAP_START);
        }
    }
}

/* Original writable words at VA 0x004974A8. The signed remainder in
 * sub_00444FA0 can reach the last nine through negative displacements. */
#pragma data_seg(".RTEXT$V1")
int32_t g_raceSurfaceVoicePrecedingRates[10] =
    {15000, 1000, 0, 0, 1000, 0, 0, 15000, 0, 0};
int32_t g_raceSurfaceVoiceRates[9] =
    {16384, 24576, 0, 24576, 0, 0, 0, 16384, 0}; /* VA 0x004974D0 */
#pragma data_seg()

#pragma data_seg(".RTEXT$V2")
int32_t g_raceHudAssetTableCompact[144] = {
    0, 0, 55, 8, 0, 8, 42, 8, 0, 16,
    23, 8, 0, 24, 41, 33, 0, 57, 13, 22,
    13, 57, 13, 22, 26, 57, 13, 22, 39, 57,
    13, 22, 52, 57, 13, 22, 65, 57, 13, 22,
    78, 57, 13, 22, 91, 57, 13, 22, 104, 57,
    13, 22, 0, 75, 24, 22, 54, 0, 16, 16,
    70, 0, 16, 16, 86, 0, 16, 16, 102, 0,
    16, 16, 118, 0, 16, 16, 54, 16, 16, 16,
    70, 16, 16, 16, 86, 16, 16, 16, 54, 32,
    16, 16, 70, 32, 16, 16, 86, 32, 16, 16,
    102, 32, 16, 16, 0, 79, 8, 8, 21, 89,
    10, 29, 21, 79, 10, 10, 31, 79, 10, 10,
    21, 89, 10, 29, 0, 87, 7, 9, 0, 0,
    1, 1, 123, 139, 104, 33, 0, 0, 14, 14,
    127, 0, 20, 18,
};
int32_t g_raceHudAssetTableStandard[144] = {
    0, 0, 83, 12, 0, 12, 70, 12, 0, 24,
    27, 12, 0, 36, 78, 64, 0, 100, 22, 39,
    22, 100, 22, 39, 44, 100, 22, 39, 66, 100,
    22, 39, 88, 100, 22, 39, 110, 100, 22, 39,
    132, 100, 22, 39, 154, 100, 22, 39, 176, 100,
    22, 39, 0, 139, 46, 44, 83, 0, 32, 32,
    115, 0, 32, 32, 147, 0, 32, 32, 179, 0,
    32, 32, 211, 0, 32, 32, 104, 32, 32, 32,
    136, 32, 32, 32, 168, 32, 32, 32, 104, 64,
    32, 32, 136, 64, 32, 32, 168, 64, 32, 32,
    200, 64, 32, 32, 109, 139, 14, 14, 46, 159,
    21, 58, 46, 139, 21, 20, 88, 139, 21, 20,
    0, 139, 9, 100, 9, 139, 12, 17, 9, 207,
    10, 19, 123, 139, 104, 33, 0, 0, 28, 28,
    127, 0, 20, 18,
};
int32_t g_raceHudAssetTableWide[144] = {
    0, 0, 161, 24, 0, 24, 129, 24, 0, 48,
    64, 24, 0, 72, 157, 130, 0, 56, 45, 76,
    45, 56, 45, 76, 90, 56, 45, 76, 135, 56,
    45, 76, 180, 56, 45, 76, 0, 132, 45, 76,
    45, 132, 45, 76, 90, 132, 45, 76, 135, 132,
    45, 76, 0, 139, 46, 44, 83, 0, 32, 32,
    115, 0, 32, 32, 147, 0, 32, 32, 179, 0,
    32, 32, 211, 0, 32, 32, 104, 32, 32, 32,
    136, 32, 32, 32, 168, 32, 32, 32, 104, 64,
    32, 32, 136, 64, 32, 32, 168, 64, 32, 32,
    200, 64, 32, 32, 0, 202, 29, 29, 161, 88,
    45, 111, 161, 0, 45, 44, 161, 44, 45, 44,
    0, 139, 9, 100, 9, 139, 12, 17, 9, 207,
    10, 19, 123, 139, 104, 33, 0, 0, 56, 56,
    83, 0, 44, 38,
};
#pragma data_seg()

#pragma data_seg(".RTEXT$V3")
int32_t g_sysGfxSpriteTableData[4] = { 236, 0, 20, 20 }; /* VA 0x00497BB8 */
int32_t g_raceHudPositionCompact[8] = {
    15, 32, 42, 52, 4, -20, -18, -11
};
int32_t g_raceHudPositionStandard[8] = {
    20, 46, 59, 72, 8, -40, -44, -29
};
int32_t g_raceHudPositionWide[8] = {
    40, 98, 124, 150, 16, -80, -88, -56
};
#pragma data_seg()

#pragma data_seg(".RTEXT$V4")
int32_t g_raceHudAssetCoordinateCompact[28] = {
    24, 4, -27, -13, -37, -41, -32,
    -27, -19, -24, -16, 1, 12, -12,
    -70, -12, -78, -10, -44, -6, 14,
    -101, 14, -50, 96, 30, -197, 1,
};
int32_t g_raceHudAssetCoordinateStandard[28] = {
    33, 8, -55, -28, -73, -88, -69,
    -62, -43, -56, -37, 3, 26, -23,
    -130, -23, -150, -19, -79, -7, 14,
    -101, 14, -50, 96, 30, -176, 1,
};
#pragma data_seg()

#pragma data_seg(".RTEXT$V6")
volatile int32_t g_raceCdTrackTable497EB8[7] = {2, 3, 4, 5, 6, 6, 7};
#pragma data_seg()

/* Writable effect rectangles. The declared views retain their consumed extents. */
#pragma data_seg(".RTEXT$W1")
int32_t g_raceCheckpointTextureRects[16][4] = {
    {0, 0, 64, 64},
    {64, 0, 128, 64},
    {128, 0, 192, 64},
    {192, 0, 256, 64},
    {0, 64, 64, 128},
    {64, 64, 128, 128},
    {128, 64, 192, 128},
    {192, 64, 256, 128},
    {0, 128, 64, 192},
    {64, 128, 128, 192},
    {128, 128, 192, 192},
    {192, 128, 256, 192},
    {0, 192, 64, 256},
    {64, 192, 128, 256},
    {128, 192, 192, 256},
    {192, 192, 256, 256},
};

int32_t g_raceSmokeFrames[18][4] = { /* VA00497FF8; retain both duplicate rectangles. */
    {0,0,64,64},
    {64,0,128,64},
    {128,0,192,64},
    {192,0,256,64},
    {0,64,64,128},
    {64,64,128,128},
    {128,64,192,128},
    {192,64,256,128},
    {192,64,256,128},
    {0,128,64,192},
    {64,128,128,192},
    {128,128,192,192},
    {192,128,256,192},
    {0,192,64,256},
    {64,192,128,256},
    {128,192,192,256},
    {192,192,256,256},
    {192,192,256,256},
};

int32_t g_raceEffectFrames498118[9][4] = {
    {0,0,64,64}, {64,0,128,64}, {128,0,192,64}, {192,0,256,64},
    {0,64,64,128}, {64,64,128,128}, {128,64,192,128}, {192,64,256,128},
    {192,64,256,128}
};

int32_t g_raceMovingFrames[15][4] = { /* VA004981A8 */
    {0,0,64,64},
    {64,0,128,64},
    {128,0,192,64},
    {192,0,256,64},
    {0,64,64,128},
    {64,64,128,128},
    {128,64,192,128},
    {192,64,256,128},
    {0,128,64,192},
    {64,128,128,192},
    {128,128,192,192},
    {192,128,256,192},
    {0,192,64,256},
    {64,192,128,256},
    {128,192,192,256},
};
static int32_t g_raceMovingFramesTail[1][4] = {{192,192,256,256}};

int32_t g_raceRandomParticleFrames[7][4] = { /* VA004982A8 */
    {0,0,64,64}, {64,0,128,64}, {128,0,192,64}, {192,0,256,64},
    {0,64,64,128}, {64,64,128,128}, {128,64,192,128}
};
static int32_t g_raceRandomParticleFramesTail[9][4] = {
    {192,64,256,128}, {0,128,64,192}, {64,128,128,192}, {128,128,192,192},
    {192,128,256,192}, {0,192,64,256}, {64,192,128,256}, {128,192,192,256},
    {192,192,256,256}
};

int32_t g_raceTransitionFramesA[4][4] = {
    {0,0,42,42}, {42,0,84,42}, {84,0,126,42}, {126,0,168,42}
};

int32_t g_raceTransitionFramesB[4][4] = {
    {0,42,42,84}, {42,42,84,84}, {84,42,126,84}, {126,42,168,84}
};
static int32_t g_raceTransitionFramesBTail[1][4] = {{33,84,66,117}};

int32_t g_raceTransitionBaseFrame[4] = {0,148,33,181};
#pragma data_seg()



/* Borrowed stack view: unsupported prompt values read the unset width slot. */
typedef struct RaceConfirmDialogFrame {
    uint32_t saved_edi, saved_esi, saved_ebx;
    int32_t unset_text_width;
    uint32_t return_address;
} RaceConfirmDialogFrame;
typedef char RaceConfirmDialogNativeViews[(sizeof(RaceConfirmDialogFrame)==20 &&
    offsetof(RaceConfirmDialogFrame,unset_text_width)==12 && sizeof(FontSlot)==1600 &&
    offsetof(FontSlot,alignment)==4 && sizeof(g_SystemFonts[1])==4 &&
    sizeof(g_restartConfirmStrings[0])==30 && sizeof(g_quitConfirmStrings[0])==30 &&
    offsetof(MenuPersistentSettings,menu_setting_difficulty)==0x593) ? 1 : -1];

/*
 * @original Race_DrawConfirmDialog (IGN_WIN.EXE @ 0x00438880, race.c)
 * @fidelity EXACT
 */
/* Preserve native state reloads, inherited-DF clear, unset width and call order.
 * Complete C controls remain463/460/471 versus466 bytes. The two NOPs are the
 * original instructions at438A2B/438A4A, not inserted alignment or opcode data.
 * See docs/ghidra/windows_race_confirm_dialog_matching.md. */
__declspec(naked)
void Race_DrawConfirmDialog(void)
{
    __asm {
        sub esp, 4
        push ebx
        push esi
        push edi
        mov esi, g_pGameSurfaceBuffer563D40
        add esi, 0x25800
        push 8
        push 480
        push 320
        push 320
        mov edi, esi
        push esi
        call Gfx_ConfigureDispatch
        add esp, 20
        mov eax, g_pGameColorLookup
        mov ecx, 8000
        mov g_spriteRenderLookup, eax
        xor eax, eax
        rep stosd
        mov eax, g_ConfirmationPromptType
        cmp eax, 2
        jne confirm_measure_quit
        mov eax, dword ptr [g_SystemFonts+4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]
        add eax, eax
        lea ecx, [eax+eax*2]
        lea eax, [ecx+ecx*4]
        add eax, offset g_restartConfirmStrings
        push eax
        call Font_GetTextWidth
        add esp, 8
        jmp confirm_background
confirm_measure_quit:
        mov eax, g_ConfirmationPromptType
        cmp eax, 1
        jne confirm_unset_width
        mov eax, dword ptr [g_SystemFonts+4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]
        add eax, eax
        lea ecx, [eax+eax*2]
        lea eax, [ecx+ecx*4]
        add eax, offset g_quitConfirmStrings
        push eax
        call Font_GetTextWidth
        add esp, 8
        jmp confirm_background
confirm_unset_width:
        mov eax, [esp+12]
confirm_background:
        push 0
        mov ecx, 148
        cdq
        push 0
        push eax
        push 0
        sub eax, edx
        sar eax, 1
        sub ecx, eax
        push ecx
        call Menu_AddBackgroundNode
        add esp, 20
        push 320
        push esi
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts+4]
        mov ebx, g_ConfirmationPromptType
        lea edx, [ecx+ecx*4]
        lea eax, [edx+edx*4]
        shl eax, 6
        cmp ebx, 2
        mov dword ptr g_fonts[eax+4], 1
        jne confirm_draw_quit
        push 12
        mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]
        push 160
        add eax, eax
        push ecx
        lea ecx, [eax+eax*2]
        lea eax, [ecx+ecx*4]
        add eax, offset g_restartConfirmStrings
        jmp confirm_draw_text
confirm_draw_quit:
        mov eax, g_ConfirmationPromptType
        cmp eax, 1
        jne confirm_blit
        push 12
        mov eax, dword ptr [g_SystemFonts+4]
        push 160
        push eax
        mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]
        add eax, eax
        lea ecx, [eax+eax*2]
        lea eax, [ecx+ecx*4]
        add eax, offset g_quitConfirmStrings
confirm_draw_text:
        push eax
        call Font_DrawText
        add esp, 16
confirm_blit:
        mov eax, dword ptr [g_SystemFonts+4]
        lea ecx, [eax+eax*4]
        mov edx, g_pShadeTable5DFE64
        lea eax, [ecx+ecx*4]
        mov ecx, g_gameWidth553000
        shl eax, 6
        push ecx
        push 320
        push edx
        mov dword ptr g_fonts[eax+4], 0
        mov eax, g_gameHeight563C10
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 15
        push eax
        mov eax, ecx
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 160
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push 34
        push 320
        push 0
        push 0
        push esi
        call Race_ShadeBlit
        add esp, 44
        mov ecx, g_gameHeight563C10
        mov edx, g_gameWidth553000
        nop
        push 8
        push ecx
        push edx
        push edx
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_ConfigureDispatch
        add esp, 20
        mov ecx, g_pShadeTable5DFE64
        mov g_spriteRenderLookup, ecx
        nop
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}



/* @original sub_00429280 (IGN_WIN.EXE @ 0x00429280, original source unknown)
 * FPATAN returns in ST(0). Compare the extended phase before its binary64
 * spill, including the unordered case. See windows_race_line_math.md.
 */
double sub_00429280(double first, double second)
{
    double phase = atan2(first, second) - g_raceHeadingQuarterTurn;
    if (phase < g_raceHeadingZero) {
        /* Read the rounded binary64 phase before adding the turn. */
        double stored_phase = *(const volatile double *)&phase;
        phase = stored_phase + g_raceHeadingTurn;
    }
    return g_raceHeadingTurn - phase;
}
