# Race_DrawPauseMenu (0x004383B0)

Current source snapshots and unfinished compiler matching are documented in
[the matching record](windows_race_pause_snapshots_matching.md).

## Overview

`Race_DrawPauseMenu` (`IGN_WIN.EXE @ 0x004383B0`, RVA `0x383B0`) renders the authentic in-race pause-menu overlay. Ghidra xrefs show two calls from `Game_StateDispatcher` at `0x00417C1B` and `0x00417C6D`; the dispatcher and hotkey state transitions remain separate reconstruction work. The menu presents four primary selectable options:

1. **CONTINUE** (resumes active gameplay)
2. **RESTART** (restarts current race; enabled only under valid multiplayer, championship credit, and vehicle criteria)
3. **QUIT** (returns to main menu)
4. **CD TRACK** (selects CD audio track mode or track number)

The routine configures off-screen rendering dispatch to a temporary scratch surface buffer (`g_pGameSurfaceBuffer563D40 + 0x25800`), clears a 320x100 pixel canvas (32,000 bytes), measures localized string widths across 6 supported languages (`g_pauseMenuStrings[6][7][30]`), adds background layout nodes, renders the option strings in active/unselected typography, formats and draws the CD track indicator ("DEFAULT", "RANDOM", or track number "%d"), renders championship credit token sprites when applicable, and composites the final pause box onto the main game backbuffer via `Race_ShadeBlit` (`0x00446240`).

## Binary Provenance

- **Target Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **Virtual Address**: `0x004383B0`
- **Relative Virtual Address (RVA)**: `0x383B0`
- **Code Size**: 1228 bytes (`0x004383B0` - `0x0043887C`, padded to `0x00438880`)
- **SHA-256 Digest**: `cdd008492d4fd90fb00d1920ded238b59f37e9e07408cdbe5956db87dcbb27e4`
- **FPO Record**: `(1228, 7, 0, 5139)`
  - Byte size: 1228
  - Local DWORDs: 7 (`sub esp, 0x1c` = 28 bytes)
  - Parameters: 0
  - Flags: `5139` (FPO frame, 4 saved registers: `ebx`, `esi`, `edi`, `ebp`)
- **Calling Convention**: `cdecl` (void parameter list)
- **Classification**: `game`
- **Fidelity**: `EXACT`

## Function Signature

```c
void Race_DrawPauseMenu(void);
```

## Global Dependencies

| Variable | Address | Type | Description |
|---|---|---|---|
| `g_pGameSurfaceBuffer563D40` | `0x00563D40` | `uint8_t * volatile` | Scratch/offscreen surface base pointer (`+0x25800` is pause menu surface) |
| `g_pGameColorLookup` | `0x00525E64` | `uint8_t * volatile` | Active color palette / lookup table |
| `g_spriteRenderLookup` | `0x0063F2D8` | `volatile unsigned int` | Active sprite/font render shade table pointer |
| `g_MultiplayerMode` | `0x00552F10` | `volatile int32_t` | Active multiplayer mode (restart allowed for mode 2 or 3) |
| `g_TimeTrialActive` | `0x00563DA0` | `volatile int32_t` | 1 if time trial mode active (restart disabled if 1) |
| `g_IsAttractDemoMode` | `0x005DAFF0` | `volatile int32_t` | 1 if attract demo mode active (restart disabled if 1) |
| `g_ChampionshipCredits` | `0x00552F28` | `volatile int32_t` | Number of remaining championship retries/credits |
| `g_PlayerCarChoice` | `0x005530A8` | `volatile int32_t` | Selected player car index (restart enabled if <= 5) |
| `g_FontId_Medium` | `0x00552FD4` | `int32_t` | Medium font identifier handle (`g_SystemFonts[1]`) |
| `g_SystemFonts` | `0x00552FD0` | `volatile int[8]` | System font handle array ([0]=Large, [1]=Medium, [3]=Small, [4]=Disabled) |
| `g_gameLanguageId` | `0x00639933` | `volatile int32_t` | Active localization language index (0..5) |
| `g_pauseMenuStrings` | `0x00494D58` | `const char[6][7][30]` | Localized pause menu string table (7 entries per language, stride 30) |
| `g_pauseMenuSelection` | `0x00563C04` | `volatile int32_t` | Currently highlighted pause menu option (0..3) |
| `g_AudioCdTrackMode` | `0x00639497` | `volatile int32_t` | CD audio track mode (0 = Default, -1 = Random, other = track number) |
| `g_CurrentCdTrackNumber` | `0x00552E54` | `volatile int32_t` | Numeric index of currently playing CD audio track |
| `g_pCreditIconSprite` | `0x005287E8` | `GfxSpriteHandle * volatile` | Sprite handle for championship credit icons |
| `g_gameMode527F6C` | `0x00527F6C` | `volatile int32_t` | Game mode (0 = Championship, where credit tokens are drawn) |
| `g_fonts` | `0x0063F2E0` | `FontSlot[30]` | Font configuration table (stride 1600 bytes; `+0x04` is alignment) |
| `g_pShadeTable5DFE64` | `0x005DFE64` | `uint8_t * volatile` | Master game shade table |
| `g_gameWidth553000` | `0x00553000` | `int32_t` | Screen width in pixels (e.g. 320, 640) |
| `g_gameHeight563C10` | `0x00563C10` | `int32_t` | Screen height in pixels (e.g. 200, 480) |
| `g_gameSurfaceBuffer563DB0` | `0x00563DB0` | `uint8_t[]` | Main game render backbuffer |

