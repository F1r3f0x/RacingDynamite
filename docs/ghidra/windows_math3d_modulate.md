# Windows 3D Math / Texture & Lightmap Modulation: Binary Analysis and Reconstruction Contract

## Behavioral review

The [C implementation](../../decomp/src/math3d.c) preserves a distinction
between the two input pitches. Texture pitch counts RGB pixels and lightmap
stride counts bytes. The [baker](../../decomp/src/graphics_resources.c)
passes 256 and 768 respectively. It clears the lightmap, optionally adds
lights, expands the palette, modulates and finally quantizes the result.
The first six arguments are unused. Lightmap origins are already fixed
point. The function shifts only the endpoints by 16 before subtraction.

Scaling a UV difference by the texture dimension before dividing by the
destination dimension matters. With unit vertical UV span and both heights
equal to three, rounding toward zero gives a vertical step of 65,536.
Dividing first can produce 65,535 and sample the previous row. An exact
period survives wrapping. Saturated white publishes 252 and then 255 in
each channel. The descriptor can overlap the output because the routine
caches its pitch and pixel pointer before entering the pixel loop.

The [comparison](../../tests/lightmap_modulate/contract.py) tracks all six
conversion results on normal returns, ordered reads and writes, argument
slots, x87 control and stack balance. It checks signed pitches, overlap,
selected faults, division exceptions, and a zero-period stall bounded to
4,096 instructions. The [native caller](../../tests/lightmap_rgb/caller.c)
bakes one unlit triangle with a fallback texture and checks RGB (22, 12, 9)
and the indexed image. The [review](../../tracking/behavior/0x64c00.json)
excludes exception recovery, arbitrary invalid periods, exact intermediate
register state and final scene rendering.

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_ModulateTextureLightmap`
- **Location**: RVA `0x64C00` (VA `0x00464C00`), 996 bytes.
- **FPO Record**: `(996, 19, 18, 5141)` (996 bytes, 19 local dwords, 18 parameters, packed FPO attributes 5141 (not a prologue byte count)).
- **Code Digest**: SHA-256 `8905f3599de2db5e15d980554b66214e4feee54bbf5933a267caac30e03703f2`.
- **Calling Convention**: `__cdecl` (18 parameters, caller stack cleanup of 72 bytes / `0x48`).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `unused1` | `int32_t` | `[ESP + 0x04]` | Unused legacy parameter from earlier rasterizer |
| `unused2` | `int32_t` | `[ESP + 0x08]` | Unused legacy parameter |
| `unused3` | `int32_t` | `[ESP + 0x0C]` | Unused legacy parameter |
| `unused4` | `int32_t` | `[ESP + 0x10]` | Unused legacy parameter |
| `unused5` | `int32_t` | `[ESP + 0x14]` | Unused legacy parameter |
| `unused6` | `int32_t` | `[ESP + 0x18]` | Unused legacy parameter |
| `lightmap_src` | `const uint8_t *` | `[ESP + 0x1C]` | Pointer to 24-bit RGB source lightmap buffer |
| `lightmap_u0` | `int32_t` | `[ESP + 0x20]` | Initial lightmap U coordinate in 16.16 fixed point |
| `lightmap_v0` | `int32_t` | `[ESP + 0x24]` | Initial lightmap V coordinate in 16.16 fixed point |
| `lightmap_u1` | `int32_t` | `[ESP + 0x28]` | Ending lightmap U coordinate in whole pixels |
| `lightmap_v1` | `int32_t` | `[ESP + 0x2C]` | Ending lightmap V coordinate in whole pixels |
| `lightmap_stride` | `int32_t` | `[ESP + 0x30]` | Lightmap buffer byte pitch (typically 768 / `0x300`) |
| `dst` | `uint8_t *` | `[ESP + 0x34]` | Pointer to 24-bit RGB destination modulated buffer |
| `width` | `int32_t` | `[ESP + 0x38]` | Modulated rectangle width in pixels |
| `height` | `int32_t` | `[ESP + 0x3C]` | Modulated rectangle height in scanlines |
| `dst_stride` | `int32_t` | `[ESP + 0x40]` | Destination buffer byte pitch |
| `uv_matrix` | `const TextureUVMatrix *` | `[ESP + 0x44]` | Pointer to polygon vertex texture UV coordinate matrix |
| `texture` | `const TextureSurface *` | `[ESP + 0x48]` | Pointer to 24-bit source texture descriptor |

---

## Data Structures

```c
#pragma pack(push, 8)
typedef struct TextureUVMatrix {
    float pad0[3];
    float u0;
    float v0;
    float pad1[3];
    float u1;
    float v1;
    float pad2[8];
    float u2;
    float v2;
} TextureUVMatrix;

