# Windows Platform: Game_InitResources (0x00417EA0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00417EA0`
- **Relative Virtual Address (RVA)**: `0x17EA0`
- **Byte Size**: `655` bytes
- **FPO Record**: `(655, 8, 0, 5149)` -> 655 bytes, 8 dwords locals (`sub esp, 0x20`), 0 params, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), 29 bytes prologue, EBP used as a general register
- **SHA-256 Digest**: `6c13b716b211dc0cbbccf308ac2028daf82012e7edd6b47223654eab7cb04b52`
- **Fidelity**: `EXACT`

## Call Graph & Architecture Context

`Game_InitResources` is the primary Windows game startup and resource allocation routine. It is called by `Game_InitGame` (`0x00417270`) during startup.

It performs the following sequence:
1. Uses a 64 KiB-aligned span within the 128 KiB color lookup backing `g_gameColorLookupBuffer` (`0x00619330`) to a 64KB boundary and initializes a 256x256 lookup/blend matrix where row `r` has bytes equal to `r`.
2. Creates the main memory pool via `Mem_CreatePool(0)` (`0x0045AD80`) and stores the pool ID in `g_gameMainPoolId` (`0x005530E8`).
3. Rebuilds the native DirectDraw graphics surface to 640x480x8 via `Gfx_Rebuild()` (`0x00456BE0`). If unsuccessful, formats an error in `g_gameErrorMessage` via `sprintf(g_gameErrorMessage, "Cannot set graphics mode.\n")` sets `g_gameGraphicsInitErrorFlag`, and terminates with `exit(0)`.
4. Rebuilds the surface to 320x200x8 via `Gfx_Rebuild()`. If unsuccessful, formats an error in `g_gameErrorMessage` sets `g_gameGraphicsInitErrorFlag`, and terminates with `exit(0)`.
5. Clears the 768-byte palette buffer at `0x00553470` to zero, installs it via `Gfx_SetPaletteNative` (`0x00456C40`), and configures the default dispatch via `Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, 320, 320, 200, 8)` (`0x00456CC0`).
6. Initializes the logging system via `Log_Init()` (`0x0045B550`), sets `g_logEchoToStdout = 0`, `g_logWriteToFile = 1`, and logs the banner `Log_Printf("Ignition version %.2f initiated\n", g_gameVersionNumber)` (`0x0045B5C0`).
7. Loads system graphics and fonts via `Game_InitFonts()` (`0x00418130`).
8. Initializes 4 system graphics sprite handles (`g_gameSysGfxHandles[0..3]`) and the mouse cursor sprite handle (`g_gameMouseCursorHandle`) using `Gfx_HandleOpDispatch(&desc, 0)` (`0x00456D40`).
9. Initializes menu background nodes via `Menu_InitBackground()` (`0x00401000`).
10. Initializes the view gradient table via `Game_InitViewGradientTable()` (`0x004200E0`).
11. Applies the user display resolution mode via `Game_SetDisplayResolution()` (`0x00418500`).
12. Clears 10 dwords (40 bytes) at `0x0054F920` to 0.
13. Calls [`Joystick_InitDevices()`](windows_joystick.md) (`0x004596A0`), then `Audio_OpenCD()` (`0x00458040`) and `Audio_SetCDAudioEnabled(0xFF)` (`0x00457CF0`).
14. Installs the system palette via `Gfx_SetPaletteNative(g_pSysCol + 8)` (`0x00456C40`).
15. Returns `1` (`SUCCESS`).

### Global State Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x00619330` | `uint8_t[131072]` | `g_gameColorLookupBuffer` | Unaligned 128KB buffer for 64KB-aligned color table |
| `0x00525E64` | `uint8_t *` | `g_pGameColorLookup` | 64KB-aligned 256x256 color lookup table pointer |
| `0x0063F2D8` | `uint32_t` | `g_spriteRenderLookup` | Sprite renderer lookup word |
| `0x005530E8` | `int32_t` | `g_gameMainPoolId` | Main game allocation memory pool ID |
| `0x004BA6E0` | `int32_t` | `g_nativeSurfaceWidth` | Surface display width |
| `0x004BA6E4` | `int32_t` | `g_nativeSurfaceHeight` | Surface display height |
| `0x004BA6E8` | `int32_t` | `g_nativeSurfaceBitDepth` | Surface color bit depth |
| `0x004BA6EC` | `int32_t` | `g_nativeBackbufferCount` | Backbuffer count |
| `0x0054F970` | `int32_t` | `g_gameGraphicsInitErrorFlag` | Error flag set on graphics rebuild failure |
| `0x006035F0` | `char[256]` | `g_gameErrorMessage` | Global error message buffer |
| `0x00553470` | `uint8_t[768]` | `g_gamePaletteBuffer553470` | 768-byte palette RGB buffer |
| `0x00553000` | `int32_t` | `g_gameWidth553000` | Width setting (320) |
| `0x00563C10` | `int32_t` | `g_gameHeight563C10` | Height setting (200) |
| `0x00563DB0` | `uint8_t[64000]` | `g_gameSurfaceBuffer563DB0` | Primary software render target buffer |
| `0x00497BB8` | `int32_t[4]` | `g_sysGfxSpriteTableData` | System UI sprite coordinates and metrics table |
| `0x00563C58` | `const int32_t *` | `g_pSysGfxSpriteTable` | Pointer to system sprite definition table (`0x00497BB8`) |
| `0x00494978` | `double` | `g_gameVersionNumber` | Writable game version initialized to 6.53 |
| `0x004BAC89` | `uint8_t` | `g_logEchoToStdout` | Diagnostic log stdout echo toggle |
| `0x004BAC8A` | `uint8_t` | `g_logWriteToFile` | Diagnostic log file write toggle |
| `0x0054F998` | `uint8_t *` | `g_pSysGfxPic` | System sprite sheet pixel buffer |
| `0x0054F960` | `int32_t[4]` | `g_gameSysGfxHandles` | Array of 4 system UI sprite handles |
| `0x00552D84` | `int32_t` | `g_gameMouseCursorHandle` | Mouse cursor sprite handle |
| `0x0054F920` | `uint32_t[10]` | `g_gameStateArray54F920` | 10 zeroed state dwords |
| `0x00563BFC` | `uint8_t *` | `g_pSysCol` | System color buffer (`+ 8` is 768-byte RGB palette) |

