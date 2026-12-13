# Windows Menu Debug Output and HUD Font Subsystem

## Overview

This document records the reverse engineering and verified C89 reconstruction of four routines in the `IGN_WIN.EXE` menu and HUD rendering subsystems:

1. `Menu_ComputeSpatialTriangleHeight` (`0x00413380`, RVA `0x13380`, 71 bytes)
2. `Menu_DrawHUDText` (`0x004133D0`, RVA `0x133D0`, 259 bytes, aliased as `Font_DrawHUDText`)
3. `Menu_DrawDebugInt` (`0x00414B60`, RVA `0x14B60`, 124 bytes)
4. `Menu_DrawDebugFloat` (`0x00414BE0`, RVA `0x14BE0`, 129 bytes)

---

## 1. `Menu_ComputeSpatialTriangleHeight` (`0x00413380`, RVA `0x13380`)

### Binary Provenance & Signature
- **VA**: `0x00413380` (RVA `0x13380`)
- **Size**: `71` bytes (`0x00413380..0x004133C6`)
- **FPO**: `(71, 0, 3, 5130)`
- **Instruction SHA-256**: `3b89c5dc55857fc3f0fcbae460a7d14492097ee17be1856a72e7876472663fe4`
- **Calling Convention**: `__cdecl` (`int32_t Menu_ComputeSpatialTriangleHeight(const void *node_and_tri_pair)`)

### Behavior & Data Layout
- Receives a pointer to a two-element pointer tuple `pair[0] = node`, `pair[1] = tri`.
- `node`:
  - `+0x04`: pointer to 3D mesh structure
  - `+0x10`: `base_y` (32-bit signed offset)
- `tri`:
  - `+0x04`: `v0` (vertex 0 index)
  - `+0x08`: `v1` (vertex 1 index)
  - `+0x0C`: `v2` (vertex 2 index)
- Vertices start at `mesh + 8`, each comprising 12 bytes (`int32_t x, y, z`).
- The Y coordinates of the three triangle vertices are loaded:
  - `y0 = *(int32_t *)(mesh + 8 + v0 * 12 + 4)`
  - `y1 = *(int32_t *)(mesh + 8 + v1 * 12 + 4)`
  - `y2 = *(int32_t *)(mesh + 8 + v2 * 12 + 4)`
- Divides the sum by `-3` using signed `idiv`, then adds `base_y`:
  - Returns `((y0 + y1 + y2) / -3) + base_y`.

---

## 2. `Menu_DrawHUDText` (`0x004133D0`, RVA `0x133D0`, aliased as `Font_DrawHUDText`)

### Binary Provenance & Signature
- **VA**: `0x004133D0` (RVA `0x133D0`)
- **Size**: `259` bytes (`0x004133D0..0x004134D2`)
- **FPO**: `(259, 6, 7, 5152)`
- **Instruction SHA-256**: `1c10e666d0fd566d2612b13e9fb2e0b4f6caa6156d1208317df72622df3ace9f`
- **Calling Convention**: `__cdecl` (`void Menu_DrawHUDText(int x, int y, const char *text, uint8_t *framebuffer, int stride, const uint8_t *font_data, uint8_t color_offset)`)

### Behavior & Data Layout
- Authenticated Windows implementation of the direct 8bpp bitmap font rasterizer blitting characters from `font_data` (e.g. `IGNITION.FNT`) into `framebuffer` with pitch `stride`.
- Header layout in `font_data`:
  - `+0x02`: `height` (`int16_t`)
  - `+0x04`: `spacing` (`int16_t`)
  - `+0xC6`: character to glyph index remap table (indexed by ASCII byte)
  - `+0x06`: glyph width table (indexed by glyph index)
  - `+0x1C6`: glyph byte offset table (array of 32-bit offsets, indexed by glyph index)
  - `+0x546`: raw 8bpp font pixel payload
- Loops through characters in `text` until null terminator:
  - For each character, checks whether `row_stride < max_y_stride`.
  - For non-zero glyph pixels, writes `color_offset + pix` to `framebuffer[row_stride + x + col]`.
  - Increments `x += width + spacing`.

---

## 3. `Menu_DrawDebugInt` (`0x00414B60`, RVA `0x14B60`)

### Binary Provenance & Signature
- **VA**: `0x00414B60` (RVA `0x14B60`)
- **Size**: `124` bytes (`0x00414B60..0x00414BDB`)
- **FPO**: `(124, 13, 2, 7)`
- **Instruction SHA-256**: `c46720e3d769a0c192f8ba3b5f395981418137e46ce2e0387a5a37754d613071`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugInt(const char *label, int32_t value)`)

### Behavior & Data Layout
- Allocates a 52-byte stack buffer (`sub esp, 0x34`).
- Formats `value` into `buf` using `sprintf(buf, "%d", value)` with format string at `0x00493C78` (`"%d"`).
- Calls `Font_DrawText(label, g_SystemFonts[6], 220, g_menuDebugY)` to draw the debug label at X=220 (0xDC).
- Calls `Font_DrawText(buf, g_SystemFonts[6], 260, g_menuDebugY)` to draw the formatted integer at X=260 (0x104).
- Advances vertical cursor: `g_menuDebugY += 8`.
- If `g_menuDebugY > 190` (`0xBE`), wraps back to `g_menuDebugY = 0`.

---

## 4. `Menu_DrawDebugFloat` (`0x00414BE0`, RVA `0x14BE0`)

### Binary Provenance & Signature
- **VA**: `0x00414BE0` (RVA `0x14BE0`)
- **Size**: `129` bytes (`0x00414BE0..0x00414C60`)
- **FPO**: `(129, 13, 3, 11)`
- **Instruction SHA-256**: `4d7381598a9b0eda70f6b224dcf5f2fbda738f020344ee62808005d72c193c73`
- **Calling Convention**: `__cdecl` (`void Menu_DrawDebugFloat(const char *label, double value)`)

### Behavior & Data Layout
- Allocates a 52-byte stack buffer (`sub esp, 0x34`).
- Formats `value` (64-bit IEEE double) into `buf` using `sprintf(buf, "%f", value)` with format string at `0x00493C7C` (`"%f"`).
- Calls `Font_DrawText(label, g_SystemFonts[6], 220, g_menuDebugY)` to draw the label at X=220.
- Calls `Font_DrawText(buf, g_SystemFonts[6], 260, g_menuDebugY)` to draw the formatted float at X=260.
- Advances vertical cursor: `g_menuDebugY += 8`.
- If `g_menuDebugY > 190` (`0xBE`), wraps back to `g_menuDebugY = 0`.

## Integer and floating debug row comparison

Identity-first Ghidra reads cover all 124 bytes at 414B60 and 129 bytes at
414BE0. The xref queries report no callers for either retail entry. Each
formatter loads the font and vertical position again before drawing the value.
After the second draw it reloads Y, adds eight with 32-bit wrap, publishes
the result, and compares that same signed result with 190. Keeping the sum
in a C local removes the extra volatile load in the earlier 133- and
138-byte builds. Values above 190 publish a second store of zero.

The integer formatter pushes 493C78 at 414B6C. The race HUD already owns
that writable "%d" string. The float formatter pushes 493C7C at 414BF1,
which contains "%f" and a NUL in writable .data. The float string has one
named C owner in the menu translation unit. Both complete bodies match
with ordinary C and independent, evidence-backed address correspondences.
