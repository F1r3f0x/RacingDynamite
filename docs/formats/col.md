# Ignition (1997) `.COL` Palette Format

## Overview

`.COL` files contain 256-color RGB palettes. All **9 `.COL` files** on the retail disc are exactly **776 bytes** (`0x308`):

* `SYS.COL` (global UI palette)
* `BALTAZAR/DATA/MENU.COL` (menu palette)
* `LEVELS/<TRACK>/<TRACK>.COL` for all 7 tracks (`AUSTRIA`, `BRAZIL`, `CANADA`, `CARIB`, `ICELAND`, `JAPAN`, `USA`)

## File Structure

| Offset | Type | Size | Description |
| :--- | :--- | ---: | :--- |
| `0x00` | `uint32_t` | 4 | **Total file size:** `776` bytes (`0x00000308`). |
| `0x04` | `uint32_t` | 4 | **Signature / flags:** `0x0000B123`. |
| `0x08` | `uint8_t[768]` | 768 | **256 RGB entries:** `[R, G, B]` triplets in range `0..255`. |

## Windows Loaders

* **`SYS.COL`:** Loaded by `Platform_InitResources` in [`decomp/src/resources.c`](../../decomp/src/resources.c) (see [windows_platform_init_resources.md](../ghidra/windows_platform_init_resources.md)).
* **`BALTAZAR/DATA/MENU.COL`:** Referenced in `g_menuSettingsText` in [`decomp/src/menu.c`](../../decomp/src/menu.c#L995).
* **Track `.COL`:** Loaded into `g_pTrackCOL` (VA `0x0054F900`) by `Race_LoadTrackAssets` (VA `0x00418DD0`) in [`decomp/src/race.c`](../../decomp/src/race.c#L2244). Palette routines read the 768 RGB bytes starting at `g_pTrackCOL + 8` (see [track palette restoration](../ghidra/windows_race_restore_palette.md) and [fading](../ghidra/windows_race_fade_palette.md)).
