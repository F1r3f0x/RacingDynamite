# Ignition (1997) `.TGA` Image & Screenshot Formats

## Overview

The `.TGA` (Truevision Targa) extension appears in three distinct contexts: in-game screenshots, `.3DS` material textures, and one standalone publisher logo on the retail disc.

---

## 1. In-Game Screenshots (`IGN%d.TGA`)

[`Screenshot_SaveTGA`](../../decomp/src/screenshot.c#L27-L93) (VA `0x00446040`) writes an uncompressed **8-bit color-mapped (Type 1) TGA** sized exactly `0x312 + width * height` (`786 + W × H`) bytes, numbered sequentially from `g_screenshotSequence` (VA `0x004949C8`):

| Offset | Size | Type | Value / Meaning |
| :--- | ---: | :--- | :--- |
| `0x00` | 1 | `uint8_t` | `0` (ID length) |
| `0x01` | 1 | `uint8_t` | `1` (color map present) |
| `0x02` | 1 | `uint8_t` | `1` (uncompressed color-mapped image) |
| `0x03..0x04` | 2 | `uint16_t` | `0` (color map origin) |
| `0x05..0x06` | 2 | `uint16_t` | `256` (`0x00, 0x01` — 256 palette entries) |
| `0x07` | 1 | `uint8_t` | `24` (`0x18` — 24 bits per palette entry) |
| `0x08..0x0B` | 4 | `uint16_t[2]` | `0, 0` (X/Y origin) |
| `0x0C` | 2 | `uint16_t` | `g_gameWidth` |
| `0x0E` | 2 | `uint16_t` | `g_gameHeight` |
| `0x10` | 1 | `uint8_t` | `8` (8 bits per pixel) |
| `0x11` | 1 | `uint8_t` | `0x20` (top-left origin descriptor) |
| `0x12..0x311` | 768 | `uint8_t[256][3]` | 256 **BGR** palette entries copied from `g_pTrackCOL + 8` RGB (`B = [10+i]`, `G = [9+i]`, `R = [8+i]`). |
| `0x312` | `W * H` | `uint8_t[]` | Raw 8-bit framebuffer pixels from `g_gameSurfaceBuffer`. |

---

## 2. Indexed `.3DS` Material Textures (`Gfx_LoadTgaTexture`, RVA `0x633A0`)

When parsing a `.3DS` `0xA300` material texture chunk, [`decomp/src/graphics_mesh_reader.c`](../../decomp/src/graphics_mesh_reader.c) rewrites the three extension bytes after `.` to `TGA` and invokes `Gfx_LoadTgaTexture` ([mesh-images.md](../ports/mesh-images.md)):

* Requires `color_map_type == 1` (byte `+1`) and `bpp == 8` (byte `+16`). Does **not** validate `image_type` (byte `+2`).
* Reads `width` and `height` as unsigned little-endian words at offsets `+12` and `+14`.
* Computes the pixel start offset from header byte `+0` (`id_len`), color-map length (`+5`), and entry depth (`+7`) as `18 + id_len + cmap_len * (cmap_bits / 8)` (floor division).
* Registers the loaded pixels as a temporary sprite and named primitive, appending the named ID before the image ID.

---

## 3. Retail Disc Logo (`VIELOGO.TGA`)

At the retail disc root, `VIELOGO.TGA` (`50,578` bytes) is an uncompressed **Type 2 true-color 16-bit (`RGB555`) TGA** (`320 × 79`, `bpp = 16`, `descriptor = 0x00` bottom-left origin; `18 + 320 * 79 * 2 = 50,578`). It is not opened by `IGN_WIN.EXE`.
