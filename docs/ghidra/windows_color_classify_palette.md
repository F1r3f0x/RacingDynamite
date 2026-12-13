# Windows Color: Color_ClassifyPaletteBands (0x004024E0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004024E0`
- **Relative Virtual Address (RVA)**: `0x24E0`
- **Byte Size**: `424` bytes
- **FPO Record**: `(424, 1, 1, 5136)` -> 424 bytes, 1 local, 1 parameter (4 bytes), flags 0x1410
- **SHA-256 Digest**: `6f705d9d925b0ac8004552b126a9323b3f072ec5f09fc0225c0c4911019b59a5`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_ClassifyPaletteBands` (`0x004024E0`) precomputes palette classification and chromaticity lookup structures for accelerated color matching.
Given a 256-color palette (768 bytes), it partitions the color indices into four overlapping brightness bands based on average RGB intensity `(R + G + B) / 3`:
- **Band 0** (`VA 0x004BCD60`): `intensity < 0x60` (96), terminated by `-1`.
- **Band 1** (`VA 0x004BD160`): `0x20 < intensity < 0xA0` (32..160), terminated by `-1`.
- **Band 2** (`VA 0x004BD560`): `0x60 < intensity < 0xE0` (96..224), terminated by `-1`.
- **Band 3** (`VA 0x004BD960`): `intensity > 0xA0` (160), terminated by `-1`.

In addition, it precomputes normalized chromaticity coordinates for all 256 palette entries:
- `g_paletteChromaticityGreen[i]` (`VA 0x004BDD60`): `(G * 255) / (R + G + B)` (or 85 if black).
- `g_paletteChromaticityRed[i]` (`VA 0x004BE160`): `(R * 255) / (R + G + B)` (or 85 if black).

These tables are queried by `Color_FindNearestColorFast` (`0x004026C0`) and `Color_BuildShadingTableBanded` (`0x004023B0`) to prune nearest-neighbor palette distance search space by an order of magnitude.

### Signature & Calling Convention

```c
void Color_ClassifyPaletteBands(const uint8_t *palette);
```

- **Calling Convention**: `__cdecl`
- **Parameter**: `palette`: pointer to 768 unsigned bytes (256 RGB triplets).
- **Return Value**: `void`.

Current reconstruction: [ordered classifier matching](windows_color_classifier_matching.md) documents the full424-byte assembly exception, native post-red-store RGB reloads, unguarded second division, row-terminator spills and fresh actual-helper/native evidence. Ordinary chromaticity formulas alone do not describe overlapping-input or partial-fault behavior.
