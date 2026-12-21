# Ignition (1997) `MENUBKG.DAT` Menu Tile Atlas Format

## Overview

`MENUBKG.DAT` (at the retail root, exactly **37,720 bytes = `0x9358`**) supplies the rounded window border tiles and interior horizontal fill colors used by the menu background renderer in [`decomp/src/menu.c`](../../decomp/src/menu.c#L167-L209). Verified runtime rendering behavior is documented in [menu-background.md](../ports/menu-background.md).

---

## Binary Layout

The file is headerless and uses 8-bit palette indices referencing `MENU.COL` (`0x00` is transparent and skipped by `Menu_DrawGlyph`, RVA `0x1730`):

| Byte Range | Size | Contents |
| :--- | ---: | :--- |
| `0x0000..0x933F` | 37,696 B | Raw 19-row (`height = 19`) border, corner, and stepped edge-join glyph bitmaps. |
| `0x9340..0x9357` | 24 B | 24 interior scanline fill colors (`row = 0..23`), drawn starting at `(node->x + 13, node->y * 19 + node->field_c + 8)`. |

### Notable Tile Regions in `Menu_DrawBackgroundNode` (RVA `0x11C0`)

* **Wide join tiles (`width = 32`, `height = 19`, `608` bytes each):** Indexed in steps of `32 × 19` (`0x260`) around base offsets such as `0x04C0` (positive left edge shift `0..+13`) and `0x23A0` (negative left edge shift `-13..-1`) to join adjacent menu bands smoothly.
* **Narrow cap/edge tiles (`width = 16`, `height = 19`, `304` bytes each):** Used when adjacent bands overlap wider than 13 pixels (e.g., offset `0x8E80`).
* **Palette indices at `0x9340..0x9357`:**
  ```text
  fb e5 fb fd c4 fd fd fd fd fd fd fd fd fd fd fd fd d5 fd fb e5 fb 05 05
  ```
* **Color remapping:** `Menu_DrawGlyph` supports upper/lower split palette remapping driven by `MenuBackgroundNode.flags` (`g_menuGlyphRemapUpper`, `g_menuGlyphRemapLower`, `g_menuSpanRemapMode`).
