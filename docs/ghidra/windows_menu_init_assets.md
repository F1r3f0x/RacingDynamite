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
   - `g_menuStateSlot39 = 0` (`0x004BE828`)
   - `g_menuStateSlot38 = 0` (`0x004BE72C`)
   - `g_menuStateSlot13 = 0` (`0x004BE5A8`)
   - `g_menuStateSlot14 = 0` (`0x004BE5AC`)
   - `g_menuTransitionTimerA = 0.0` (`0x004BE8C0`, 8 bytes)
   - `g_menuTransitionTimerB = 0.0` (`0x004BE8A0`, 8 bytes)
   - `g_menuStateSlot30 = 0` (`0x004BE634`)
   - `g_menuStateSlot12 = 1` (`0x004BE5A0`)
2. Allocates scratch palette and texture buffers:
   - `g_menuPaletteData = Crt_New(0x300)` (`0x004BEB38`), zeroed with 0x00
   - `g_menuPaletteBufferPrimary = Crt_New(0x300)` (`0x004BE580`), filled with 0xFF
   - `g_menuPaletteBufferSecondary = Crt_New(0x300)` (`0x004BE720`)
   - `g_menuBackdropPixelBuffer = Crt_New(0xFB41)` (`0x004BE81C`, 64,321 bytes)
   - `g_menuStateSlot51 = Crt_New(0xFB41)` (`0x004BE8B8`, 64,321 bytes)
3. Allocates `g_menuPalette = Crt_New(0x300)` (`0x004BE614`) and reads `"baltazar\\data\\menu.col"` (size 0x300, offset 8).
4. Allocates menu asset picture buffers and loads files via `File_ReadAt`:
   - `g_menuCarsPic = Crt_New(0x1E786)` (`0x004BE84C`) <- `"baltazar\\data\\bilar.pic"`, size 0x1E786, offset 0x34E
   - `g_menuTrackSprPic = Crt_New(0x1374F)` (`0x004BE820`) <- `"baltazar\\data\\trk_spr.pic"`, size 0x1374F, offset 0x34E
   - `g_menuLogoPic = Crt_New(0x2685)` (`0x004BEB48`) <- `"baltazar\\data\\ign_logo.pic"`, size 0x2685, offset 0x34E
   - `g_menuCarSelPic = Crt_New(0x49B6)` (`0x004BF560`) <- `"baltazar\\data\\car_sel.pic"`, size 0x49B6, offset 0x34E
   - `g_menuFlagsPic = Crt_New(0x978C)` (`0x004BE8A8`) <- `"baltazar\\data\\flaggor.pic"`, size 0x978C, offset 0x34E
5. Invokes `Gfx_SurfaceRestoreDispatch()` (`0x00456C50`) and `Menu_InitConfiguration()` (`0x00404A60`).
6. Clears intermediate menu UI states:
   - `g_menuStateSlot45 = 0`, `g_menuStateSlot02 = 0`, `g_menuStateSlot46 = 0`, `g_menuStateSlot03 = 0`
   - `g_menuStateSlot10 = 0`, `g_menuStateSlot11 = 0`, `g_menuStateSlot04 = 0`, `g_menuStateSlot23 = 0`
   - `g_menuStateSlot29 = -99`, `g_menuStateSlot52 = -99`
   - `g_menuStateSlot49 = 0`, `g_menuStateSlot50 = 0`, `g_menuStateSlot56 = 0`, `g_menuStateSlot44 = 0`
   - `g_menuStateSlot54 = 0`, `g_menuStateSlot55 = 0`, `g_menuStateSlot37 = 0`, `g_menuStateSlot36 = 0`
