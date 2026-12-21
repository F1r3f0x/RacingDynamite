# Windows Menu Cheat Code Handler, Lap Time Formatter, Script Player Frame Renderer, and Vehicle Preview Tick Updater

## Overview

This document records the reverse engineering and verified C89 reconstruction of four routines in the `IGN_WIN.EXE` menu and vehicle preview subsystem:

1. `Menu_UpdateCheatCodes` (`0x00409EF0`, RVA `0x09EF0`, 185 bytes)
2. `Menu_FormatLapTime` (`0x0040C520`, RVA `0x0C520`, 114 bytes)
3. `Menu_RenderScriptPlayerFrame` (`0x0040C740`, RVA `0x0C740`, 207 bytes)
4. `Menu_UpdateVehiclePreview` (`0x004109D0`, RVA `0x109D0`, 287 bytes)

---

## 1. `Menu_UpdateCheatCodes` (`0x00409EF0`, RVA `0x09EF0`)

### Binary Provenance & Signature
- **VA**: `0x00409EF0` (RVA `0x09EF0`)
- **Size**: `185` bytes (`0x00409EF0..0x00409FA9`)
- **FPO**: `(185, 0, 0, 257)`
- **Instruction SHA-256**: `e43e782b9ac45e967bca25cef05bca1412fa1c47206e9370f299afc27a02ca88`
- **Calling Convention**: `__cdecl` (`void Menu_UpdateCheatCodes(void)`)

### Behavior & Data Layout
- Iterates across the 7 cheat string pointers stored at `g_menuCheatStrings` (`0x0047DF88`):
  - `[0]`: `"BANARNE"`
  - `[1]`: `"SURMULE"`
  - `[2]`: `"SLASKTRATT"`
  - `[3]`: `"FILMJOLK"`
  - `[4]`: `"SKUNK"`
  - `[5]`: `"SVINPOLE"`
  - `[6]`: `"STRINGS"`
- For each index `i` in `0..6`:
  - Calls `Input_MatchCheatCode(g_menuCheatStrings[i])`.
  - When `Input_MatchCheatCode` returns non-zero:
    - Toggles `g_gameStateArray[i] ^= 1u` (`0x0054F920 + i * 4`).
    - Plays confirmation sound `Menu_PlaySound(0, 0, 0xFDE8, 0x55F0)`.
- After polling all 7 strings:
  - If `g_gameStateArray[1] != 0` (`"SURMULE"`): sets `g_menuItemPointers[15]->sub_data[2] = 3`, `g_menuPageRedrawRequired = 1`, and `g_menuTrackPreviewDirty = 1`.
  - If `g_gameStateArray[2] != 0` (`"SLASKTRATT"`): populates `g_carIndexMap[0..10] = 0..10`, sets `g_menuAvailableCarCount = 11` (`0x004BE858`), `g_menuItemPointers[4]->sub_data[2] = 10`, `g_menuItemPointers[5]->sub_data[2] = g_menuAvailableCarCount - 1`, and `g_menuPageRedrawRequired = 1`.

### Cheat Codes, Effects, and Origins

Codes are typed on the menu/title screen (case-insensitive; `Input_MatchCheatCode` uppercases the input buffer). Entering a code plays the confirmation sound and toggles its flag in `g_gameStateArray[0..6]`. Most codes are Swedish words, slang, or pop-culture references from developer Unique Development Studios:

