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

## 2. Windows IGNITION.FNT layout

The [installed file check](../../tests/hud_text/check_font.py) covers one 5,400-byte file with SHA-256 `6553ee61a0da0f4a3bef6246d8ff4c3d6d062b054118ebc09da8a321a766fc6b`. It verifies the following contents against byte positions used by [Menu_DrawHUDText](../../tracking/behavior/0x133d0.json). Offsets below are decimal.

| Offset | Observed contents |
| --- | --- |
| 0 | Word 56, consistent with the number of populated widths. The draw routine does not read this word. |
| 2, 4 | Signed 16-bit height 10 and spacing −1 |
| 6 | 56 populated byte widths, then zero bytes through offset 197 |
| 198 | Character map base. The following 256 bytes include a value of 54 at index 153. |
| 454 | 56 little-endian 32-bit offsets, then zero bytes through offset 1349 |
| 1350 | 4,050 pixel bytes. Each glyph occupies its width times ten bytes. Pixel values are 0, 1 and 2. |

Each populated offset equals the sum of preceding glyph sizes. The draw routine sign-extends the character before looking it up. For example, input byte `0x99` uses index −103 and reads zero at file offset 95. It cannot reach the map entry at positive index 153 that way. Printable ASCII selects 55 distinct glyphs in this file. These observations do not establish capacities or a format version for other files.

## 3. Windows rendering

The [HUD routine](../../decomp/src/menu.c) skips zero source bytes. For each nonzero byte it adds the caller's color offset and writes the low byte. Width, glyph index and character are all signed bytes. There is no special case for a mapped −1. In this file a lowercase `a` maps to −1, reads a width of −1 from offset 5 and moves the cursor back two pixels with the file's spacing. The incoming text argument advances to the terminator. The row loop compares signed byte offsets and does not clip to screen bounds.

The [comparison](../../tests/hud_text/contract.py) checks pixel and argument writes, ordered reads, partial faults, overlaps and all five calls from the original debug coordinate overlay. The [native fixture](../../tests/hud_text/caller.c) uses the game's formatter with zero camera values and a synthetic font. A mutation subtracting the color offset fails the pixel checks. The installed file check adds four comparisons using the same original and compiled C routines. It takes a private font path and the independent menu build manifest. It is separate from staged replay, which requires no installed font file. Neither test verifies physical display output or general handling of corrupt files.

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
