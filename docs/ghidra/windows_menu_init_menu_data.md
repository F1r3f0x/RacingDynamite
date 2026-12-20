# Analysis Evidence: Menu_InitMenuData (IGN_WIN.EXE @ 0x004029A0)

## Overview
- **RVA**: `0x29A0` (Virtual Address `0x004029A0`)
- **Symbol**: `Menu_InitMenuData`
- **Module**: `menu`
- **Source**: `decomp/src/menu.c`, `decomp/include/menu.h`
- **Byte Size**: 575 bytes (`0x23F`)
- **FPO / Stack**: Local stack allocation of 4 bytes (`0x04`), preserves `esi` and `edi`. FPO record `(575, 1, 0, 517)`.
- **Calling Convention**: `__cdecl int32_t Menu_InitMenuData(void)`
- **Fidelity**: `EXACT`

## Disassembly Analysis
The routine initializes primary menu graphics, palettes, fonts, screen configurations, and 3D camera settings:
1. Resets menu sub-state `g_menuSubState = 0` (`0x004BE600`) and mode `g_menuResolutionMode = 0` (`0x004BE730`).
2. Uses `Crt_New` to allocate a 768-byte palette buffer `g_menuPalette` (`0x004BE614`), reads `"baltazar\\data\\menu.col"` via `File_ReadAt` with size 768 and offset 8, and sets `g_menuActivePalette = g_menuPalette` (`0x004BE5B0`).
3. Uses `Crt_New` to allocate 64,321 bytes (`0xFB41`) for `g_menuFrameBuffer` (`0x004BE840`).
4. Invokes `Lisa_InitEngineMemory()` (`0x004468D0`), stores the camera object into `g_menuCameraObject` (`0x004BE818`), and sets `g_menuSkipInitPresentation = 1` (`0x004BE65C`).
5. Calls `Menu_InitDisplayMode()` (`0x00403B10`) and applies `g_menuActivePalette` via `Gfx_SetPaletteNative` (`0x00456C40`).
6. If `g_menuLoadSettingsFlag` (`0x0047DC68`) is non-zero:
   - Checks if `"ign_win.btz"` is readable (`File_CheckReadable`).
   - Reads 4 bytes version header at offset 0 (`File_ReadAt`).
   - If version matches `0x1E` (30): reads four bytes into `&g_menuLanguageIndex` (`0x004BE60C`) at file offset 1,427 (`0x4BFB13 - 0x4BF580`).
   - Otherwise, defaults `g_menuLanguageIndex = 0`.
   - Iterates fonts 0 through 9, initializing `is_proportional = 1` and `extra_spacing = 0`.
7. Uses `Crt_New` to allocate 131,071 bytes (`0x1FFFF`) for `g_menuTabRawBuffer` (`0x004BE870`), computes 64KB-aligned buffer `g_menuTabBuffer` (`0x004BE86C`), and reads 65,536 bytes (`0x10000`) from `"baltazar\\data\\menu.tab"` at offset 0.
8. Stores aligned buffer into `g_menuShadeTablePtr` (`0x004BE610`) and `g_spriteRenderLookup` (`0x0063F2D8`).
9. Configures surface stride/dimensions via `Gfx_ConfigureDispatch(g_menuFrameBuffer, width, width, height, 8)` (`0x00456CC0`).
10. Clears framebuffer (`memset(g_menuFrameBuffer, 0, 64000)`), measures `"LOADING"` text for current language via `Font_GetTextWidth`, renders centered text at `(160 - width / 2, 94)` with `g_SystemFonts[7]`, and calls `Menu_FlipScreen()` (`0x00403DA0`).
11. Initializes Lisa spatial grid via `Lisa_InitSpatialGrid(2000, 2000, 11)` (`0x00446CA0`).
12. Clears camera `render_pass_options[1]` at offset `+0x3C`.
13. Sets active draw buffer `g_menuActiveDrawBuffer = g_menuFrameBuffer` (`0x00498734`).
14. Calls `Menu_InitRasterizer(width, height, 0)` (`0x00402BE0`).
15. Calls `Menu_InitAudio()` (`0x00403BC0`).
16. Calls `Input_PollNative()` (`0x00455EF0`).
17. Calls `Menu_InitAssets()` (`0x00403E80`) and returns its EAX value after the epilogue. The dispatcher calls this entry at VA `4172DE` and tests EAX at `4172E3`; declaring this routine void was a reconstruction error.

