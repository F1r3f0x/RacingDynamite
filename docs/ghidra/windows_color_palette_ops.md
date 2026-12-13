# Windows Authentic Color: Palette Stepping and Cross-Fade Blending Routines

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains two palette processing routines in `.text` immediately following the 3D vector and math utility functions:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Color_StepPalette` | `0x46480` / `0x00446480` | 109 bytes | `(109, 2, 4, 5133)` | `8df9169fc81e19ac5b9f69227d90cc22ef17bd95de95e5c18ba08d48dd31c231` |
| `Color_BlendPalette` | `0x464F0` / `0x004464F0` | 109 bytes | `(109, 0, 4, 5124)` | `f5ca362924bdd66f8c9803bd4313dc4b8ae1f47e69f7a2e73ff42b369ca3d200` |

Both routines use standard `cdecl` calling convention and operate on 768-byte palette buffers (256 RGB triplets).

## 2. Disassembly & Algorithmic Breakdown

### 2.1 `Color_StepPalette` (`0x00446480`)

Signature:
```c
void Color_StepPalette(const uint8_t *cur, const uint8_t *target, uint8_t *dst, int32_t step);
```

Stack allocation and registers:
- `sub esp, 8`: 2 dwords (8 bytes) of local storage
- `push ebx`, `push esi`, `push edi`, `push ebp`
- Loop counter `esi` runs from 0 to 768 (`0x300` bytes).

For each byte index `i` (0 .. 767):
1. `c = cur[i]`, `t = target[i]`
2. `diff = abs(c - t)` via `cdq; xor eax, edx; sub eax, edx`
3. If `diff <= step`:
   - `dst[i] = t` (the channel has converged to target)
4. Else:
   - If `t < c`: `dst[i] = (uint8_t)(c - step)`
   - Else: `dst[i] = (uint8_t)(c + step)`

This provides smooth, linear per-channel fading with clamping at the target value.

### 2.2 `Color_BlendPalette` (`0x004464F0`)

Signature:
```c
void Color_BlendPalette(const uint8_t *src, const uint8_t *target, uint8_t *dst, int32_t factor);
```

Registers and fast-path:
- Parameter `factor` at `[esp + 0x20]`.
- If `factor >= 256` (`0x100`):
  - Fast-path loop copies all 768 bytes from `target` directly to `dst`.
- Else (`factor < 256`):
  - Fixed-point linear interpolation across all 768 bytes:
    $$\Delta = (\text{target}[i] - \text{src}[i]) \times \text{factor}$$
    $$\text{dst}[i] = \text{src}[i] + \left\lfloor \frac{\Delta}{256} \right\rfloor$$
  - In x86, signed division by 256 uses `cdq; and edx, 0xff; add eax, edx` and adds the high byte `ah` to `src[i]`. In C89, this is equivalent to integer truncation `src[i] + (diff / 256)`.

## 3. Callers & Usage

`Color_BlendPalette` is called at multiple locations during race rendering and scene transitions:
- `0x0040348E` (RVA `0x348E`): Palette cross-fade calculation
- `0x004034DE` (RVA `0x34DE`): Palette cross-fade calculation
- `0x00403533` (RVA `0x3533`): Palette cross-fade calculation

Followed immediately by palette commit helper `0x00456C40`.

## 4. Verification Plan

1. Integrate declarations into `decomp/include/color.h`.
2. Implement readable C89 functions in `decomp/src/color.c`.
3. Export symbols in `tools/build_decomp.py` (`COLOR_EXPORTS`) and `tools/verify_matching.py`.
4. Extend `tools/verify_color.py` with 30+ differential Unicorn emulation trials per routine against authentic `IGN_WIN.EXE`:
   - `Color_StepPalette`: step sizes 0, 1, 5, 255, 300; convergent, divergent, identical palettes.
   - `Color_BlendPalette`: factors 0, 1, 128, 255, 256, 300, negative factors; source/target edge palettes (all 0, all 255, random).
5. Synchronize `database/decomp.db` and commit.
