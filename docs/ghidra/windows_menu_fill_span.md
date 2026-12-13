# Windows Menu: Menu_FillSpan (0x004016D0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004016D0`
- **Relative Virtual Address (RVA)**: `0x16D0`
- **Byte Size**: `89` bytes
- **FPO Record**: `(89, 0, 3, 262)` -> 89 bytes, 0 locals, 3 dword parameters, 1 saved register (`edi`), flags 262
- **SHA-256 Digest**: `81bc6e4ddc2570ad34d82372e13f668fd031d99d79d3da093bd5e5df22cb0ea0`
- **Fidelity**: `EXACT`

## Call Graph & Architecture Context

`Menu_FillSpan` is the horizontal span fill primitive for the menu rendering pipeline.
It is called by `Menu_DrawBackgroundNode` (`0x004011C0`) to render solid or remapped color spans.

```
Menu_DrawBackground (0x00401190)
  └── Menu_DrawBackgroundNode (0x004011C0)
        ├── Menu_FillSpan (0x004016D0)
        └── Menu_DrawGlyph (0x00401730)
```

### Signature

```c
void Menu_FillSpan(uint8_t *dst, int32_t count, uint8_t color);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- `dst` (`[esp + 4]` / `[esp + 8]` after `push edi`): destination byte buffer pointer
- `count` (`[esp + 8]` / `[esp + 0xC]` after `push edi`): span length in bytes
- `color` (`[esp + 0xC]` / `[esp + 0x10]` after `push edi`): source color byte to fill or remap

### Control Flow & Algorithm

1. Checks `g_menuSpanRemapMode` (`0x004BCD58`):
   - If `g_menuSpanRemapMode == 1`:
     - If `count <= 0`, returns immediately.
     - Look up `remapped = g_menuCharRemapTable[color]` (`0x004BCC48`).
     - Fills `count` bytes of `dst` with `remapped`.
   - If `g_menuSpanRemapMode != 1`:
     - If `count <= 0`, returns immediately.
     - Uses fast 32-bit dword fill (`rep stosd`) for `count / 4` dwords with `(color << 24) | (color << 16) | (color << 8) | color`, followed by `rep stosb` for the remaining `count % 4` bytes.

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x004BCD58` | `volatile int32_t` | `g_menuSpanRemapMode` | Span color remapping toggle flag |
| `0x004BCC48` | `uint8_t[256]` | `g_menuCharRemapTable` | 256-byte menu character color remap lookup table |
