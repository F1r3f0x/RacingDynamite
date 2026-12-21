# Analysis Evidence: Menu_InitAssets (IGN_WIN.EXE @ 0x00403E80)

The [current C startup review](../ports/menu-engine-setup.md) supersedes
earlier implementation and verification status here. Original observations
and historical code comparisons below are retained.

## Overview
- **RVA**: `0x3E80` (Virtual Address `0x00403E80`)
- **Symbol**: `Menu_InitAssets`
- **Module**: `menu`
- **Source**: `decomp/src/menu.c`, `decomp/include/menu.h`
- **Byte Size**: 1165 bytes (`0x48D`)
- **FPO / Stack**: Preserves `ebx`, `esi`, `edi`, `ebp`. FPO record `(1165, 0, 0, 5132)`.
- **Calling Convention**: `__cdecl int32_t Menu_InitAssets(void)` (returns 1)
- **Fidelity**: `EXACT`

## Disassembly Analysis
The routine initializes menu pictures, textures, palettes, transition timers, and registers 16 UI sprite handles:
1. Zeroes transition timers and flags:
   - `g_menuExitRequested = 0` (`0x004BE828`)
   - `g_menuPresentedFrameCount = 0` (`0x004BE72C`)
   - `g_menuWaveTimerLow = 0` (`0x004BE5A8`)
   - `g_menuWaveTimerHigh = 0` (`0x004BE5AC`)
   - `g_menuTransitionTimerA = 0.0` (`0x004BE8C0`, 8 bytes)
   - `g_menuTransitionTimerB = 0.0` (`0x004BE8A0`, 8 bytes)
   - `g_menuPendingMultiplayerSelection = 0` (`0x004BE634`)
   - `g_menuTickResult = 1` (`0x004BE5A0`)
2. Allocates scratch palette and texture buffers:
   - `g_menuPaletteData = Crt_New(0x300)` (`0x004BEB38`), zeroed with 0x00
   - `g_menuPaletteBufferPrimary = Crt_New(0x300)` (`0x004BE580`), filled with 0xFF
   - `g_menuPaletteBufferSecondary = Crt_New(0x300)` (`0x004BE720`)
   - `g_menuBackdropPixelBuffer = Crt_New(0xFB41)` (`0x004BE81C`, 64,321 bytes)
   - `g_menuPageBackgroundBuffer = Crt_New(0xFB41)` (`0x004BE8B8`, 64,321 bytes)
3. Allocates `g_menuPalette = Crt_New(0x300)` (`0x004BE614`) and reads `"baltazar\\data\\menu.col"` (size 0x300, offset 8).
4. Allocates menu asset picture buffers and loads files via `File_ReadAt`:
   - `g_menuCarsPic = Crt_New(0x1E786)` (`0x004BE84C`) <- `"baltazar\\data\\bilar.pic"`, size 0x1E786, offset 0x34E
   - `g_menuTrackSprPic = Crt_New(0x1374F)` (`0x004BE820`) <- `"baltazar\\data\\trk_spr.pic"`, size 0x1374F, offset 0x34E
   - `g_menuLogoPic = Crt_New(0x2685)` (`0x004BEB48`) <- `"baltazar\\data\\ign_logo.pic"`, size 0x2685, offset 0x34E
   - `g_menuCarSelPic = Crt_New(0x49B6)` (`0x004BF560`) <- `"baltazar\\data\\car_sel.pic"`, size 0x49B6, offset 0x34E
   - `g_menuFlagsPic = Crt_New(0x978C)` (`0x004BE8A8`) <- `"baltazar\\data\\flaggor.pic"`, size 0x978C, offset 0x34E
5. Invokes `Gfx_SurfaceRestoreDispatch()` (`0x00456C50`) and `Menu_InitConfiguration()` (`0x00404A60`).
6. Clears intermediate menu UI states:
   - `g_menuIntroTimerLow = 0`, `g_menuCdpFrameTimerLow = 0`, `g_menuIntroTimerHigh = 0`, `g_menuCdpFrameTimerHigh = 0`
   - `g_menuCreditsTimerLow = 0`, `g_menuCreditsTimerHigh = 0`, `g_menuCdpClipIndex = 0`, `g_menuCdPollTimer = 0`
   - `g_menuAppliedCdTrackMode = -99`, `g_menuAppliedCdMusicLevel = -99`
   - `g_menuIntroVoiceHandleA = 0`, `g_menuIntroVoiceHandleB = 0`, `g_menuKeyConflictTimer = 0`, `g_menuCarBannerSpriteHandle = 0`
   - `g_menuCarBannerDirty = 0`, `g_menuTrackPreviewSpriteHandle = 0`, `g_menuTrackPreviewDirty = 0`, `g_menuTrackPreviewAnimTimer = 0`
