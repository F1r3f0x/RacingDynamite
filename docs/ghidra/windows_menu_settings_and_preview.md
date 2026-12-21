# Windows Menu Default Settings Initializer, Texture/Shade Loaders, and Vehicle Preview Initializer (`IGN_WIN.EXE`)

## Target Provenance
- **Binary**: `Ignition/Ignition/IGN_WIN.EXE`
- **Image Base**: `0x00400000`
- **Source Module**: `decomp/src/menu.c` (`menu` subsystem)

## Reconstructed Routines

| Symbol | VA | RVA | Size | FPO `(size, locals, regs, flags)` | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| `Menu_InitDefaultSettings` | `0x0040C810` | `0x0000C810` | 578 B | `(578, 0, 0, 531)` | `2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64` |
| `Menu_LoadTexturePages` | `0x0040CD60` | `0x0000CD60` | 145 B | `(145, 0, 0, 5136)` | `3d736142178d7dd0bcc742597392fd14fa50618cb448a6bcca105dfedae277f8` |
| `Menu_LoadShadeTables` | `0x0040CE00` | `0x0000CE00` | 133 B | `(133, 0, 0, 514)` | `16fc8f1b57126075e381e1931bdaa5342c60be686955d818e5923c1afff7158b` |
| `Menu_InitVehiclePreview` | `0x00410930` | `0x00010930` | 149 B | `(149, 0, 0, 0)` | `17f184bddf7d3e01353e56e6e618a576d156a03ba618d30edb5d0570d56af23c` |

---

