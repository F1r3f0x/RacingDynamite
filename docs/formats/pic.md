# Ignition (1997) `.PIC` Image Format

## Overview

`.PIC` files are uncompressed 8-bit paletted images in the **Autodesk Animator Pro `.PIC` / `.CEL` (`0x9500`)** container format. They are used for UI screens, track loading backdrops, flags, HUD panels, logos, and sprite sheets. All **31 `.PIC` files** on the retail disc follow the exact layout below with zero anomalies.

---

## 1. File Structure (846-byte Header + Pixel Data)

All multi-byte integers are little-endian.

| Offset | Type | Size | Field | Observed Value / Meaning |
| :--- | :--- | ---: | :--- | :--- |
| `0x00` | `uint32_t` | 4 | `file_size` | Exact file length in bytes (`846 + width * height`). |
| `0x04` | `uint16_t` | 2 | `magic` | `0x9500` (Autodesk Animator Pro `.PIC` signature). |
| `0x06` | `uint16_t` | 2 | `width` | Image width in pixels. |
| `0x08` | `uint16_t` | 2 | `height` | Image height in pixels. |
| `0x0A` | `int16_t` | 2 | `x_offset` | Original canvas X origin (e.g., `121` in `BILAR.PIC`, `96` in `MARK.PIC`). |
| `0x0C` | `int16_t` | 2 | `y_offset` | Original canvas Y origin (e.g., `-277` in `BILAR.PIC`, `92` in `MARK.PIC`). |
| `0x0E` | `uint32_t` | 4 | `user_id` | `0` across all 31 retail files. |
| `0x12` | `uint8_t` | 1 | `bits_per_pixel` | `8` across all 31 retail files. |
| `0x13` | `uint8_t[45]` | 45 | `reserved` | All zero bytes up to offset `0x40` (`64`). |
| `0x40` | `uint32_t` | 4 | `cmap_chunk_size` | `776` (`0x00000308`), size of the embedded palette subchunk. |
| `0x44` | `uint16_t` | 2 | `cmap_chunk_type` | `0x0000` (256-color RGB `0..255` palette block). |
| `0x46` | `uint16_t` | 2 | `cmap_version` | `0x0000` across all 31 retail files. |
| `0x48` | `uint8_t[768]` | 768 | `palette` | 256 RGB triplets `[R, G, B]` (range `0..255`, offsets `72..839`). |
| `0x348` | `uint32_t` | 4 | `pixel_chunk_size` | `6 + width * height`, size of the pixel subchunk. |
| `0x34C` | `uint16_t` | 2 | `pixel_chunk_type` | `0x0001` (uncompressed 8bpp row-major pixel data). |
| `0x34E` | `uint8_t[]` | `W * H` | `pixels` | 8-bit palette indices, top-to-bottom, left-to-right (`846` bytes from start). |

---

## 2. Windows Engine Loading & Quirks

* **Standard 2D UI, HUD & loading screens:** [`Platform_InitResources`](../../decomp/src/resources.c) (`N_SYSGFX.PIC`, `N_SYSG_2.PIC`), [`Race_LoadHudOverlays`](../../decomp/src/race_hud_load.c) (`POKAL.PIC`, `H_SIGNS.PIC`, `N_SIGNS.PIC`, `S_SIGNS.PIC`, `H_PAN1.PIC`, `H_PAN2.PIC`, `N_PANGFX.PIC`, `S_PANGFX.PIC`), [`Race_LoadTrackAssets`](../../decomp/src/race.c) (VA `0x00418DD0`, track `<TRACK>.PIC`), and [`Menu_InitAssets`](../../decomp/src/menu.c) (`BALTAZAR/DATA/*.PIC`) read pixels at offset `0x34E` (`846`) and the embedded palette at `0x48` (`72`).
* **Legacy binary mesh texture quirk (`Gfx_LoadLegacyPicTexture`, RVA `0x63250`):** As verified in [mesh-images.md](../ports/mesh-images.md), the legacy mesh importer in [`decomp/src/graphics_resources.c`](../../decomp/src/graphics_resources.c) sign-extends each dimension byte independently (`(int8_t)low + ((int8_t)high << 8)`). For example, `low = 0xFF, high = 0x01` yields `255`, while `low = 0xFF, high = 0x00` yields `-1`. It also ignores the file read result before reading the buffer.