| Index | Code | In-game Effect | Meaning / Origin |
| :--- | :--- | :--- | :--- |
| `[0]` | `BANARNE` | Stretches car height vertically (tall cars) | Play on *banan* (banana), from *Trazan & Banarne*, a classic Swedish children's TV duo |
| `[1]` | `SURMULE` | Unlocks all tracks | From Swedish *surmulen* ("grumpy", "sullen", "sour-faced") |
| `[2]` | `SLASKTRATT` | Unlocks all 11 cars | Swedish literally "slop funnel" / kitchen sink drain or strainer (also slang for a dumping ground) |
| `[3]` | `FILMJOLK` | Constantly flips/glitches the screen | Swedish *filmjölk* (without `ö`), a fermented/cultured milk drink |
| `[4]` | `SKUNK` | Hides car bodies (wheels only) | Same word in Swedish and English (the animal) |
| `[5]` | `SVINPOLE` | Lowers the camera perspective | Playful Swedish compound: *svin* ("pig", also used as an intensifier) + *pole*/*påle* ("pole"/"stake") |
| `[6]` | `STRINGS` | Flattens opponent cars | English word "strings" |

### Reviewed menu polling

The [page-key test](../../tests/menu_cheats/caller.c) puts both SLASKTRATT
and SURMULE in the input queue, in that order. SURMULE wins because it
comes first in the polling table. The [matcher](windows_input_cheat_matcher.md)
clears the queue after the first match. A second entry of the same code
toggles its flag off. This routine leaves the previously applied option
limits in place.

The [comparison](../../tests/menu_cheats/contract.py) checks sound arguments
and toggles in order, including simulated independent matches. It also
checks that the first car item is fetched before the count becomes 11.
The second limit reads back the count after the first limit is stored.
When that first store aliases the count, the second item receives 9.
This alias is a test of ordering and has not been seen in a live menu.

The [review](../../tracking/behavior/0x9ef0.json) exercises the real matcher
through the page handler with the credits timer at its threshold and audio
disabled. It does not verify keyboard timing, sound playback or the later
lifetime of unlocked options across page changes.

---

## 2. `Menu_FormatLapTime` (`0x0040C520`, RVA `0x0C520`)

### Binary Provenance & Signature
- **VA**: `0x0040C520` (RVA `0x0C520`)
- **Size**: `114` bytes (`0x0040C520..0x0040C592`)
- **FPO**: `(114, 1, 2, 527)`
- **Instruction SHA-256**: `09b51ec9aefb46c6d20475cd6144de391bffad931ce91ae04d01481771488edc`
- **Calling Convention**: `__cdecl` (`char *Menu_FormatLapTime(double seconds)`)

### Behavior & Data Layout
- Converts floating-point `seconds` into `MM:SS:HH` in `g_menuFormattedTime` (`0x004BFB30`):
  - `minutes = (int32_t)(seconds * (1.0 / 60.0))`, clamped to at most `99`.
  - `whole_seconds = (int32_t)seconds`.
  - `hundredths = (int32_t)((seconds - (double)whole_seconds) * 100.0)`.
- Formats via `sprintf(g_menuFormattedTime, "%.2d:%.2d:%.2d", minutes, whole_seconds - minutes * 60, hundredths)` (`0x004695C0`) and returns `g_menuFormattedTime`.

---

## 3. `Menu_RenderScriptPlayerFrame` (`0x0040C740`, RVA `0x0C740`)

### Binary Provenance & Signature
- **VA**: `0x0040C740` (RVA `0x0C740`)
- **Size**: `207` bytes (`0x0040C740..0x0040C80F`)
- **FPO**: `(207, 0, 0, 771)`
- **Instruction SHA-256**: `6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a`
- **Calling Convention**: `__cdecl` (`void Menu_RenderScriptPlayerFrame(void)`)

### Behavior & Data Layout
- Polls audio via `Menu_UpdateAudio()`.
- Indexes sequence table `entry = (const int32_t *)g_menuLoadedFileBuffer + g_menuScriptSeqIndex * 3` (`g_menuScriptSeqIndex` at `0x004BE5DC`), computes `frame = entry[0] + g_menuScriptFrameOffset` (`g_menuScriptFrameOffset` at `0x004BE75C`), and increments `g_menuScriptFrameOffset`.
- When `entry[1] == g_menuScriptFrameOffset`, resets `g_menuScriptFrameOffset = 0`, increments `g_menuScriptSeqIndex`, and wraps `g_menuScriptSeqIndex = 0` when `g_menuScriptSeqIndex == g_menuScriptTableByteSize / 12` (`g_menuScriptTableByteSize` at `0x004BE760`).
- Resolves `g_menuRenderPacketWord0 = Menu_BuildScriptFrameCommands(frame)` (`0x00498730`), populates `g_menuRenderPacketWord2..0x0049874C` and `g_menuRenderScale = 0x13F00` (`0x0049CA34`), and dispatches `Menu_ExecuteRasterCommands(&g_menuRenderPacketWord0)`.

---

## 4. `Menu_UpdateVehiclePreview` (`0x004109D0`, RVA `0x109D0`)

### Binary Provenance & Signature
- **VA**: `0x004109D0` (RVA `0x109D0`)
- **Size**: `287` bytes (`0x004109D0..0x00410AEF`)
- **FPO**: `(287, 1, 0, 788)`
- **Instruction SHA-256**: `25e0002c6867cbfe9a11e027cb2d6a8dc0c1117587078042304b8e66ef7467b2`
- **Calling Convention**: `__cdecl` (`int32_t Menu_UpdateVehiclePreview(void)`)

### Behavior & Data Layout
- Copies `g_menuVehicleModelWord = *(const uint32_t *)(g_menuVehicleRootNode + 0x14)`.
- Computes `g_menuVehiclePreviewDeltaTime = Menu_GetVehiclePreviewDeltaTime()` (`0x004C5180`).
- Clears `g_menuVehiclePreviewField = 0` (`0x004C5336`) when `g_menuVehiclePreviewFirstFrame == 0` (`0x004C4E80`).
- Loops `g_menuVehiclePreviewStepIndex` (`0x004C5138`) from `0` while `(int32_t)g_menuVehiclePreviewDeltaTime >= g_menuVehiclePreviewStepIndex`, updating `g_menuVehiclePreviewStepFraction` (`0x004C4E48`) and either decrementing `g_viewDistance` by `25` (clamped at `0`) or calling `Menu_ProcessControls()`.
- If `g_menuVehiclePreviewExitFlag != 0` (`0x004C5134`), clears `g_menuVehiclePreviewExitFlag = 0` and returns `-1`.
- Otherwise calls `Menu_PollAudio()`, invokes the optional callback at `*(void (**)(void))g_menuVehicleRootNode` bracketed by `Menu_SaveVehiclePreviewState()`, clears `g_menuVehiclePreviewFirstFrame = 0`, and returns `1`.

---

## Verification

All four routines compile cleanly in the Windows validation DLL (`build/decomp/windows/mem_validation.dll`) and pass 25 differential emulation trials each in `tools/verify_menu.py` against `IGN_WIN.EXE`.

## Native preview comparison

Identity-first Ghidra and independent PE decoding cover all 74
instructions and the two calls from `Menu_Tick` at VAs `0x40375b` and
`0x4037aa`. The pinned complete menu C build emits 295 bytes. The
symbolic schedule preserves the original x87 fraction and the separate
DWORD stores for a full step. The exit request is cleared between
register restores. The normal path polls audio, saves before an
optional callback, saves again on return, and clears the first-frame
flag during the epilogue. The authentic FPO describes the four-byte
local slot and three saved registers.

The HIGHLOW operands in the stores at VAs `0x410a4b`, `0x410a53` and
`0x410a59` select the same eight-byte typed fraction cell and its high
DWORD. The entire cell at VA `0x4c4e48` lies in writable loader-zero
storage and contains no relocation writes. The source definition uses
the existing shared zero-fill producer, keeping the cell in its original
relationship to nearby preview state. The link checks the one-byte
padding and following widget entry relative to the preview body.