## 1. `Menu_InitDefaultSettings` (`0x0040C810`)
- **ABI**: `cdecl` (`void Menu_InitDefaultSettings(void)`)
- **Call sites**: `0x00409434` (menu initialization), `0x0040475D` ([Restore Settings callback](windows_menu_restore_settings.md#behavioral-acceptance-in-c))
- **Behavior**:
  - Writes factory defaults to these fields of the `ign_win.btz` settings block (`0x004BF580..0x004BFB16`); unaddressed bytes are retained:
    - `g_menuSettingsFormatVersion` (`0x004BF580`) = `0x1E` (settings format version 30)
    - `g_gameSplitscreen` (`0x004BF584`) = `0`, `g_gameDifficulty` (`0x004BF588`) = `0`, `g_menuDifficultyTier` (`0x004BF58C`) = `0`
    - `g_menuGhostCarEnabled`..`g_menuSettingSlot05` (`0x004BF590..0x004BF598`) = `1`
    - `g_playerCarIds[0..7]` (`0x004BF59C..0x004BF5BB`) = `{0, 2, 3, 4, 5, 7, 8, 8}`
    - `g_playerSelectedCar[0..1]` (`0x004BF5C0..0x004BF5C7`) = `{0, 0}`
    - `g_player1Gearbox` (`0x004BF5C8`) = `1`, `g_player2Active` (`0x004BF5CC`) = `1`, `g_playerActive[0..5]` (`0x004BF5D0..0x004BF5E7`) = `1`, `g_player2Option` (`0x004BF5E8`) = `1`
    - `g_player1CustomName[0..3]` (`0x004BF5EC..0x004BF5EF`) = `"PL1"`, `g_player2CustomName[0..3]` (`0x004BF664..0x004BF667`) = `"PL2"`
    - `g_menuTrackIndex` = `0`, `g_menuCdTrackMode` = `0`, `g_menuCdMusicEnabled` = `1`, `g_menuSfxVolume` = `10`, `g_menuLapCount` (`0x004BF683`) = `3`
    - `g_menuInverseLapCount`..`g_player2AutoAccelerate` (`0x004BF687..0x004BF6AF`) = `{0, 0, 0, 1, 1, 2, 2, 0, 0, 0, 0}`
    - `g_menuDriverOrderTable[0..7]` (`0x004BF6B3..0x004BF6D2`) = `{0, 1, 2, 3, 4, 5, 6, 7}`
    - `g_menuNumRacers` = `1`, `g_menuSettingSlot22` = `0`, `g_menuMipmappingEnabled` = `0`, `g_player1DriverType` = `0`, `g_player2DriverType` = `1`, `g_opponentDriverTypes[0..5]` (`0x004BF6E7..0x004BF6FE`) = `1`
    - `g_menuDefaultKeyBindings[0..15]` (`0x004BF6FF..0x004BF70E`, default keybindings) = `{0xCB, 0xCD, 0xC8, 0xD0, 0x35, 0x34, 0x36, 0x28, 0x2E, 0x30, 0x21, 0x2F, 0x2B, 0x2A, 0x2C, 0x1F}`
    - `g_menuSettingSlot27` = `0`, `g_menuSettingSlot28` = `0`
    - `g_menuSettingSlot30[0..2]` (`0x004BF71B..0x004BF71D`) = `"G1"`, `g_menuSettingSlot31[0..2]` (`0x004BF72A..0x004BF72C`) = `"12"`
    - `g_menuBestTimesTrack` = `0`, `g_menuBestTimesMode` = `0`, `g_menuSettingPlayerCount` (`0x004BFB07`) = `0`, `g_menuSettingPlayerMode` (`0x004BFB0B`) = `0`, `g_menuSettingSlot34` (`0x004BFB0F`) = `0`, `g_menuSettingDifficulty` (`0x004BFB13`) = `0`

---

## 2. `Menu_LoadTexturePages` (`0x0040CD60`)
- **ABI**: `cdecl` (`int32_t Menu_LoadTexturePages(void)`)
- **Behavior**:
  - Aligns `g_menuTexturePagesRawBuffer` (`0x004BE898`) upward to a 64 KB boundary (`(ptr + 0xFFFF) & ~0xFFFF`).
  - Loops over 8 texture file paths in `g_menuTextureFilePaths` (`0x004921A8`, stride 50 bytes, `0x004921A8..0x00492338`):
    1. `"baltazar\\data\\TEXTURES\\CANADA.TEX"`
    2. `"baltazar\\data\\TEXTURES\\CARS.TEX"`
    3. `"baltazar\\data\\TEXTURES\\DIVSPR.TEX"`
    4. `"baltazar\\data\\TEXTURES\\LIGHT.TEX"`
    5. `"baltazar\\data\\TEXTURES\\SMOKE.TEX"`
    6. `"baltazar\\data\\TEXTURES\\DARKSMOK.TEX"`
    7. `"baltazar\\data\\TEXTURES\\BOOM.TEX"`
    8. `"baltazar\\data\\TEXTURES\\EXSMOKE.TEX"`
  - Calls `File_GetSize(path)` (`0x00457630`). If `size <= 0`, returns `-1` immediately.
  - Clamps `size` to `0x100000` (1 MB) if `size > 0x100000`.
  - Calls `File_ReadAt(path, dest, size, 0)` (`0x00457420`).
  - Computes `pages = ((uint32_t)size + 0xFFFFu) >> 16` and populates `g_menuTexturePages[page_count..page_count+pages-1]` (`0x004BE660`) with consecutive `0x10000`-byte pointers advancing `dest`.
  - Null-terminates `g_menuTexturePages[page_count] = NULL` and returns `0`.

---

## 3. `Menu_LoadShadeTables` (`0x0040CE00`)
- **ABI**: `cdecl` (`int32_t Menu_LoadShadeTables(void)`)
- **Behavior**:
  - Aligns `g_menuSceneScratchBuffer` (`0x004BE804`) upward to a 64 KB boundary (`(ptr + 0xFFFF) & ~0xFFFF`).
  - Stores `g_menuShadeLookupPages[0] = ptr` (`0x004BE860`) and reads `"levels\\canada\\canada.SHD"` (`0x10000` bytes at offset `0`) into `ptr` via `File_ReadAt`.
  - Advances `ptr += 0x10000`, stores `g_menuShadeLookupPages[1] = ptr` (`0x004BE864`), fills row 0 (`256` bytes) with identity `0..255`, and fills rows `1..255` (`256` bytes each) with constant byte `row`.
  - Sets `g_menuShadeLookupPages[2] = NULL` (`0x004BE868`) and returns `0`.

---

## 4. `Menu_InitVehiclePreview` (`0x00410930`)
- **ABI**: `cdecl` (`int32_t Menu_InitVehiclePreview(void)`)
- **Behavior**:
  - Allocates `0x300` bytes via `malloc` and stores the pointer in `g_menuVehicleModelData` (`0x004C5108`).
  - Clears `g_menuVehiclePreviewMode` (`0x004C4E58`), `g_menuVehiclePreviewExitFlag` (`0x004C5134`), `g_menuVehiclePreviewSubIndex` (`0x004C513C`), `g_menuVehicleNodeCursor` (`0x004C529C`), and `g_menuVehicleStateB[0]` (`0x004C4E88`).
  - Reads `root = g_menuVehicleConfigRoot` (`0x004C50D8`), stores `root` into `g_menuVehicleStateA[0]` (`0x004C5140`), `g_menuVehicleRootNode` (`0x004C5298`), and `g_menuVehiclePrevIndex` (`0x004C4E40`), and copies `*(uint32_t *)(root + 0x14)` into `g_menuVehicleModelWord` (`0x004C50CC`).
  - Zeroes all 50 pairs (`100` `uint32_t` entries, `400` bytes) of `g_menuVehicleSpriteTable` (`0x004C4CB0..0x004C4E3F`).
  - Sets `g_viewDistance = 0` (`0x004C4E5C`), calls `Menu_GetVehiclePreviewDeltaTime()` (`0x004115B0`), calls `Menu_TransitionPage(0)` (`0x00411640`), calls `Menu_SaveVehiclePreviewState()` (`0x00411520`), sets `g_menuVehiclePreviewFirstFrame = 1` (`0x004C4E80`), and returns `1`.


## Current defaults byte matching

The [complete defaults schedule](windows_menu_defaults_schedule.md) reconstructs
all578 original bytes and the exact ordered100 stores,including both DF-sensitive
REP spans and split saved-register frames. Current source-native/index evidence
supersedes the old differing defaults implementation;historical behavioral reports
remain historical. Remaining game functions and executable layout/equality are
unfinished.

## Default settings behavioral C review

The preceding defaults byte-matching section is historical. The production
initializer is now complete ordinary C, retaining the original nine layout
guards, all 100 ordered stores, unchanged gaps and both DF-dependent one fills.
The [current review and evidence](../ports/menu-defaults.md) distinguish 344
model cases, 200 selected store faults, a failing mutation and 5,040 native
restore-caller scenarios from the retained assembly receipts. No exact-code,
private-exception-frame or complete-game fidelity claim accompanies this port.
