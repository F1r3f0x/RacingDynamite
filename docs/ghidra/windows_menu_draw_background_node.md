# Windows Menu: Menu_DrawBackgroundNode (0x004011C0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004011C0`
- **Relative Virtual Address (RVA)**: `0x11C0`
- **Byte Size**: `1293` bytes
- **FPO Record**: `(1293, 4, 1, 5127)` -> 1293 bytes, 4 local dwords, 1 dword parameter (`node`), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`), flags 5127
- **SHA-256 Digest**: `583dd156579e473a7de80266242ff37f92fca9d789c37d54fb8f3e4a408e011a`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawBackgroundNode` renders a single metallic menu background panel and dynamically computes its connecting seams and corner caps relative to adjacent nodes in the menu linked list.
It handles:
1. Horizontal shaded background rasterization via `Menu_FillSpan` across 24 vertical scanlines.
2. Adjacency seam and joint composition against other nodes in `g_menuBackgroundNodeHead`:
   - Left-edge shifts (`-13 <= dx <= 13`), left overhang caps (`dx < -13`), and right overhang caps (`dx > 13`).
   - Right-edge shifts (`-15 <= dx <= 15`), left overhang caps (`dx > 15`), and right overhang caps (`dx < -15`).
   - Vertical adjacency detection (`dy == 1` for nodes above, `dy == -1` for nodes below).
3. Fallback standalone rounded corner cap rasterization (top-left, bottom-left, top-right, bottom-right) using 16x19 glyph assets from `g_menuBackgroundBuffer`.

```
Menu_DrawBackground (0x00401190)
  └── Menu_DrawBackgroundNode (0x004011C0)
        ├── Menu_FillSpan (0x004016D0)
        └── Menu_DrawGlyph (0x00401730)
```

### Signature

```c
void Menu_DrawBackgroundNode(MenuBackgroundNode *node);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- `node` (`[esp + 4]` / `[esp + 0x24]` after prologue pushes): Pointer to `MenuBackgroundNode` being rendered

### Layout of Asset Buffer (`g_menuBackgroundBuffer`)

The preloaded `MenuBkg.dat` buffer (37,720 bytes) contains structured glyph tables:
- `+ 0x0000`: Top-left standalone rounded cap (16x19 = 304 bytes = 0x130 bytes)
- `+ 0x0130`: Top-right standalone rounded cap (16x19 = 304 bytes = 0x130 bytes)
- `+ 0x0260`: Bottom-left standalone rounded cap (16x19 = 304 bytes = 0x130 bytes)
- `+ 0x0390`: Bottom-right standalone rounded cap (16x19 = 304 bytes = 0x130 bytes)
- `+ 0x04C0`: Left-side connector glyphs (32x19 = 608 bytes per shift step)
- `+ 0x23A0`: Left-side negative-shift connector glyphs (32x19 = 608 bytes per step)
- `+ 0x44E0`: Right-side connector glyphs (32x19 = 608 bytes per shift step)
- `+ 0x6880`: Right-side negative-shift connector glyphs (32x19 = 608 bytes per step)
- `+ 0x8E80`: Left-overhang corner glyph (16x19 = 304 bytes)
- `+ 0x8FB0`: Right-overhang corner glyph A (16x19 = 304 bytes)
- `+ 0x90E0`: Right-overhang corner glyph B (16x19 = 304 bytes)
- `+ 0x9210`: Left-overhang corner glyph B (16x19 = 304 bytes)
- `+ 0x9340`: 24-byte palette color slice table for background span shading

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C030` | `MenuBackgroundNode * volatile` | `g_menuBackgroundNodeHead` | Head of active background node list |
| `0x004BCC44` | `uint8_t * volatile` | `g_menuDrawSurface` | Destination surface/framebuffer pixel buffer |
| `0x004BCC40` | `volatile int32_t` | `g_menuDrawPitch` | Destination surface row stride in bytes |
| `0x004BCD50` | `void * volatile` | `g_menuBackgroundBuffer` | Base pointer to loaded `MenuBkg.dat` |
| `0x004BCD58` | `volatile int32_t` | `g_menuSpanRemapMode` | Span remap mode flag |
| `0x004BCD54` | `volatile int32_t` | `g_menuGlyphRemapUpper` | Glyph top-10 rows remap mode flag |
| `0x004BCD48` | `volatile int32_t` | `g_menuGlyphRemapLower` | Glyph bottom-9 rows remap mode flag |

## Complete native body and original placement

The identity-first Ghidra reads agree with the authenticated 1,293-byte
node, the caller at VA `0x4011AF` and all ten glyph call sites in the
node. The native schedule preserves the original span calls, the signed
neighbor tests, the remap publications and the four cap decisions.

The original 7-byte prologue reserves sixteen local bytes and saves EBX,
ESI, EDI and EBP. The debug record identifies four local DWORDs, one
argument DWORD and EBP as a working register. The code-order gate
authenticates the complete body and binds the recovered FPO fields in
the existing debug row. It also checks the compiler's argument count.

The node returns at RVA `0x16CC`. Three INT3 bytes lead into the original
fill-span entry at RVA `0x16D0`. The production layout check covers this
fill and the two gaps surrounding the glyph entry.

The complete menu rebuild renumbered eight compiler-private numeric symbols.
The old and new objects retain the same read-only bytes and relocation
records, and each affected symbol keeps its section-relative offset,
storage class and original numeric value. The matching configuration and
CDP numeric check use the new names with the established addresses.

The compiler also reversed the compare operands and branch sense in
both existing item-group cleanup matches. Equivalent C loop forms kept
the reversed encoding or changed the extent. The two native schedules
restore the original compare and branch, retain separate entry points
and preserve the volatile group and allocation reads. Their original
11-byte prologues save four registers and use no local or argument
DWORDs. The menu frame check covers both complete 243-byte bodies.

The menu rebuild also changed the register order of the equality test in
the existing 27-byte car filter at RVA `0xE690`. The native schedule
preserves the read on each branch and the original comparison. Its
compiled argument and frame fields already agree with the original.