7. Registers UI sprite descriptors via `Gfx_HandleOpDispatch(&g_menuSpriteDesc, 0)` (`0x00456D40`):
   - Sprite 1 (Ign Logo): 173x57, stride 173, pixels `g_menuLogoPic` -> `g_menuSpriteHandleLogo` (`0x004BF558`), `g_menuStateSlot53 = 1`.
   - Sprite 2: 253x58, stride 256, pixels `g_pSysGfxPic + 0xFB4E`, field_18=0x7E80, field_1c=0x1D00 -> `g_menuSpriteHandleSecondary` (`0x004BE824`).
   - Sprite 3: 126x106, stride 256, pixels `g_pSysGfxPic + 0x1354E`, field_18=0x3F00, field_1c=0x3500 -> `g_menuSpriteHandleTertiary` (`0x004BE844`).
   - Sprites 4..15 (3x4 grid of icons): 51x44, stride 256, field_18=0x1900, field_1c=0x1600, pixels `g_pSysGfxPic + 0x34E + row*0x2C00 + col*0x33` -> stored in `g_menuSpriteArray[0..11]` (`0x004BE7D0`).
   - Sprite 16 (Car Selection): 255x74, stride 255, pixels `g_menuCarSelPic` -> `g_menuSpriteHandlePrimary` (`0x004BE800`).
8. Initializes trailing menu states:
   - `g_menuStateSlot24 = 0`, `g_menuStateSlot32 = 0`, `g_menuStateSlot47 = 0`, `g_menuStateSlot25 = 0`
   - `g_menuStateSlot21 = 0`, `g_menuStateSlot08 = 1`, `g_menuStateSlot26 = 0`, `g_menuStateSlot15 = 0`
   - `g_menuStateSlot27 = 0`, `g_menuStateSlot16 = 0`, `g_menuStateSlot28 = 0`, `g_menuStateSlot17 = 0`
   - `g_menuStateSlot18 = 0`, `g_menuStateSlot09 = -1`, `g_menuStateSlot07 = -1`
   - `g_menuStateSlot40 = 0`, `g_menuStateSlot41 = 0`, `g_menuStateSlot42 = 0`, `g_menuStateSlot43 = 0`
9. Calls `Menu_GetDeltaTime()` (`0x00403DF0`) to update last timestamp, pops ST0 with `fstp st(0)`.
10. Returns 1 (`mov eax, 1`).

## Global Variable Mappings