## String Table Structure (`0x00494D58`)

The string table `g_pauseMenuStrings[6][7][30]` comprises 7 items across 6 languages (total stride per language is 210 bytes):

| Index | English (0) | German (1) | Italian (2) | Spanish (3) | Swedish (4) | French (5) |
|---|---|---|---|---|---|---|
| 0 | CONTINUE | WEITER | CONTINUA | CONTINUAR | FORTSbTT | CONTINUER |
| 1 | RESTART | NEUSTART | RIAVVIA | REINICIAR | STARTA OM | REDEMARRER |
| 2 | QUIT | BEENDEN | ESCI | SALIR | AVSLUTA | QUITTER |
| 3 | CD TRACK | CD-TITEL | BRANO CD | PISTA CD | CD-SPaR | PISTE CD  |
| 4 | RETRY | NOCHMAL | RIPROVA | REINTENTAR | NYTT FcRScK | REESSAYER |
| 5 | DEFAULT | NORMAL | PREDEF. | POR DEF. | STANDARD | DEFAUT |
| 6 | RANDOM | ZUFbLLIG | A CASO | ALEATORIO | SLUMP | ALEATOIRE |

*Note*: Characters with accents/umlauts are encoded in Ignition's 7-bit font convention using lowercase letters (`a` = `å`, `b` = `ä`, `c` = `ö`).

## Logic Description

1. **Scratch Surface Configuration**:
   - Computes temporary surface pointer: `temp_surface = g_pGameSurfaceBuffer563D40 + 0x25800`.
   - Directs sprite/graphics dispatch to `temp_surface` with width 320, stride 320, height 480, option 8 via `Gfx_ConfigureDispatch`.
   - Sets `g_spriteRenderLookup = (uint32_t)g_pGameColorLookup`.
   - Clears 32,000 bytes (8,000 DWORDs = 320x100 pixels) of `temp_surface` to 0.

2. **Restart Availability Check**:
   - Checks if multiplayer mode is 2 or 3, time trial is not active (`g_TimeTrialActive != 1`), attract demo is not active (`g_IsAttractDemoMode != 1`), player has remaining championship credits (`g_ChampionshipCredits > 0`), and car choice is valid (`g_PlayerCarChoice <= 5`).
   - If enabled: selected font is `g_SystemFonts[1]` (`g_FontId_Medium`), unselected is `g_SystemFonts[0]` (`g_FontId_Large`).
   - If disabled: both selected and unselected fonts are `g_SystemFonts[4]` (`g_FontId_Disabled`).

3. **Background Node Pass 1 (Menu Item Backdrops)**:
   - Measures string widths for options 0..3 using `Font_GetTextWidth(str, g_FontId_Medium)`.
   - Enqueues layout backdrop nodes: `Menu_AddBackgroundNode(0x39, item_index, width, 0, 0)` for `item_index = 0..3`.
   - Draws menu background backing strip onto `temp_surface` via `Menu_DrawBackground(temp_surface, 320)`.
   - Frees backdrop nodes with `Menu_ClearBackgroundNodes()`.

