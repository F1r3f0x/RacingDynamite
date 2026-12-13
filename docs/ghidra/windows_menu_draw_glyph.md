# Windows Menu: Menu_DrawGlyph (0x00401730)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401730`
- **Relative Virtual Address (RVA)**: `0x1730`
- **Byte Size**: `268` bytes
- **FPO Record**: `(268, 1, 5, 5150)` -> 268 bytes, 1 local dword, 5 dword parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5150
- **SHA-256 Digest**: `e75ff3c85aa1add3a8643d5d3aff3714808eaf1e38a96d81b51843289793ab75`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawGlyph` is the vertical-flip glyph rasterization primitive for the authentic menu rendering system.
Menu fonts and background assets in Ignition are stored in bottom-to-top row order; `Menu_DrawGlyph` renders glyphs top-to-bottom onto the destination surface buffer, supporting a 2-stage split remap (upper 10 rows and lower 9 rows, totaling 19 rows per glyph) for menu item highlighting and gradient shading.

```
Menu_DrawBackground (0x00401190)
  └── Menu_DrawBackgroundNode (0x004011C0)
        ├── Menu_FillSpan (0x004016D0)
        └── Menu_DrawGlyph (0x00401730)
```

### Signature

```c
void Menu_DrawGlyph(const uint8_t *src, int32_t width, int32_t height, uint8_t *dst, int32_t dst_pitch);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- `src` (`[esp + 4]`): Source glyph pixel buffer pointer (base of bottom-up bitmap)
- `width` (`[esp + 8]`): Glyph pixel width
- `height` (`[esp + 0xC]`): Glyph pixel height (typically 19)
- `dst` (`[esp + 0x10]`): Destination surface pixel buffer pointer
- `dst_pitch` (`[esp + 0x14]`): Destination surface row stride in bytes

### Control Flow & Algorithm

1. **Source Row Inversion**:
   Calculates `src += (height - 1) * width` to point to the bottom row of the source glyph.
2. **Upper Half Rasterization (Top 10 rows)**:
   - Sets `top_rows = 10`.
   - Checks `g_menuGlyphRemapUpper` (`0x004BCD54`):
     - If `1`: for each row (`10` down to `1`), iterates `col` from `0` to `width - 1`. Non-zero pixels `c` are remapped via `g_menuCharRemapTable[c]` and written to `dst[col]`.
     - Else: non-zero pixels `c` are copied directly to `dst[col]`.
   - After each row: `src -= width`, `dst += dst_pitch`.
3. **Lower Half Rasterization (Remaining 9 rows)**:
   - If `top_rows < 19`:
     - Checks `g_menuGlyphRemapLower` (`0x004BCD48`):
       - If `1`: for each row (`19 - top_rows` = `9` down to `1`), iterates `col` from `0` to `width - 1`. Non-zero pixels `c` are remapped via `g_menuCharRemapTable[c]` and written to `dst[col]`.
       - Else: non-zero pixels `c` are copied directly to `dst[col]`.
     - After each row: `src -= width`, `dst += dst_pitch`.

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x004BCD54` | `volatile int32_t` | `g_menuGlyphRemapUpper` | Remap toggle flag for upper 10 rows of glyph |
| `0x004BCD48` | `volatile int32_t` | `g_menuGlyphRemapLower` | Remap toggle flag for lower 9 rows of glyph |
| `0x004BCC48` | `uint8_t[256]` | `g_menuCharRemapTable` | 256-byte menu character color remap lookup table |

## Complete instruction and placement match

Ghidra and the authenticated PE agree on the 268-byte body and the ten
direct calls from the menu background-node routine. The upper and lower
remap loads have HIGHLOW operands at RVAs `0x1746` and `0x17BD`. The
same cells are written by the background-node routine at operand RVAs
`0x126E` and `0x159F` for the upper flag and `0x1274` and `0x15A4` for
the lower flag. Both cells are file-backed writable zero DWORDs. The
gate verifies the original operands through the full comparisons and
checks both compiled definitions.

The native glyph body preserves the reverse source-row walk, the
transparent pixel branches and both epilogues. Default VC++ 4.2
optimization keeps the 16-byte section alignment and the complete
matching COMDAT. The size-optimization trial emitted the same body
with one-byte section alignment and placed the glyph at RVA `0x1729`.
The production link preserves the seven preceding INT3 bytes at that
RVA and places the glyph at its original RVA `0x1730`. Four more INT3
bytes separate its final return from the next original entry.

The original frame has a 30-byte prologue, one local DWORD, five
argument DWORDs and four saved registers. EBP is a working register.
The production check validates the complete body, both exits and the
original and compiled debug records before binding the recovered fields.
