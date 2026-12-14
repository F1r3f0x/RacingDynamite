# Ignition (1997) Font Formats (.FNT, .LFT)

## 1. Overview
The Windows game has two separate drawing paths.

* [Menu_DrawHUDText](../ghidra/windows_menu_debug_and_hud.md) at `0x004133D0` reads a bitmap font directly and writes to the caller's framebuffer.
* [Font_DrawText](../ports/font-scan.md) at `0x00456660` uses slots populated by the [.LFT parser](../../decomp/src/font.c) at `0x00456270` and sends positioned glyphs to the sprite renderer.

### Windows LFT version 100

[Font_Parse](../../tracking/behavior/0x56270.json) uses the following little-endian fields. The [header definition](../../decomp/src/font.c) covers the bytes before the pixel data.

| Offset in bytes | Contents |
| --- | --- |
| 0 | Signature `LFT` plus one zero byte |
| 4 | Version word, required to equal 100 |
| 6, 8, 10 | Three words copied to slot offsets 24, 26 and 28 |
| 12 | 224 signed 32-bit offsets relative to the pixel base |
| 908 | 768 bytes skipped by this parser |
| 1676 | 224 width words |
| 2124 | Start of pixel data |

If the font system is uninitialized, the parser initializes it before reading the signature. It selects the first of 30 slots whose in-use field is zero. A bad signature, wrong version or full table returns −1 and sets the file error line to 1050, 1060 or 1030 respectively. Success preserves an existing diagnostic.

The slot receives all widths in a forward copy. Only offset −1 marks a glyph absent. For every other offset, the parser marks the glyph present, rereads its offset and asks the graphics layer for a handle. The sprite descriptor uses the signed width for both width and stride. Its height comes from byte offset 10, the slot's spacing field. Text measurement instead uses the height at offset 8. A null handle leaves the presence flag set. The parser publishes the in-use flag after all 224 entries.

The [differential cases](../../tests/font_parse/contract.py) check slot exhaustion, partial reads, overlapping storage, callback changes and the order of the file loader's release. The [native caller](../../tests/font_parse/caller.c) generates a small font with the first and last glyphs present and exercises the file, heap and parser paths with a controlled sprite callback. The [production sprite handler](../../decomp/src/graphics_resources.c) consumes descriptor words 1 through 7. The parser leaves the first word untouched. Its initial stack contents are unspecified. The tests do not validate arbitrary malformed files, pixel allocation or every graphics backend.

### Windows race HUD

When a track loads, the recovered Windows HUD routine (RVA `0x1AC40`) reads `IGNITION.FNT` into memory. It then calls `Font_Load` for three sets of `.lft` assets: first `yellow_s`, `pos_s`, and `speed_s`, then the unsuffixed names, then the `_h` variants. The loader stores the returned handles in the HUD asset table. A native fixture exercises real file and parser calls with absent glyphs. Drawing glyphs remains outside that test. [Windows loader source](../../decomp/src/race_hud_load.c) · [Verified HUD font behavior](../ports/hud-font-loader.md)

---

## 2. Reported `IGNITION.FNT` layout (5,400 bytes)

The reported width count overlaps the start of the character map. Treat the array lengths as provisional until checked against the file and its consumers.

| File Offset | Type | Size | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `uint16_t` | 2 bytes | Font format version / flags. |
| `0x02` | `int16_t` | 2 bytes | **Glyph Height** in pixels (10 px in `IGNITION.FNT`). |
| `0x04` | `int16_t` | 2 bytes | **Character Spacing** (-1 in header, defaults to 1 px). |
| `0x06` | `uint8_t[256]` | 256 bytes | **Glyph Widths Table**: Proportional width in pixels for each glyph index. |
| `0xC6` | `uint8_t[256]` | 256 bytes | **ASCII Mapping Table**: Maps input ASCII byte code `c` to glyph index (`glyph_idx = map[c]`). `255` = unmapped. |
| `0x1C6` | `int32_t[256]` | 1024 bytes | **Glyph Offset Table**: Relative byte offset from `0x546` to start of glyph raster data. `-1` = missing. |
| `0x546` | `uint8_t[]` | 4,050 bytes | **Raster Glyph Bitmaps**: Uncompressed 8bpp pixels (`width * height` bytes). |

## 3. Windows rendering

The [HUD routine](../../decomp/src/menu.c) skips zero source bytes. For each nonzero byte it adds the caller's color offset and writes the low byte. Its character map, glyph index and width use signed byte addressing. The [HUD analysis](../ghidra/windows_menu_debug_and_hud.md) describes the offsets. This path is separate from the reviewed slot-based text routines.

[Font_GetTextWidth](../../tracking/behavior/0x564d0.json) measures the slot-based text. [Font_DrawText](../../tracking/behavior/0x56660.json) submits present glyphs at coordinates scaled by 256. Spacing depends on glyph presence, height, width and proportional mode. See [the verified examples and coverage limits](../ports/font-scan.md). Those tests do not validate the `IGNITION.FNT` layout or the HUD pixel loop.

---

## 4. Input Navigation & Debouncing

In menus (`GAME_STATE_MAIN_MENU`, `GAME_STATE_CAR_SELECT`, `GAME_STATE_TRACK_SELECT`), input must be **edge-triggered**:
* Continuous key state (`keys[SDL_SCANCODE_UP]`) causes uncontrollable 60 FPS multi-triggering.
* Modern solution in `platform_sdl.c`: Filter `SDL_KEYDOWN` events with `event.key.repeat == 0` into single-frame impulses:
  * `nav_up`, `nav_down`: Cycles menu options exactly one position per tap.
  * `nav_left`, `nav_right`: Cycles vehicles or circuits exactly one item per tap.
  * `nav_confirm` (`ENTER` / `SPACE`): Confirms selection.
  * `nav_cancel` (`ESC`): Navigates back.
