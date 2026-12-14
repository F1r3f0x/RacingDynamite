# Windows text measurement and drawing

The [width routine](../../tracking/behavior/0x564d0.json) and [drawing routine](../../tracking/behavior/0x56660.json) read the same 1,600-byte [font slots](../../decomp/include/geputget.h). Their error paths differ. For an unused slot or an ID of at least 30, measurement writes 1040 to the file error line and continues reading the slot. Drawing returns 1040 immediately without writing that diagnostic. Neither checks the lower bound. A nonzero mode at offset 8 returns 2 before scanning the text. Normal drawing returns 1, including for empty text.

## Advances and spaces

The game treats each character as a signed byte and subtracts 32 to index the glyph arrays. A high byte can therefore select memory before the array. Presence must equal one. An absent character has no advance except for a space. Height and glyph width are signed 16-bit quantities.

| Character | Fixed font | Proportional font |
| --- | --- | --- |
| Present, including a present space | Height plus extra spacing | Glyph width plus extra spacing |
| Absent space | Height plus extra spacing | Truncated scaled height without extra spacing |

Both routines convert height times 256 times 0.35 before scanning, even when the string is empty. For a missing proportional space the game multiplies that expression by 1/256 before conversion. At height 20, extended x87 precision gives six pixels and double precision gives seven. The [native measurement test](../../tests/font_scan/width.c) checks both settings, then uses the real loading screen caller. With seven letters in “LOADING”, four pixels per glyph and two extra pixels per character, the width is 42. At 50 percent progress on a 320-pixel screen the [loading bar](race-shade.md) changes source at x = 142.

## Alignment and callbacks

Nonzero alignment triggers a measurement pass. Drawing rereads alignment after that pass. Centering adds half the signed, wrapped difference between the starting and ending positions, truncated toward zero. Right alignment subtracts the full advance. Fixed fonts inset the glyph by half the difference between the height and glyph width. The sprite callback receives coordinates scaled by 256.

After the callback the game rereads spacing and the relevant metric for the character it just drew. It keeps the initial choice of fixed or proportional advances. The [notification test](../../tests/font_scan/draw.c) changes a width, clears a presence flag and changes alignment while drawing. It checks the second glyph's new position and the effect on a later notification, even when the renderer returns an error.

## Verification limits

The [differential cases](../../tests/font_scan/contract.py) compare the original and C routines on the same inputs. They observe selected reads and writes, conversion operands and floating-point state, caller-visible results, and sprite or surface callbacks. They cover all six loading labels, repeated string scans, negative metrics, signed character indices, selected faults and controlled changes during a call. The [original scan analysis](../ghidra/windows_font_native_scan_schedules.md) records the instruction and coefficient evidence.

The fixtures use synthetic metrics, controlled render callbacks and a clear direction flag. They do not establish full x87 exception behavior, safety for arbitrary invalid addresses, file parsing or the appearance of the rendered lettering.
