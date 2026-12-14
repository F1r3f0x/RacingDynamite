# Windows 3D Math / Inverse Palette Quantization: Binary Analysis and Reconstruction Contract

## Behavioral review

The quantizer reads green before red, then blue. The comparison walks
all 32,768 RGB555 indices with nonzero low bits in the input set. After
each row, even for zero width, it advances the incoming source and
destination argument slots by their byte strides.

The [comparison](../../tests/lightmap_rgb/contract.py) checks ordered byte
accesses, signed dimensions, overlapping rows, negative strides and selected
faults. The [native caller](../../tests/lightmap_rgb/caller.c) bakes one
unlit triangle. The fallback texture uses palette entry 45, which the test
maps to RGB (240, 128, 96). Modulation gives (22, 12, 9), and the fixture
cube maps that color to image index 73. The [review](../../tracking/behavior/0x64b80.json)
does not cover arbitrary meshes, scene lighting or display output.

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_QuantizeRGBToPalette`
- **Location**: RVA `0x64B80` (VA `0x00464B80`), 122 bytes.
- **FPO Record**: `(122, 1, 7, 5133)` (122 bytes, 1 local dword, 7 parameters, prolog length 5133 / SEH flags).
- **Code Digest**: SHA-256 `19f3cb8e0d6e8a6762c6c9fa8de35d30bea5cac0352377cada610e80181e1b49`.
- **Calling Convention**: `__cdecl` (7 parameters, caller stack cleanup).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `src` | `const uint8_t *` | `[ESP + 0x04]` | Pointer to 24-bit RGB rectangular source buffer |
| `width` | `int32_t` | `[ESP + 0x08]` | Rectangle width in pixels |
| `height` | `int32_t` | `[ESP + 0x0C]` | Rectangle height in scanlines |
| `src_stride` | `int32_t` | `[ESP + 0x10]` | Source buffer pitch (byte stride between scanlines) |
| `dst` | `uint8_t *` | `[ESP + 0x14]` | Pointer to 8-bit paletted rectangular destination buffer |
| `dst_stride` | `int32_t` | `[ESP + 0x18]` | Destination buffer pitch (byte stride between scanlines) |
| `table_32k` | `const uint8_t *` | `[ESP + 0x1C]` | Pointer to 32,768-byte 15-bit (5:5:5) inverse palette table |

---

## Functional Specification

1. **Height Guard**:
   If `height <= 0`, returns immediately without modifying buffers.

2. **Inverse Palette 15-Bit Indexing**:
   Each 24-bit RGB source pixel consists of three bytes: `src[0]` (Red), `src[1]` (Green), `src[2]` (Blue).
   The top 5 bits of each channel are extracted to form a 15-bit table index:
   ```c
   uint32_t red = (uint32_t)src_pix[0] & 0xF8;
   uint32_t green = (uint32_t)src_pix[1] & 0xF8;
   uint32_t blue = (uint32_t)src_pix[2] >> 3;
   uint32_t index = (((red << 5) + green) * 4) + blue;
   *dst_pix++ = table_32k[index];
   ```
   Mathematically, this corresponds to:
   $$\text{index} = (\text{Red}_{5} \ll 10) \mid (\text{Green}_{5} \ll 5) \mid \text{Blue}_{5}$$

3. **Scanline Stride Advancement**:
   For each scanline from `height` down to 1:
   - Processes `width` pixels using source pointer `src_pix` and destination pointer `dst_pix`.
   - Advances row base pointers by full scanline pitch:
     ```c
     src += src_stride;
     dst += dst_stride;
     ```

4. **Integration Role**:
   Invoked by the lightmap baking pipeline at RVA `0x63CD0` (VA `0x00463CD0`) as the final stage of baking. Once the 24-bit RGB source texture is modulated with the baked lightmap buffer, this routine quantizes the resulting 24-bit RGB pixels down to 8-bit palette indices using `DAT_0051FE48` (the precomputed inverse color lookup table) before storing the final texture surface into memory.