## Color lookup backing storage

The PE contains one HIGHLOW operand into the half-open range
[0x00619330, 0x00639330). The instruction at VA 0x00417EA3 loads
0x00619330, then adds 0x10000 and clears the low 16 bits. The interval is
entirely in the loader-zero tail of writable data. The independently
identified scenery particle scratch starts at its upper bound.

The resulting original table begins at 0x00620000. The nested loops write
256 copies of the row index in each of 256 rows. The initializer publishes
the same aligned address in the lookup and sprite renderer pointer cells
before calling Mem_CreatePool. The platform array declaration now binds to
the shared zero region at its original relative offset. The formula advances
to the next 64 KiB boundary even if the input is already aligned.

## System sprite descriptor and HUD position records

The immediate at RVA 0x17FF6 publishes VA 0x00497BB8. Sprite creation
reads the source x and y, width and height at displacements 0, 4, 8 and
12. The four corner sprites use these same dimensions and advance through
the image by one sprite height. Menu and race drawing read the width and
height through the published pointer.

Race_SelectHudLayout at RVA 0x1F3A0 references three eight-word position
records at VAs 0x00497BC8, 0x00497BE8 and 0x00497C08. The four objects
occupy 112 consecutive bytes in writable data. Each has one original
HIGHLOW reference. The old sixteen-word descriptor repeated the compact
record and the first half of the standard record. The race data owner
now defines the four sprite words immediately before the three position
records. Both modules retain their existing pointer consumers.

## Startup logging and frame accounting

The initializer loads the high and low words of the version at RVAs
0x18003 and 0x18009 and passes them to Log_Printf. The banner operand
at 0x18018 points to VA 0x00498820. Both failed-display paths pass the
same format at 0x00498844 to sprintf. The three native references and
both complete source literal contents identify these two strings.

The version is writable binary64 data at VA 0x00494978. The allocation
counter updated by the race mesh loader follows eight bytes later.
Three frame-rate words and the race pause flag follow at offsets 12,
16, 20 and 24. The original file supplies the 6.53 bit pattern and five
zero words. The platform owner now emits this complete 28-byte group.
The allocation and pause variables retain their existing race declarations.

## Live sprite descriptor reads

Game_InitGame calls this platform initializer at VA 0x0041729A. For
each of the four handles, the loop at VA 0x00418035 takes two snapshots
of the sprite table pointer at VA 0x00563C58. The first supplies width
at offset 8 and height at offset 12. The code reads that same height
cell again for the indexed row calculation before fetching the second
table pointer. It reads Y then X from the second table, then loads the
picture pointer at VA 0x0054F998. Pixel addressing uses 32-bit
arithmetic with a 256-byte stride and a 0x34E header offset.

The lookup fill advances the row byte and the 256-byte displacement
independently. The cursor setup clears both trailing descriptor fields
before assigning its geometry. The rebuilt initializer still differs
in register allocation and instruction scheduling.

The later [C lifetime refinement](windows_resource_init_lifetimes.md) keeps the
repeated height across the second table-pointer snapshot and X across the
picture-pointer snapshot. The complete production owner emits the original
655-byte extent and native frame naturally, reducing differing bytes from545
to89 with the strict comparator. The function remains different; no source-form
or function-match gain is claimed.

## Reviewed C behavior

The color lookup loop rereads its destination pointer for each byte and publishes the current pointer to the sprite renderer before creating the memory pool. Startup tries 640×480×8 and then 320×200×8, both with one backbuffer. A zero result from either rebuild formats the graphics error, sets the flag and exits with status zero. The initializer publishes the pool ID and sprite handles even when the calls return the tested failure sentinels.

Each corner sprite uses its first table snapshot for width and height. The original rereads height through that snapshot before it fetches the second pointer, which supplies Y and X. When the test changes the pointer at the second height read, the original and qualified C use the new position with the old dimensions. With an inaccessible new position table, both fault on its Y word before calling the first sprite allocator. The previous C called the allocator using the stale position. The cursor uses its own picture snapshot at offset `0xC1E7`.

The [differential contract](../../tests/startup_resources/init_resources_contract.py) compares 22 executions of the authentic `Game_InitGame` caller, covering both incoming direction flag states, ordered global accesses, callback arguments, fault prefixes and ABI state on return. It models the callees and compares the six initialized descriptor fields. The [native fixture](../../tests/startup_resources/init_resources_caller.c) follows the linked caller through a real pool allocation and CRT exit with a controlled failure on the second graphics rebuild. Changing the first width from 640 to 639 fails both checks. Live asset loading, joystick and CD behavior, and real driver faults are outside this contract. [Reviewed verdict and evidence digests](../../tracking/behavior/0x17ea0.json)