typedef struct TextureSurface {
    int32_t unk0;
    int32_t width;
    int32_t height;
    int32_t unk0c;
    const uint8_t *pixels;
    int32_t pitch;
} TextureSurface;
#pragma pack(pop)
```

---

## Functional Specification (historical outline, refined below)

1. **Step Vector Computation**:
   Computes affine 16.16 fixed-point texture coordinate step vectors across the patch:
   $$\text{step\_u\_x} = \operatorname{trunc}\left( \frac{(u_1 - u_0) \cdot \text{tex\_width}}{\text{width}} \cdot 65536 \right)$$
   $$\text{step\_u\_y} = \operatorname{trunc}\left( \frac{(u_2 - u_0) \cdot \text{tex\_height}}{\text{height}} \cdot 65536 \right)$$
   $$\text{step\_v\_x} = \operatorname{trunc}\left( \frac{(v_1 - v_0) \cdot \text{tex\_width}}{\text{width}} \cdot 65536 \right)$$
   $$\text{step\_v\_y} = \operatorname{trunc}\left( \frac{(v_2 - v_0) \cdot \text{tex\_height}}{\text{height}} \cdot 65536 \right)$$
   And lightmap coordinate step vectors:
   $$\text{step\_light\_x} = \frac{(\text{lightmap\_u1} \ll 16) - \text{lightmap\_u0}}{\text{width}}$$
   $$\text{step\_light\_y} = \frac{(\text{lightmap\_v1} \ll 16) - \text{lightmap\_v0}}{\text{height}}$$

2. **Texture Wrapping Modulo**:
   Uses signed strict `>` comparisons, repeated subtraction for steps, and signed remainder followed by negative adjustment for starting coordinates. Equality with a period is retained; this is not conventional half-open modulo.

3. **Modulation Rasterization**:
   For each scanline row:
   - For each pixel:
     - Samples 24-bit RGB texel at $(\operatorname{trunc}(\text{tex\_u} / 65536), \operatorname{trunc}(\text{tex\_v} / 65536))$ using `texture->pitch`.
     - Samples 24-bit RGB lightmap at $(\operatorname{trunc}(\text{light\_u} / 65536), \operatorname{trunc}(\text{light\_v} / 65536))$ using `lightmap_stride`.
     - Multiplies channels with neutral-gray 128 scale factor (`>> 7`):
       $$\text{dst}[0] = \min\left(255, \frac{\text{tex}[0] \cdot \text{light}[0]}{128}\right)$$
       $$\text{dst}[1] = \min\left(255, \frac{\text{tex}[1] \cdot \text{light}[1]}{128}\right)$$
       $$\text{dst}[2] = \min\left(255, \frac{\text{tex}[2] \cdot \text{light}[2]}{128}\right)$$
     - Advances texture and lightmap coordinates, applying single-period wrapping if exceeding texture dimensions.
   - Advances destination buffer by `dst_stride`.

4. **Integration Role**:
   Called at RVA `0x647A9` inside master baking routine `0x63CD0` after `Math3d_ExpandPaletteToRGB` (RVA `0x65030`). Once modulated, the 24-bit RGB buffer is passed to `Math3d_QuantizeRGBToPalette` (RVA `0x64B80`) to produce the final 8-bit texture surface.


## Historical assembly comparison

The former `math3d.c` assembly version reproduced the entire 996-byte,
271-instruction extent at RVA `0x64C00` using named x86/x87 assembly operations.
The sole authenticated caller is VA `0x4647A9`; its 18 arguments and 72-byte
caller cleanup are retained, including six unused legacy arguments. The real
39-byte `_ftol` at VA `0x46950C` is supplied by the complete
`crt_float_to_integer.c` unit through its documented ST0/private EDX:EAX ABI.
There are no copied instruction arrays, replacement services, shortened extents,
new comparison ranges or compiler-profile changes.

The prior C emitted 976 bytes. Eight fresh complete-unit C trials with explicit
transient stores, cached descriptor fields, volatile reads and split blue-product
ordering emitted 974, 976 or 987 bytes; none matched. They also changed the
unrelated setup function's instruction body. The assembly exception preserves
observable read/store order, unchecked division, live x87 state and fault state.
It is not evidence that every possible C formulation has been exhausted.

The borrowed `Math3dModulateFrame` describes 76 local bytes, four saved registers,
the return address and all arguments in 168 bytes. Forty-two assertion groups
retain all 46 original check expressions, including descriptor and UV offsets.
No frame storage or additional buffer is allocated by the type. A complete-unit
assertion grouping experiment preserves all 17 other math instruction bodies;
four private immutable ApplyLight labels rename from `$T605..$T608` to
`$T651..$T654` at the same data offsets and with identical contents/references.
Existing ClearRGB, quantizer and palette-expansion layout assertions remain.

### Constant ownership

Six original FMUL instructions at VAs `0x464C32`, `0x464C5E`, `0x464C79`,
`0x464C94`, `0x464D98`, `0x464DAE` read the binary32 value 65536.0 at
VA `0x47AEF8`. The source now names this cell `g_math3dLightmapScale`, replacing
the compiler-private `$T639` correspondence at that same authenticated address.
VC4.2's `data_seg(".rdata$M")` emits its const-qualified four bytes as a readonly
contribution with no relocations. The other 32 `.rdata` bytes are exactly the
previous section prefix. Total readonly storage remains 36 bytes; no writable or
COMMON storage grows. A normal global declaration reordered other literals and
was rejected; `const_seg` was unsupported and was rejected. This source section
choice preserves existing constants but does not certify original link placement,
section ordering or final executable layout.

### Observable native behavior

Texture dimensions are stored as binary32 values; width and height denominators
remain live in extended x87 registers across actual `_ftol` calls. Height is
popped by the fourth floating division; width survives the first integer division
and is popped before the second. Setup reads and divisions occur before the
height guard. Zero dimensions and signed IDIV overflow remain unchecked.

Fixed-point sample coordinates truncate toward zero, including negatives. Steps
wrap with repeated strict `>` subtraction and negative additions; starting
coordinates use signed remainder where applicable. Equality is retained, and
per-pixel/per-row wrap performs a single strict subtraction. Zero or overflowed
periods can enter native fixed-point loops; no early guard or repair is added.

The descriptor pitch and pixel pointer are cached at their original points before
the height guard. Each pixel reads light R, texture R, light G, texture G, texture
B, light B before output. It publishes the low red byte, computes the blue
product, then conditionally overwrites red with 255; green and blue also publish
their low byte before saturation overwrites. The destination argument slot itself
advances by destination stride each row. These details matter for alias feedback
and partially completed writes on faults.

### Fresh component evidence

The original and source lanes execute only the complete modulation function and
real `_ftol`, with the source's readonly coefficient; there are no service models
or original-code fallback in the source lane. All 223 cases agree in ordered
memory operations, faults/exceptions, detected wrap-loop fixed points, final data,
stack and arguments, GPRs, flags, EIP and full physical x87 state. Results:
199 normal returns, 16 memory faults, five processor exceptions and three detected
identical cycle states. Independent finite arithmetic, live-buffer and ordered
pixel-store oracles each cover 195 cases / 2,137 pixels; destination-slot oracles
cover 158 cases. Cases include six x87 control words at four initial stack depths,
UV/stride/overlap combinations, channel saturation, readonly/guard destinations,
negative dimensions, zero/overflow divisions and nonfinite UV inputs.

Two direct witnesses distinguish prior C behavior: saturated white publishes six
output writes rather than three despite equal final bytes; overwriting an aliased
pixel-pointer descriptor produces a later prior-C fault while native cached
pointers continue. Five fault witnesses also show differing prior-C register
state. A proposed denominator-rounding counterexample was rejected: at width
16,777,217 both native and prior C retain extended precision and convert the
first result to 65,535. The evidence records this agreement, not a false defect.

Receipts, full object hashes and original instruction/caller/data inspections are
retained under `build/modulate-state-*`, `build/modulate-ftol-*`,
`build/modulate-c-corrections/`, `build/modulate-frame-candidates/` and each fresh
matching build directory. Component execution and relocation-aware function
matching do not establish native full-game acceptance or exact executable equality.