## Global Variable Mappings
- `0x004BE600`: `g_menuSubState` (`volatile int32_t`)
- `0x004BE730`: `g_menuResolutionMode` (`int32_t`)
- `0x004BE614`: `g_menuPalette` (`uint8_t * volatile`)
- `0x004BE5B0`: `g_menuActivePalette` (`uint8_t * volatile`)
- `0x004BE840`: `g_menuFrameBuffer` (`uint8_t *`)
- `0x004BE65C`: `g_menuSkipInitPresentation` (`int32_t`)
- `0x004BE818`: `g_menuCameraObject` (`LisaCamera *`)
- `0x0047DC68`: `g_menuLoadSettingsFlag` (`volatile int32_t`)
- `0x004BE60C`: `g_menuLanguageIndex` (`volatile int32_t`)
- `0x0063F2EC`: `g_fonts[0].is_proportional` (`int32_t`)
- `0x004BE870`: `g_menuTabRawBuffer` (`uint8_t * volatile`)
- `0x004BE86C`: `g_menuTabBuffer` (`uint8_t * volatile`)
- `0x004BE610`: `g_menuShadeTablePtr` (`uint8_t * volatile`)
- `0x0063F2D8`: `g_spriteRenderLookup` (`volatile unsigned int`)
- `0x0047DC30`: `g_screenResolutions` (`ScreenResolution[3]`)
- `0x00552FEC`: `g_SystemFonts[7]` (`volatile int`)
- `0x0047E0A0`: `g_menuLanguageStringTable` (`const char *[6][50]`)
- `0x00498734`: `g_menuActiveDrawBuffer` (`uint8_t * volatile`)

## Caller binding correction, 2026-11-03

The explicit integer return preserves the authenticated caller contract. The
normal-return child returns 1; a provisional compiler can infer that constant
from the same translation unit. Counterfactual mocked child returns are not
a proof obligation for the real child chain. Focused scratch comparisons have
executed the actual child across six languages, with file/graphics/configuration
boundaries modeled. Production validation belongs to the frontend caller
contract; native startup and private-frame identity remain unproven.

## Native initialization schedule

The identity-first Ghidra read covers all 153 instructions and the sole
direct call from Game_StateDispatcher at 0x4172DE. All three allocations
target Crt_New at 0x4694B0. The settings language offset is formed by
subtracting two relocated addresses in the same persistent settings record.
The original sets the skip-presentation flag before publishing the camera,
clears the framebuffer with REP STOSD, and reloads both the font and language
after text measurement. It rereads the resolution after spatial-grid setup.

Complete-owner C trials with the native allocator, settings offset and live
reloads produced 551 to 599 bytes. The symbolic inline routine preserves
the original calls, address arithmetic, write widths and reload schedule.
Its 575 bytes match after verified relocations. The menu frame verifier
checks the five-byte prologue, one local word and two saved registers in the
original and linked debug records.

The three writable pointers at 0x4BE614, 0x4BE86C and 0x4BE870 occupy distinct
zero DWORDs in the authenticated loader-zero tail. Initializer operands
0x4029C5 and 0x4029DF access the palette pointer. Operands 0x402AC9 and
0x402ADD access the aligned lookup pointer, and 0x402AB3 accesses the raw
lookup allocation. These cells now use the shared zero backing with their
existing volatile pointer declarations. Other functions in the menu owner
continue to use the same cells.

The compiler renumbers eight binary64 labels. The four previously matching
consumers retain identical code and zero-addend DIR32 sites, and the eight
compiled constants retain their read-only section offsets and original
values. The CDP checks reverify the notification zero and page-frame
centisecond cell against the original operands.

| Consumer RVA | Revised labels | Original VAs |
|---|---|---|
| 0x3DF0 | `$T28487`, `$T28489` | 0x479110, 0x479128 |
| 0x4380 | `$T28488` | 0x479140 |
| 0x9FB0 | `$T28535` | 0x479200 |
| 0xC520 | `$T28708`, `$T28709` | 0x479278, 0x479280 |
| 0x115B0 | `$T28658`, `$T28659` | 0x4793A8, 0x4793C0 |

## Windows C review at 0x29a0

The exact classification above describes the archived implementation.
The [C initializer](../../decomp/src/menu.c) leaves language and font defaults
alone when settings loading is disabled. With loading enabled, the version
word starts at zero. A one-byte read of 30 can therefore select the language
read at offset 1427 even when the read reports failure. If that second read
writes nothing, the previous language survives. A missing file or mismatched
version instead selects language zero. After text measurement the initializer
reloads both language and font. It returns the asset loader's value unchanged
to the dispatcher, which exits on zero.

The [review](../../tracking/behavior/0x29a0.json) compares ordered writes,
calls, final memory, returns and two null-pointer faults against Windows.
The [runner](../../tests/menu_init_data/run.py) models file transfers and
callbacks. The linked startup fixture uses synthetic assets and four settings
profiles. Leaving camera option 1 enabled fails its first profile. These
checks do not establish actual short-read frequency, rendering or gameplay.
