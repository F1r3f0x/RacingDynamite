# Windows 3D Math / Texture Palette Expansion: Binary Analysis and Reconstruction Contract

## Behavioral review

The expander reads a single index, then alternates palette reads with
destination writes. When the first store changes the next palette byte,
the following channel sees the change. The original leaves the incoming
source and destination argument slots intact.

The [comparison](../../tests/lightmap_rgb/contract.py) checks ordered byte
accesses, signed dimensions, overlapping rows, negative strides and selected
faults. The [native caller](../../tests/lightmap_rgb/caller.c) bakes one
unlit triangle. The fallback texture uses palette entry 45, which the test
maps to RGB (240, 128, 96). Modulation gives (22, 12, 9), and the fixture
cube maps that color to image index 73. The [review](../../tracking/behavior/0x65030.json)
does not cover arbitrary meshes, scene lighting or display output.

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_ExpandPaletteToRGB`
- **Location**: RVA `0x65030` (VA `0x00465030`), 121 bytes.
- **FPO Record**: `(121, 3, 7, 5133)` (121 bytes, 3 local dwords, 7 parameters, prolog length 5133 / SEH flags).
- **Code Digest**: SHA-256 `16ae39c9e8d182cfe472a73a85665680ce123aff1997d91bb3e6e6c02f1d8bcd`.
- **Calling Convention**: `__cdecl` (7 parameters, caller stack cleanup).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `src` | `const uint8_t *` | `[ESP + 0x04]` | Pointer to 8-bit paletted source rectangular bitmap |
| `width` | `int32_t` | `[ESP + 0x08]` | Rectangle width in pixels |
| `height` | `int32_t` | `[ESP + 0x0C]` | Rectangle height in scanlines |
| `src_stride` | `int32_t` | `[ESP + 0x10]` | Source buffer pitch (byte stride between scanlines) |
| `dst` | `uint8_t *` | `[ESP + 0x14]` | Pointer to 24-bit RGB destination rectangular bitmap |
| `dst_stride` | `int32_t` | `[ESP + 0x18]` | Destination buffer pitch (byte stride between scanlines) |
| `palette` | `const uint8_t *` | `[ESP + 0x1C]` | Pointer to 256-entry (768-byte) RGB palette (3 bytes/color) |

---

## Functional Specification

1. **Height Guard**:
   If `height <= 0`, returns immediately without reading or modifying buffers.

2. **Stride Skip Calculation**:
   Computes trailing stride steps to reach the start of the next scanline:
   - `src_skip = src_stride - width;`
   - `dst_skip = dst_stride - width * 3;`

3. **Pixel Expansion Loop**:
   Iterates over `row` from `height` down to 1:
   - If `width > 0`:
     - Loops over `col` from `width` down to 1:
       - Reads 8-bit palette index: `color_idx = *src++;`
       - Indexes 3-byte RGB tuple from `palette[color_idx * 3]`.
       - Writes 3 bytes to `dst`:
         ```c
         dst[0] = palette[color_idx * 3 + 0];
         dst[1] = palette[color_idx * 3 + 1];
         dst[2] = palette[color_idx * 3 + 2];
         dst += 3;
         ```
   - Advances pointers to next scanline:
     ```c
     src += src_skip;
     dst += dst_skip;
     ```

4. **Integration Role**:
   Invoked by the 3D surface lightmap baking pipeline at RVA `0x63CD0` (VA `0x00463CD0`) to expand 8-bit texture assets into 24-bit RGB format before applying lightmap modulation and quantizing back to palette indices.
