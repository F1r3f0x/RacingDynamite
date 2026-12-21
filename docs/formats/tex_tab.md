# Ignition (1997) `.TEX`, `.TAB`, `.SHD` & `.PAN` Formats

## Overview

*Ignition* relies on headerless 64 KB (`256 × 256`) lookup tables and sequential 64 KB texture pages for fast 8-bit software rendering in Lisa3D.

---

## 1. `.TEX` (Sequential 64 KB Texture Pages)

* **Layout:** Headerless sequence of independent **`256 × 256` (65,536-byte)** 8-bit paletted pages starting at byte `0`. Sub-tiles within a page are typically arranged as `64 × 64` blocks in a `4 × 4` grid.
* **Retail Track File Sizes:**
  * `BRAZIL.TEX`, `CANADA.TEX`, `USA.TEX`: `1,048,576` bytes (`16` pages).
  * `AUSTRIA.TEX`: `1,048,768` bytes (`16` pages + `192` trailing bytes).
  * `CARIB.TEX`: `1,048,704` bytes (`16` pages + `128` trailing bytes).
  * `ICELAND.TEX`: `1,065,088` bytes (`16.25` pages; pages `0..16`).
  * `JAPAN.TEX`: `1,032,192` bytes (`15.75` pages; page `15` contains 192 rows).
* **Other `.TEX` Files:** `CARS/CARS.TEX` (`393,280` B), `BALTAZAR/DATA/MENUCAR.TEX` (`393,280` B), and `GENERAL/*.TEX` (`BOOM`, `DARKSMOK` [32,768 B], `DIVSPR`, `EXSMOKE`, `LIGHT`, `SMOKE`).
* **Page Addressing:** In 44-byte `.MSH` polygon records, `poly->extra` (`+0x28`) is the byte offset of the texture page (`page_index * 65536`). Texels are sampled at `pixels[page_offset + (V & 255) * 256 + (U & 255)]`.
* **Alpha/Transparency:** Opcode `0x11` draws opaque texels; cutout/blend opcodes (`0x12`, `0x13`, `0x16`, `0x17`) treat index `0x00` as transparent or pass through `.SHD`. See [LISA compositing span rows](../ports/lisa-composited-spans.md) and [lookup-triangle depth blending](../ports/lisa-depth-blend.md).

---

## 2. `.TAB` (Color & Shading Lookup Table)

* **Size:** Exactly **65,536 bytes** (`256 × 256`, no header).
* **Retail Files:** 7 track tables (`LEVELS/<TRACK>/<TRACK>.TAB`), `BALTAZAR/DATA/MENU.TAB` (menu 3D preview), and `INSTALL.TAB`.
* **Windows Loading:** [`Race_LoadTrackAssets`](../../decomp/src/race.c#L2240-L2260) (VA `0x00418DD0`) loads `<TRACK>.TAB` with `0x100` (256-byte) alignment into `g_pActiveTAB` (VA `0x00563BE4`).
* **Indexing:** `shaded_color = color_tab[(original_color << 8) | light_level]`, where `light_level` ramps from full bright (`0`) to darkest (`63`). Slices `0` and `64..255` are identity.

---

## 3. `.SHD` (Shadow & Alpha Blend Lookup Table)

* **Size:** Exactly **65,536 bytes** (`256 × 256`, no header).
* **Retail Files:** 7 track tables (`LEVELS/<TRACK>/<TRACK>.SHD`). The 3D menu preview in [`decomp/src/menu.c`](../../decomp/src/menu.c#L3039) also references `levels\canada\canada.SHD`.
* **Windows Loading:** [`Race_LoadTrackAssets`](../../decomp/src/race.c#L2240-L2260) (VA `0x00418DD0`) loads `<TRACK>.SHD` with `0x10000` (64 KB) alignment into `g_raceTrackShading` (VA `0x00527F74`) and publishes it to `g_lisaActiveShadeTable`.
* **Indexing:** `blended_color = shd_table[(texel << 8) | bg_pixel]`, where `texel` is the foreground texture index and `bg_pixel` is the destination framebuffer pixel.
* **Special Rows:**
  * Row `0` (`texel == 0`) is identity (`shd[bg] == bg`) for transparent texels.
  * On Brazil, rows `160..174` remap yellow/orange raw foliage texels to dark green indices.
  * Vehicle ground shadows (archetype `250`) blend onto the road via darkening rows.

---

## 4. `.PAN` (Panorama Skybox / Background)

* Size: exactly **65,536 bytes** (`256 × 256`, no header).
* See [pan.md](pan.md) for the full specification.

---

## 5. Windows Texture Files and Page Pointers

The [Windows loader](../../decomp/src/race.c) (`Race_LoadTexturePages`, RVA `0x19D10`) sizes eight files in the order below. It publishes offsets as it goes, then adds the aligned track base to each offset. The last file, `DIVSPR`, has a pointer between `CARS` and `LIGHT` in memory. The cell at `0x553110` points just past the rounded pages.

| File | Windows pointer cell |
| :--- | :--- |
| Track under `LEVELS` | `0x5530F0` |
| `CARS/CARS.TEX` | `0x5530F4` |
| `GENERAL/LIGHT.TEX` | `0x5530FC` |
| `GENERAL/SMOKE.TEX` | `0x553100` |
| `GENERAL/DARKSMOK.TEX` | `0x553104` |
| `GENERAL/BOOM.TEX` | `0x553108` |
| `GENERAL/EXSMOKE.TEX` | `0x55310C` |
| `GENERAL/DIVSPR.TEX` | `0x5530F8` |

The loader requests the sum of the rounded sizes (`(len + 0xFFFF) & ~0xFFFF`) plus `0x1FFFF` bytes. The track read uses its rounded size. Each other read uses a second length query made during sizing. The `CARS` sizing path has two adjacent separators where the read path has one. Failed opens log the path and exit with code `1`. The loader ignores short reads and close errors.

The [behavioral review](../../tracking/behavior/0x19d10.json) compares service calls and shared cells against the authenticated Windows image. The [native caller](../../tests/texture_pages/caller.c) checks eight synthetic files with the linked allocator and file routines. These checks cover page placement and file handling. They do not establish sprite usage or rendering.
