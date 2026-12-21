# Ignition (1997) `ign_win.btz` Persistent Settings & Records Format

## Overview

`ign_win.btz` (DOS string sibling: `ign_dos.btz`) stores persistent game options, player names, key bindings, championship state, and per-track high-score records. The file is exactly **1,431 bytes (`0x597`)**, little-endian, packed (`#pragma pack(push, 1)`).

It maps 1:1 to two C backing objects of the same `MenuPersistentSettings` layout:

* **Menu copy:** `g_menuPersistentSettings` at VA `0x004BF580..0x004BFB16` ([`decomp/include/menu_settings.h`](../../decomp/include/menu_settings.h)).
* **Race copy:** `g_gameSavedSettings` at VA `0x006393A0..0x00639936` ([`decomp/include/game_saved_settings.h`](../../decomp/include/game_saved_settings.h)).

---

## 1. Load & Save Lifecycle

* **Menu startup ([`Menu_InitConfiguration`](../ghidra/windows_menu_configuration.md), VA `0x00404A60`):** Seeds defaults and the 840-byte default record table, reads the leading `int32_t` version word, and **only when it equals `30` (`0x1E`)** reads all 1,431 bytes from offset `0`. Read results are ignored (empty/partial reads preserve existing defaults).
* **Race load ([`Race_LoadSavedSettings`](../../decomp/src/race.c#L2282-L2390), VA `0x00419260`):** Opens `ign_win.btz`, queries its file size, reads into `g_gameSavedSettings`, and unpacks runtime globals.
* **Save ([`Race_SaveSettings`](../ports/race-settings-persistence.md), VA `0x004225D0`):** Updates screen-size/resolution fields and writes all 1,431 bytes back to `ign_win.btz` via `File_Write`.

---

## 2. Binary Layout (`0x000..0x596`, 1,431 bytes)

Offsets below are verified against `menu_settings.h`, `Race_LoadSavedSettings`, `Track_LoadSplines` (`track_spline_load.c`), and `Menu_NetworkLobbyTick` (`menu.c`).

| Offset | Size | Type | Field / Role | Notes |
| :--- | ---: | :--- | :--- | :--- |
| `0x000` | 4 | `int32_t` | `format_version` | Required to equal `30` (`0x0000001E`) on menu load (`g_menuSettingsFormatVersion`). |
| `0x004` | 4 | `int32_t` | `game_splitscreen` | `0` = single screen, `1` = 2P split-screen. |
| `0x008` | 4 | `int32_t` | `game_mode` (`game_difficulty`) | `0` = Championship, `1` = Single Race, `2` = Time Attack / Ghost, `3` = Knock-Out. |
| `0x00C` | 4 | `int32_t` | `difficulty_tier` | `0` = Novice, `1` = Amateur (AI `0.7×`), `2` = Pro (AI `0.4×`), `3` = Mirror (AI `0.4×`, inverted camera zoom and P1/P2 L/R steering). |
| `0x010` | 4 | `int32_t` | `ghost_car_enabled` | Forced to `0` unless `game_mode == 2`. |
| `0x014` | 4 | `int32_t` | `obstacles_enabled` | `g_raceSceneryDetailEnabled` (forced to `1` in Championship). |
| `0x018` | 4 | `int32_t` | `unknown_4bf598` | Write-only default (`1`), no runtime readers (`g_menuSettingSlot05`). |
| `0x01C` | 32 | `int32_t[8]` | `player_car_ids` | Selected vehicle index per racer slot. |
| `0x03C` | 4 | `int32_t` | `unknown_4bf5bc` | Write-only cleared default (`0`) at VA `0x0040C870`, no runtime readers. |
| `0x040` | 8 | `int32_t[2]` | `player_selected_car` | P1/P2 preview car selections. |
| `0x048` | 32 | `int32_t[8]` | `player1_gearbox` / `player_active` group | Per-racer status/gearbox words (copied to `g_pGamePlayers + 12`). |
| `0x068` | 4 | `int32_t` | `player2_option` | P2 gearbox / menu option word. |
| `0x06C` | 15 | `char[15]` | `player1_custom_name` | P1 name string (NUL-terminated). |
| `0x07B` | 105 | `char[7][15]` | `driver_names` | AI / network driver names (`0x07B..0x0E3`). |
| `0x0E4` | 15 | `char[15]` | `player2_custom_name` | P2 name string. |
| `0x0F3` | 4 | `int32_t` | `track_index` | Track `0..6` (or stage index into `g_raceTrackSequence[28]` in Championship). |
| `0x0F7` | 4 | `int32_t` | `cd_track_mode` | `g_AudioCdTrackMode`: `0` = default, `-1` = random, `1..N` = fixed CD track. |
| `0x0FB` | 4 | `int32_t` | `cd_music_enabled` | `g_savedCdAudioEnabled` (`0..10`, scaled `× 10`). |
| `0x0FF` | 4 | `int32_t` | `sfx_volume` | SFX volume (`0..10`, scaled `× 10`). |
| `0x103` | 4 | `int32_t` | `menu_lap_count` | Lap count setting. |
| `0x107` | 4 | `int32_t` | `screen_size` | `g_ScreenSizeSetting` (viewport size; macro `g_menuInverseLapCount` historically aliases this offset). |
| `0x10B` | 4 | `int32_t` | `resolution_mode` | `g_gameResolutionMode` (`0` = 320×200, `1+` = hi-res modes). |
| `0x10F` | 4 | `int32_t` | `perspective_detail` | `g_raceDetailLevel`. |
| `0x113` | 4 | `int32_t` | `skid_marks_enabled` | `g_raceSkidMarksEnabled`. |
| `0x117` | 4 | `int32_t` | `tire_smoke_enabled` | `g_raceTireSmokeEnabled`. |
| `0x11B` | 8 | `int32_t[2]` | `unknown_4bf69b`, `unknown_4bf69f` | Write-only defaults (`2`, `2`), no runtime readers (`g_menuSettingSlot15..16`). |
| `0x123` | 8 | `int32_t[2]` | `player1_control_device`, `player2_control_device` | P1/P2 input controller device (`g_pGamePlayers + 8`). |
| `0x12B` | 8 | `int32_t[2]` | `player1_auto_accelerate`, `player2_auto_accelerate` | P1/P2 auto-accelerate / control mode (`g_pGamePlayers + 24`). |
| `0x133` | 32 | `int32_t[8]` | `driver_order` | `g_menuDriverOrderTable` / `g_raceFallbackOrder`. |
| `0x153` | 4 | `int32_t` | `num_racers` | `g_NumRacers`. |
| `0x157` | 4 | `int32_t` | `unknown_4bf6d7` | Write-only default (`0`), no runtime readers (`g_menuSettingSlot22`). |
| `0x15B` | 4 | `int32_t` | `mipmapping_enabled` | `g_raceSkyMode` (`0` = flat, `1` = panorama/mipmapped). |
| `0x15F` | 32 | `int32_t[8]` | `player1_driver_type`, `player2_driver_type`, `opponent_driver_types[6]` | Per-racer type (`1` = AI, `!= 1` = human/network; copied to `g_pGamePlayers + 4`). |
| `0x17F` | 16 | `uint8_t[2][8]` | `key_bindings` | P1 and P2 DirectInput keyboard scan-code bindings (`g_menuDefaultKeyBindings`). |
| `0x18F` | 8 | `int32_t[2]` | `unknown_4bf70f`, `unknown_4bf713` | Write-only defaults (`0`, `0`), no runtime readers (`g_menuSettingSlot27..28`). |
| `0x197` | 4 | `int32_t` | `multiplayer_mode` | `g_MultiplayerMode`. |
| `0x19B` | 30 | `char[2][15]` | `unknown_4bf71b`, `unknown_4bf72a` | Write-only defaults (`"G1"`, `"12"`), no runtime readers (`g_menuSettingSlot30..31`). |
| `0x1B9` | 6 | `uint8_t[6]` | `unclassified_1b9` | Unclassified span (`g_raceTrackResults` base is at `0x1BB`). |
| `0x1BF` | 840 | `MenuTrackRecord[7][2]` | `track_records` | 7 tracks × 2 record tables × 60 bytes (`char names[5][4]` at `+0x00`, `double times[5]` at `+0x14`). |
| `0x507` | 100 | `int32_t[25]` | `menu_setting_choice` | Saved selection index per menu page. |
| `0x56B` | 20 | `uint8_t[20]` | `unclassified_56b` | Unclassified span. |
| `0x57F` | 8 | `int32_t[2]` | `best_times_track`, `best_times_mode` | Selected track & mode on Best Times screen (`g_menuBestTimesTrack`, `g_menuBestTimesMode`). |
| `0x587` | 4 | `uint32_t` | `menu_setting_player_count` | Menu player-count setting. |
| `0x58B` | 4 | `uint32_t` | `menu_setting_player_mode` | Menu player-mode setting. |
| `0x58F` | 4 | `int32_t` | `unknown_4bfb0f` | Write-only default (`0`), no runtime readers (`g_menuSettingSlot34`). |
| `0x593` | 4 | `uint32_t` | `language_id` (`menu_setting_difficulty`) | `g_gameLanguageId` (`0..5`, selects localized menu strings). |

> **Note:** Twenty-eight `MenuPersistentSettings` fields with verified runtime roles now carry domain names in `menu_settings.h`. The remaining 9 `g_menuSettingSlot*` aliases (`05, 15, 16, 22, 27, 28, 30, 31, 34`) and `unknown_4bf5bc` are write-only serialized defaults in `IGN_WIN.EXE` with zero runtime readers. Several historical C names (`game_difficulty` at `0x008`, `g_menuInverseLapCount` at `0x107`, and `menu_setting_difficulty` at `0x593`) predate this cleanup.