4. **Background Node Pass 2 (CD Track Value Backdrop)**:
   - Determines CD track display label:
     - If `g_AudioCdTrackMode == 0`: string 5 ("DEFAULT").
     - If `g_AudioCdTrackMode == -1`: string 6 ("RANDOM").
     - Otherwise: `"00"` (two-digit track placeholder).
   - Measures width using `g_SystemFonts[3]` (`g_FontId_Small`).
   - Enqueues CD track backdrop node at `(cd_track_label_w + 87, 3, cd_val_w, 0, 1)` with flags = 1.
   - Draws and clears background nodes.

5. **Text Rendering**:
   - Renders options 0..3 at x = 70 (`0x46`), y = 12, 31, 50, 69:
     - Option 0 (CONTINUE): selected font `g_SystemFonts[1]`, unselected `g_SystemFonts[0]`.
     - Option 1 (RESTART): selected font `g_SystemFonts[restart_sel_font]`, unselected `g_SystemFonts[restart_unsel_font]`.
     - Option 2 (QUIT): selected font `g_SystemFonts[1]`, unselected `g_SystemFonts[0]`.
     - Option 3 (CD TRACK): selected font `g_SystemFonts[1]`, unselected `g_SystemFonts[0]`.
   - Formats CD track value using `sprintf(buf, "%s", ...)` or `sprintf(buf, "%d", g_CurrentCdTrackNumber)`.
   - Sets `g_fonts[g_SystemFonts[3]].alignment = 1` (centered text).
   - Draws centered CD track text at `x = (cd_val_w / 2) + cd_track_label_w + 100`, `y = 69`.
   - Resets `g_fonts[g_SystemFonts[3]].alignment = 0`.

6. **Championship Credits Rendering**:
   - In championship mode (`g_gameMode527F6C == 0`), if `g_ChampionshipCredits > 0`:
     - Re-measures restart option text width `restart_text_w`.
     - Loops for `i = 0 .. g_ChampionshipCredits - 1`:
       - Fixed-point position: `pos.x = ((restart_text_w + 103) << 8) + (i * 0x1A00)`, `pos.y = 0x1B00`.
       - Renders credit icon sprite: `Gfx_DrawDispatch(g_pCreditIconSprite, &pos, NULL)`.

7. **Compositing and Dispatch Restoration**:
   - Blits 320x100 canvas onto `g_gameSurfaceBuffer563DB0` centered at `((width / 2) - 160, (height / 2) - 50)` via `Race_ShadeBlit`.
   - Reconfigures graphics dispatch back to main game buffer: `Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, width, width, height, 8)`.
   - Restores `g_spriteRenderLookup = (uint32_t)g_pShadeTable5DFE64`.

## Validation and limits

- `uv run python tools/verify_race.py`: all 450 trials across the registered
  race routines passed; `Race_DrawPauseMenu` itself passed 30 randomized
  original-versus-C executions, including full backbuffer comparison, helper
  call arguments, localized text/font calls, sprite dispatch, restored state
  and preserved registers.
- `uv run python tools/workflow.py complete --rva 0x383B0 --limitation "This feature has authenticated original-versus-C differential evidence in emulation. No rebuilt-game runtime proof for startup, pause-menu presentation, input, audio or races is claimed; original compiler and linked instruction equality remain unknown."`
  completed. Snapshot: `0e2e2ff3a2d1135ec0976d5f64cb15c8094c0ead17a40fa2b24cfc0ca588321f`.
  The full active inventory had 431 fresh compilation/emulation records and 62
  bounded native component records at export.
- The race verifier uses the authentic `IGN_WIN.EXE` in Unicorn and a focused
  validation DLL. This does not execute the rebuilt game. No native pause-menu
  flow, game startup, menu navigation, whole-frame rendering, audio, or race is
  certified by this feature. Original compiler identity and linked instruction
  equality remain unknown.
- The active validation toolchain is provisional Clang 19.1.1 / LLD 19.1.1 for
  the focused PE32 build; it is not evidence of the original compiler.

## Behavioral C follow-up

The [current pause-menu review](../ports/race-pause-menu.md) records two
observable original sequencing details: the CD value width captures its font
before reading the live language, and the first credit draw precedes the next
live credit-count read. Controlled model effects distinguish each from the
earlier unreviewed C. The full original/C model, scoped icon mutation and both
actual dispatcher CALL spans have separate evidence and explicit boundaries.
The earlier machine-code scheduling discussion remains historical; different
instructions and extents are not behavioral failures. The dispatcher parent,
native exception recovery and complete interactive pause gameplay remain open.
