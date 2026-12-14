# Windows 3D Math / Lightmap Buffer Clear: Binary Analysis and Reconstruction Contract

## Behavioral review

The clear writes 12 to each channel, including the ambient light used
when there are no light sources. An interrupted pixel can leave only its
first channel written. The comparison checks that partial result.

The [comparison](../../tests/lightmap_rgb/contract.py) checks ordered byte
accesses, signed dimensions, overlapping rows, negative strides and selected
faults. The [native caller](../../tests/lightmap_rgb/caller.c) bakes one
unlit triangle. The fallback texture uses palette entry 45, which the test
maps to RGB (240, 128, 96). Modulation gives (22, 12, 9), and the fixture
cube maps that color to image index 73. The [review](../../tracking/behavior/0x64ff0.json)
does not cover arbitrary meshes, scene lighting or display output.

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_ClearRGB`
- **Location**: RVA `0x64FF0` (VA `0x00464FF0`), 62 bytes.
- **FPO Record**: `(62, 0, 4, 777)` (62 bytes, 0 local dwords, 4 parameters, prolog length 777 / SEH flags).
- **Code Digest**: SHA-256 `ddcd486ce8b3829f1ee5cc0482c8a202ffe0c1022989631cf76001f7226f1801`.
- **Calling Convention**: `__cdecl` (4 parameters, caller stack cleanup).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `dst` | `uint8_t *` | `[ESP + 0x04]` | Pointer to 24-bit RGB rectangular destination buffer |
| `width` | `int32_t` | `[ESP + 0x08]` | Rectangle width in pixels |
| `height` | `int32_t` | `[ESP + 0x0C]` | Rectangle height in scanlines |
| `dst_stride` | `int32_t` | `[ESP + 0x10]` | Destination buffer pitch (byte stride between scanlines) |

---

## Functional Specification

1. **Height Guard**:
   If `height <= 0`, returns immediately without modifying memory.

2. **Stride Skip Calculation**:
   Computes trailing stride step to advance to the next scanline:
   - `dst_skip = dst_stride - width * 3;`

3. **RGB Fill Loop**:
   Iterates over `row` from `height` down to 1:
   - If `width > 0`:
     - Loops over `col` from `width` down to 1:
       - Sets all three RGB color channels to ambient constant `0x0C` (12):
         ```c
         dst[0] = 0x0C;
         dst[1] = 0x0C;
         dst[2] = 0x0C;
         dst += 3;
         ```
   - Advances destination pointer:
     ```c
     dst += dst_skip;
     ```

4. **Integration Role**:
   Invoked by the lightmap baking pipeline at RVA `0x63CD0` (VA `0x00463CD0`) to clear the 24-bit RGB lightmap buffer (`0x51FB70`) with ambient light intensity `(12, 12, 12)` before calculating and accumulating point light contributions across polygon faces.

## Historical complete-unit C refinement

The current C reconstruction uses signed row/column gates, explicit cursors and
an outer countdown `do/while`. This removes the extra guard emitted by the older
`for` form. The complete body is now 62 bytes, reduced from 66; 13 instruction or
operand bytes still differ. It remains unfinished, with no new match claim.
All original bytes participate in comparison. No assembly, padding, region split,
processor override, layout-assertion change or original instruction payload is used.

Fresh identity, instructions and caller evidence are retained in
`build/math-rgb-clear-loop-next-ghidra.json` and
`build/math-rgb-dependent-next-ghidra.json`. The actual clear call is at VA464643,
inside the lighting pipeline; the two other affected helpers are called at4647FB
(quantization) and4647A9 (modulation). The batch owns the existing math3d unit at
RVAs64FF0,64B80 and64C00. Only ClearRGB's C body changes. Compiler register
allocation also changes in the unedited quantization/modulation bodies, which
retain their complete124/976-byte extents and remain different. All15 other
functions, initialized data, relocations and COMMON extents are checked against
the pre-batch objects. The complete campaign retains every established match.

The original modulation instructions at464C32,464C5E,464C79,464C94,464D98 and464DAE
all multiply by the float at VA47AEF8. Its complete four bytes encode65536.0f and
agree with the existing compiled private constant `$T639`. This adds one verified
address correspondence. No new initialized data is introduced, and the batch
audit checks the private symbol's unique owner across complete production objects.
The operand targets and numeric initializer establish the correspondence; the
compiler's temporary-symbol number is not address evidence.

`build/math-rgb-component/ed96f95d96134dcd95c06d604317ad1d/result.json` records379
component pairs and642 checks. Of these,195 compare the current complete ClearRGB
entry directly with the authenticated original, including negative/zero/positive
widths and heights, negative/overlapping/padded strides, untouched bytes, ordered
stores, no-access early returns and ten partial-fault pairs. An independent integer
buffer oracle also checks ordinary clear outputs. The two unedited helpers are
compared against their complete pre-batch compiled entries; these checks establish
retention, not original instruction equality. Quantization includes overlapping
source/destination buffers and an independent palette-index oracle. Modulation
uses real source-built ftol code, four masked rounding modes, multiple dimensions
and exact UV fractions; constant-UV outputs also pass an independent integer oracle.
Compiled entries cannot enter original executable code. These are component
emulation checks, not native full-game or executable-layout certification.

The retained source follows166 complete-unit loop/declaration/placement trials,
recorded in `build/math-rgb-clear-loop-trials-next.json`,
`build/math-rgb-clear-alias-trials-next.json`,
`build/math-rgb-clear-placement-trials-next.json`,
`build/math-rgb-clear-load-order-trials-next.json` and
`build/math-rgb-clear-declaration-trials-next.json`. None produced a complete match;
register allocation and load scheduling remain unresolved. No comparison is weakened
to accept the remaining13 bytes.


## Current complete62-byte register reconstruction

Fresh identity-first read-only evidence is `build/rgb-clear-register-ghidra.json`
and its log. It authenticates the target SHA256 above, all28 instructions of the
complete62-byte leaf and the sole recorded caller at464643. Raw authenticated
caller windows include all four argument setup positions. No parent pipeline
body or original data is modified. No extra callee/global correspondence is needed.

The current prior C object from commita27be76 retains13 register/load differences:
its cursor is EDI and width ECX, while native uses ECX and EDI. Native also reads
stride, width and destination in that order after the positive-height gate.
Five fresh guarded-buffer/stride-argument fixtures reproduce concrete prior-C
register differences at identical faults, with equal partial buffer data. The
native cursor advances and column counter decrements between the first and later
two byte stores; a partial fault exposes that state. Historical225 C trials remain
failed diagnostics, not a behavior certificate and are not repeated as success.

The documented assembly exception retains the public four-argument cdecl signature,
signed height/width gates, wrapped32-bit arithmetic, row countdown and exact three
byte-store order. It emits the complete matching62-byte COMDAT, with no relocations,
helper models in production, instruction byte directives, padding or range trimming.
A typed32-byte borrowed stack view describes saved EDI/ESI/EBX, return address and
four parameters; it allocates no storage. Grouped assertions validate all field
positions, pointer/word widths and total size.

The first bare assembly candidate changed compiler allocation in four unedited
helpers. Twelve complete-unit frame/assertion candidates in
`build/rgb-clear-frame-candidates/result.json` identify a layout declaration grouping
that preserves all17 other complete code/reference tuples, including the private
constant names. The final combined parameter-offset assertion keeps every checked
field and preserves that result. The source grouping is a pinned-compiler stability
constraint, not a claim about historical declarations. No dummy local, emitted
storage, changed profile or weakened comparison is used to stabilize those bodies.
All runtime data, relocations, COMMON definitions and headers are unchanged.

Fresh component execution compares the actual compiled leaf with the authenticated
original at its verified placement, erases all other original code in the source
lane and restricts execution to the complete62-byte body. There are412 cases,
including71 faults,341 ordinary returns/independent whole-buffer oracles and181
no-buffer-access oracles. Ordered CPU reads/writes, faults, complete fixture data,
stack, GPR/EFLAGS/EIP and physical x87 state agree. Tests cover signed/nonpositive
and extreme dimensions, padded/overlapping/negative strides, misalignment, partial
stores, readonly/guarded buffers and stack parameters, flags, six x87 controls and
four physical stack depths. There are no service/callee models or original-code
fallbacks. Each fresh receipt binds the current manifest, source object and probe.
This is bounded component execution, not native full-lightmap/game acceptance or
proof of executable linking/layout/equality.

Full and actual-index audits protect all509 established matches,98 other runtime
units and17 other math bodies/references. This leaf adds62 matched code bytes; the
authoritative database and both dashboards are regenerated together. The existing
code-region blocker, differing dependent lightmap routines and eleven unresolved
production-link symbols remain unfinished.