The four adjacent word pairs at 0x004BE560, 0x004BE598, 0x004BE5A8 and
0x004BE850 now share eight-byte backing as documented in
[menu timer storage](windows_menu_timer_storage.md). Their low/high identities
below denote volatile unsigned DWORD members.
- `0x004BE828`: `g_menuStateSlot39` (`volatile int32_t`)
- `0x004BE72C`: `g_menuStateSlot38` (`volatile int32_t`)
- `0x004BE5A8`: `g_menuStateSlot13` (volatile DWORD member)
- `0x004BE5AC`: `g_menuStateSlot14` (volatile DWORD member)
- `0x004BE8C0`: `g_menuTransitionTimerA` (`double`)
- `0x004BE8A0`: `g_menuTransitionTimerB` (`double`)
- `0x004BE634`: `g_menuStateSlot30` (`volatile int32_t`)
- `0x004BE5A0`: `g_menuStateSlot12` (`volatile int32_t`)
- `0x004BEB38`: `g_menuPaletteData` (`uint8_t * volatile`)
- `0x004BE580`: `g_menuPaletteBufferPrimary` (`uint8_t * volatile`)
- `0x004BE720`: `g_menuPaletteBufferSecondary` (`uint8_t * volatile`)
- `0x004BE81C`: `g_menuBackdropPixelBuffer` (`uint8_t * volatile`)
- `0x004BE8B8`: `g_menuStateSlot51` (`uint8_t * volatile`)
- `0x004BE614`: `g_menuPalette` (`uint8_t * volatile`)
- `0x004BE84C`: `g_menuCarsPic` (`uint8_t * volatile`)
- `0x004BE820`: `g_menuTrackSprPic` (`uint8_t * volatile`)
- `0x004BEB48`: `g_menuLogoPic` (`uint8_t * volatile`)
- `0x004BF560`: `g_menuCarSelPic` (`uint8_t * volatile`)
- `0x004BE8A8`: `g_menuFlagsPic` (`uint8_t * volatile`)
- `0x004BE850`: `g_menuStateSlot45` (volatile DWORD member)
- `0x004BE560`: `g_menuStateSlot02` (volatile DWORD member)
- `0x004BE854`: `g_menuStateSlot46` (volatile DWORD member)
- `0x004BE564`: `g_menuStateSlot03` (volatile DWORD member)
- `0x004BE598`: `g_menuStateSlot10` (volatile DWORD member)
- `0x004BE59C`: `g_menuStateSlot11` (volatile DWORD member)
- `0x004BE56C`: `g_menuStateSlot04` (`volatile int32_t`)
- `0x004BE608`: `g_menuStateSlot23` (`volatile int32_t`)
- `0x004BE62C`: `g_menuStateSlot29` (`volatile int32_t`)
- `0x004BE8BC`: `g_menuStateSlot52` (`volatile int32_t`)
- `0x004BE8B0`: `g_menuStateSlot49` (`volatile int32_t`)
- `0x004BE8B4`: `g_menuStateSlot50` (`volatile int32_t`)
- `0x004BF564`: `g_menuStateSlot56` (`volatile int32_t`)
- `0x004BE848`: `g_menuStateSlot44` (`volatile int32_t`)
- `0x004BF554`: `g_menuStateSlot54` (`volatile int32_t`)
- `0x004BF55C`: `g_menuStateSlot55` (`volatile int32_t`)
- `0x004BE728`: `g_menuStateSlot37` (`volatile int32_t`)
- `0x004BE724`: `g_menuStateSlot36` (`volatile int32_t`)
- `0x004BE738`: `g_menuSpriteDesc` (`volatile SpriteDesc`)
- `0x004BF550`: `g_menuStateSlot53` (`volatile int32_t`)
- `0x004BF558`: `g_menuSpriteHandleLogo` (`volatile int32_t`)
- `0x004BE824`: `g_menuSpriteHandleSecondary` (`volatile int32_t`)
- `0x004BE844`: `g_menuSpriteHandleTertiary` (`volatile int32_t`)
- `0x004BE7D0`: `g_menuSpriteArray` (`volatile int32_t[12]`)
- `0x004BE800`: `g_menuSpriteHandlePrimary` (`volatile int32_t`)
- `0x004BE618`: `g_menuStateSlot24` (`volatile int32_t`)
- `0x004BE6D8`: `g_menuStateSlot32` (`volatile int32_t`)
- `0x004BE87C`: `g_menuStateSlot47` (`volatile int32_t`)
- `0x004BE61C`: `g_menuStateSlot25` (`volatile int32_t`)
- `0x004BE5FC`: `g_menuStateSlot21` (`volatile int32_t`)
- `0x004BE58C`: `g_menuStateSlot08` (`volatile int32_t`)
- `0x004BE620`: `g_menuStateSlot26` (`volatile int32_t`)
- `0x004BE5E0`: `g_menuStateSlot15` (`volatile int32_t`)
- `0x004BE624`: `g_menuStateSlot27` (`volatile int32_t`)
- `0x004BE5E4`: `g_menuStateSlot16` (`volatile int32_t`)
- `0x004BE628`: `g_menuStateSlot28` (`volatile int32_t`)
- `0x004BE5E8`: `g_menuStateSlot17` (`volatile int32_t`)
- `0x004BE5EC`: `g_menuStateSlot18` (`volatile int32_t`)
- `0x004BE594`: `g_menuStateSlot09` (`volatile int32_t`)
- `0x004BE588`: `g_menuStateSlot07` (`volatile int32_t`)
- `0x004BE830`: `g_menuStateSlot40` (`volatile int32_t`)
- `0x004BE834`: `g_menuStateSlot41` (`volatile int32_t`)
- `0x004BE838`: `g_menuStateSlot42` (`volatile int32_t`)
- `0x004BE83C`: `g_menuStateSlot43` (`volatile int32_t`)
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