7. Registers UI sprite descriptors via `Gfx_HandleOpDispatch(&g_menuSpriteDesc, 0)` (`0x00456D40`):
   - Sprite 1 (Ign Logo): 173x57, stride 173, pixels `g_menuLogoPic` -> `g_menuSpriteHandleLogo` (`0x004BF558`), `g_menuPendingSceneInit = 1`.
   - Sprite 2: 253x58, stride 256, pixels `g_pSysGfxPic + 0xFB4E`, field_18=0x7E80, field_1c=0x1D00 -> `g_menuSpriteHandleSecondary` (`0x004BE824`).
   - Sprite 3: 126x106, stride 256, pixels `g_pSysGfxPic + 0x1354E`, field_18=0x3F00, field_1c=0x3500 -> `g_menuSpriteHandleTertiary` (`0x004BE844`).
   - Sprites 4..15 (3x4 grid of icons): 51x44, stride 256, field_18=0x1900, field_1c=0x1600, pixels `g_pSysGfxPic + 0x34E + row*0x2C00 + col*0x33` -> stored in `g_menuSpriteArray[0..11]` (`0x004BE7D0`).
   - Sprite 16 (Car Selection): 255x74, stride 255, pixels `g_menuCarSelPic` -> `g_menuSpriteHandlePrimary` (`0x004BE800`).
8. Initializes trailing menu states:
   - `g_menuLanguageFlagHandle0 = 0`, `g_menuLanguageFlagsDirty = 0`, `g_menuCarSelectAnimTimer = 0`, `g_menuLanguageFlagHandle1 = 0`
   - `g_menuCarSlideDirection = 0`, `g_menuPageRedrawRequired = 1`, `g_menuLanguageFlagHandle2 = 0`, `g_menuJoystickPrevAxisX = 0`
   - `g_menuLanguageFlagHandle3 = 0`, `g_menuJoystick2PrevAxisX = 0`, `g_menuLanguageFlagHandle4 = 0`, `g_menuJoystickPrevAxisY = 0`
   - `g_menuJoystick2PrevAxisY = 0`, `g_menuSinglePlayerPageTimer = -1`, `g_menuTwoPlayerPageTimer = -1`
   - `g_menuJoystickPrevButtonA = 0`, `g_menuJoystick2PrevButtonA = 0`, `g_menuJoystickPrevButtonB = 0`, `g_menuJoystick2PrevButtonB = 0`
9. Calls `Menu_GetDeltaTime()` (`0x00403DF0`) to update last timestamp, pops ST0 with `fstp st(0)`.
10. Returns 1 (`mov eax, 1`).

## Global Variable Mappings

