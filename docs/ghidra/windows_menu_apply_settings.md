# Windows Menu: Menu_ApplySettings (0x00404800)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404800`
- **Relative Virtual Address (RVA)**: `0x4800`
- **Byte Size**: `606` bytes
- **FPO Record**: `(606, 0, 0, 5126)` -> 606 bytes, 0 locals, 0 parameters (`void Menu_ApplySettings(void)`), frame type FPO (4 registers saved: `ebx`, `esi`, `edi`, `ebp`)
- **SHA-256 Digest**: `53e856e93425a41ea3c01340187ad5f2a6817836d33deeade96f157ad5abb63a`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_ApplySettings` commits the user's selected configuration options from the 25 interactive menu items into the game's active race setup and saved settings structures. It executes when transitioning from the menu into race staging. It is a pure leaf routine (0 direct calls) performing structured field extraction, conditional option resolution, car mapping, string copies of default/custom driver names, and array initializations.

### Operation Flow

1. **Option Extraction**:
   Iterates through all 25 menu items in `g_menuItemPointers[0..24]` (`0x004BE768`), extracting the selected option index from `item->selected_index` (offset `+0x14`) into `g_menuSettingChoice[0..24]` (`0x004BFA87`).

2. **Splitscreen Resolution**:
   - If `g_menuSettingChoice[0] == 1`: sets `g_gameSplitscreen = g_menuSettingChoice[2] ^ 1` (`0x004BF584`).
   - Else: sets `g_gameSplitscreen = 0`.

3. **Difficulty Resolution**:
   Maps `g_menuSettingChoice[3]` (`0x004BFA93`) into `g_gameDifficulty` (`0x004BF588`) for values 0..3:
   - 0 -> Beginner / Amateur (0)
   - 1 -> Professional (1)
   - 2 -> Championship (2)
   - 3 -> Custom / Extra (3)

4. **Car Assignment**:
   - `g_playerCarIds[0] = g_carIndexMap[g_playerSelectedCar[0]]` (`0x004BF59C`).
   - If `g_gameSplitscreen == 1`:
     `g_playerCarIds[1] = g_carIndexMap[g_playerSelectedCar[1]]` (`0x004BF5A0`).
   - Else:
     `g_playerCarIds[1] = 1`.
   - For slots 2..7: `g_playerCarIds[i] = i`.

5. **Driver Name Population**:
   - For cars 1..7: copies the 15-byte default driver name from `g_defaultDriverNames[g_playerCarIds[i]]` (`0x0047E560`: `"COO"`, `"BAN"`, `"VAC"`, `"ENF"`, `"RED"`, `"BUS"`, `"MON"`, `"BUG"`) into `g_driverNames[i - 1]` (`0x004BF5FB`).
   - If `g_gameSplitscreen == 1`: overwrites `g_driverNames[0]` with Player 2's custom entered name `g_player2CustomName` (`0x004BF664`).
   - Sets Player 2 active flag `g_player2Active` (`0x004BF5CC`):
     - If `g_gameSplitscreen == 1`: `g_player2Active = g_player2Option` (`0x004BF5E8`).
     - Else: `g_player2Active = 1`.

6. **Race Grid & Parameter Tables**:
   - Sets 6 dwords at `g_playerActive[0..5]` (`0x004BF5D0`) to 1.
   - Sets camera mode flag `g_menuSettingSlot24` (`0x004BF6DF`):
     `g_menuSettingSlot24 = (g_menuStateSlot33[0] == 2) ? 0 : 2`.
   - Sets splitscreen flag `g_menuSettingSlot25 = (g_gameSplitscreen != 1)`.
   - Sets 6 dwords at `g_menuSettingSlot26[0..5]` (`0x004BF6E7`) to 1.
   - Sets `g_menuSettingSlot07 = (g_gameDifficulty == 0) ? 0 : g_menuSettingChoice[6]` (`0x004BF673`).
   - Sets remaining lap count `g_menuInverseLapCount = 3 - g_menuLapCount` (`0x004BF687`).
   - Sets competitor count / game mode flag `g_menuSettingSlot21` (`0x004BF6D3`):
     - If `g_gameDifficulty != 2`: `g_menuSettingSlot21 = 6`.
     - Else: `g_menuSettingSlot21 = (g_gameSplitscreen == 0) ? 1 : 2`.
   - Fills race grid positions `g_menuDriverOrderTable[i] = i` for `i = 0..7` (`0x004BF6B3`).
   - Sets `g_menuSettingSlot29 = g_menuStateSlot33[0]`.
   - Clears settings dirty flag `g_menuSettingSlot34 = 0`.

## Behavioral C follow-up

The [complete current review](../ports/menu-apply-settings.md) replaces the
former two local assembly blocks with volatile C operand captures. Selected
index/split/map/publication and lap/difficulty/publication retain original
order; both six-word fills retain DF. Names use a fifteen-byte destination
stride and unchecked NUL-terminated copies, rather than a fifteen-byte limit.
Long default names can overwrite the custom source before its later copy.
With DF1 the scan walks backward and the original subtraction can move the
copy source before its initial pointer. Current controls check those reads,
spills, live source changes and backward fills instead of repairing them.

There are 418 repeated-original/C cases, ten selected protected faults, a
scoped lap mutation and 18,288 native original/repeated-original/C scenarios
through the actual frame CALL and its following return-discard XOR. Native
earlier routing/further rendering/file writes, malformed pointers and long
synthetic default names remain excluded. The frame parent remains unfinished.
The earlier code-size/fidelity label is retained historical provenance, not
the behavioral acceptance criterion. Whole-game coverage on `bcb7c5e` predates
this settings conversion.