The four adjacent word pairs at 0x004BE560, 0x004BE598, 0x004BE5A8 and
0x004BE850 now share eight-byte backing as documented in
[menu timer storage](windows_menu_timer_storage.md). Their low/high identities
below denote volatile unsigned DWORD members.
- `0x004BE828`: `g_menuExitRequested` (`volatile int32_t`)
- `0x004BE72C`: `g_menuPresentedFrameCount` (`volatile int32_t`)
- `0x004BE5A8`: `g_menuWaveTimerLow` (volatile DWORD member)
- `0x004BE5AC`: `g_menuWaveTimerHigh` (volatile DWORD member)
- `0x004BE8C0`: `g_menuTransitionTimerA` (`double`)
- `0x004BE8A0`: `g_menuTransitionTimerB` (`double`)
- `0x004BE634`: `g_menuPendingMultiplayerSelection` (`volatile int32_t`)
- `0x004BE5A0`: `g_menuTickResult` (`volatile int32_t`)
- `0x004BEB38`: `g_menuPaletteData` (`uint8_t * volatile`)
- `0x004BE580`: `g_menuPaletteBufferPrimary` (`uint8_t * volatile`)
- `0x004BE720`: `g_menuPaletteBufferSecondary` (`uint8_t * volatile`)
- `0x004BE81C`: `g_menuBackdropPixelBuffer` (`uint8_t * volatile`)
- `0x004BE8B8`: `g_menuPageBackgroundBuffer` (`uint8_t * volatile`)
- `0x004BE614`: `g_menuPalette` (`uint8_t * volatile`)
- `0x004BE84C`: `g_menuCarsPic` (`uint8_t * volatile`)
- `0x004BE820`: `g_menuTrackSprPic` (`uint8_t * volatile`)
- `0x004BEB48`: `g_menuLogoPic` (`uint8_t * volatile`)
- `0x004BF560`: `g_menuCarSelPic` (`uint8_t * volatile`)
- `0x004BE8A8`: `g_menuFlagsPic` (`uint8_t * volatile`)
- `0x004BE850`: `g_menuIntroTimerLow` (volatile DWORD member)
- `0x004BE560`: `g_menuCdpFrameTimerLow` (volatile DWORD member)
- `0x004BE854`: `g_menuIntroTimerHigh` (volatile DWORD member)
- `0x004BE564`: `g_menuCdpFrameTimerHigh` (volatile DWORD member)
- `0x004BE598`: `g_menuCreditsTimerLow` (volatile DWORD member)
- `0x004BE59C`: `g_menuCreditsTimerHigh` (volatile DWORD member)
- `0x004BE56C`: `g_menuCdpClipIndex` (`volatile int32_t`)
- `0x004BE608`: `g_menuCdPollTimer` (`volatile int32_t`)
- `0x004BE62C`: `g_menuAppliedCdTrackMode` (`volatile int32_t`)
- `0x004BE8BC`: `g_menuAppliedCdMusicLevel` (`volatile int32_t`)
- `0x004BE8B0`: `g_menuIntroVoiceHandleA` (`volatile int32_t`)
- `0x004BE8B4`: `g_menuIntroVoiceHandleB` (`volatile int32_t`)
- `0x004BF564`: `g_menuKeyConflictTimer` (`volatile int32_t`)
- `0x004BE848`: `g_menuCarBannerSpriteHandle` (`volatile int32_t`)
- `0x004BF554`: `g_menuCarBannerDirty` (`volatile int32_t`)
- `0x004BF55C`: `g_menuTrackPreviewSpriteHandle` (`volatile int32_t`)
- `0x004BE728`: `g_menuTrackPreviewDirty` (`volatile int32_t`)
- `0x004BE724`: `g_menuTrackPreviewAnimTimer` (`volatile int32_t`)
- `0x004BE738`: `g_menuSpriteDesc` (`volatile SpriteDesc`)
- `0x004BF550`: `g_menuPendingSceneInit` (`volatile int32_t`)
- `0x004BF558`: `g_menuSpriteHandleLogo` (`volatile int32_t`)
- `0x004BE824`: `g_menuSpriteHandleSecondary` (`volatile int32_t`)
- `0x004BE844`: `g_menuSpriteHandleTertiary` (`volatile int32_t`)
- `0x004BE7D0`: `g_menuSpriteArray` (`volatile int32_t[12]`)
- `0x004BE800`: `g_menuSpriteHandlePrimary` (`volatile int32_t`)
- `0x004BE618`: `g_menuLanguageFlagHandle0` (`volatile int32_t`)
- `0x004BE6D8`: `g_menuLanguageFlagsDirty` (`volatile int32_t`)
- `0x004BE87C`: `g_menuCarSelectAnimTimer` (`volatile int32_t`)
- `0x004BE61C`: `g_menuLanguageFlagHandle1` (`volatile int32_t`)
- `0x004BE5FC`: `g_menuCarSlideDirection` (`volatile int32_t`)
- `0x004BE58C`: `g_menuPageRedrawRequired` (`volatile int32_t`)
- `0x004BE620`: `g_menuLanguageFlagHandle2` (`volatile int32_t`)
- `0x004BE5E0`: `g_menuJoystickPrevAxisX` (`volatile int32_t`)
- `0x004BE624`: `g_menuLanguageFlagHandle3` (`volatile int32_t`)
- `0x004BE5E4`: `g_menuJoystick2PrevAxisX` (`volatile int32_t`)
- `0x004BE628`: `g_menuLanguageFlagHandle4` (`volatile int32_t`)
- `0x004BE5E8`: `g_menuJoystickPrevAxisY` (`volatile int32_t`)
- `0x004BE5EC`: `g_menuJoystick2PrevAxisY` (`volatile int32_t`)
- `0x004BE594`: `g_menuSinglePlayerPageTimer` (`volatile int32_t`)
- `0x004BE588`: `g_menuTwoPlayerPageTimer` (`volatile int32_t`)
- `0x004BE830`: `g_menuJoystickPrevButtonA` (`volatile int32_t`)
- `0x004BE834`: `g_menuJoystick2PrevButtonA` (`volatile int32_t`)
- `0x004BE838`: `g_menuJoystickPrevButtonB` (`volatile int32_t`)
- `0x004BE83C`: `g_menuJoystick2PrevButtonB` (`volatile int32_t`)
- `0x0054F998`: `g_pSysGfxPic` (`uint8_t *`)

## Byte-matching reconstruction

Ghidra authenticated the complete 241-instruction body and identified the
call at VA `0x402bd4` in `Menu_InitMenuData`. All eleven heap calls target
`Crt_New` at VA `0x4694b0`. Each palette loop reloads its volatile
pointer per byte. The twelve vehicle sprite handles are stored consecutively
while the column offset advances by 51 bytes and the row offset by
`0x2c00`. The last timer call discards its return through the original
x87 pop.

The complete-owner VC++ 4.2 C trials used the original allocator (1,178
bytes), explicit DWORD store order (1,178 bytes), and pointer and offset
cursors (1,198 bytes). The C output differed in the scheduling of stores,
call arguments and the cursor updates. The symbolic assembler preserves
these sequences and uses existing typed data definitions. PE HIGHLOW
sites identify the six filename fields, eight-byte timer halves and six
sprite fields through their backing symbols. The FPO row derives from the
original twelve-byte prologue, four saved registers and use of EBP.

The complete owner renumbers eight private floating-point constants. Their
relocation consumers and compiled initializers identify the following
addresses. The page-frame `0.01` binding still belongs to a differing
function.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28451` | `0x479110` |
| `$T28453` | `0x479128` |
| `$T28452` | `0x479140` |
| `$T28634` | `0x479278` |
| `$T28635` | `0x479280` |
| `$T28584` | `0x4793a8` |
| `$T28585` | `0x4793c0` |
| `$T28499` | `0x479200` |
