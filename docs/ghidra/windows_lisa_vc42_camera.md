# Windows LISA camera orientation: guarded VC4.2 recovery

## Pure C orientation at RVA `0x48990`

The [review](../../tracking/behavior/0x48990.json) supersedes the historical
assembly and build limitations below for this function. Scene option zero
enables the update. If X and Z both truncate to zero, the camera retains
its previous yaw. Fractional displacement still affects pitch. For example,
with position (3.5, 13.25, −4.5) and target (3, 12, −4), pitch becomes 547
tenths and yaw stays unchanged. The signed roll always replaces the old roll.

The [comparison](../../tests/lisa_orientation/run.py) checks the scene call,
camera bytes and write order under two x87 precision settings. Plain double
assignments first differed on axis stores, where VC4.2 wrote the high word
first. Explicit word stores preserve the original low word first.
The [native scene control](../../tests/lisa_orientation/caller.c) isolates
the orientation pass. Neither fixture establishes frame output, exceptional
floating-point behavior or accuracy for every angle boundary.

## Historical scope and authenticated evidence

Owner: `lisa`, complete production translation unit `decomp/src/lisa3d.c`.
This batch changes `Lisa_UpdateCameraOrientation`, RVA `0x48990`, the
657-byte range VA `00448990..00448c20` inclusive. Its authenticated SHA-256 is
`39663d233dd00f447bd01d86be11b44c36e14ff8e54a2e7367c9a25e9dd5bd17`.
The target is the Windows PE with SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No range, layout assertion or target byte was changed.

The separate project-local Ghidra session reported that target via
`get_program_info` before `disassemble_function` and `get_function_xrefs`.
Authenticated PE disassembly independently established the instructions below.
Ghidra identifies the caller at `00446716` in `Lisa_RenderScene`; the PE has
`MOV EAX,[0063c5f0]` at `0044670a`, tests camera option `+38h`, conditionally
calls `00448990`, then reloads the camera pointer at `0044671b`. The production
caller retains that conditional call and reload. These observations establish
the existing owner and call boundary, not a new private calling convention.

## Arithmetic recovery

At `0044899d..004489dd`, the original loads signed target X, subtracts camera
double X, duplicates the extended result and calls `_ftol` at `0046950c`.
It then negates target Y with 32-bit wrapping, loads that signed value, adds
camera double Y and calls `_ftol`. Target Z minus camera double Z is duplicated
for another `_ftol`. Both unrounded X and Z remain on the x87 stack. Z is
squared, then X is squared after `FXCH`; `FADDP; FSQRT; FSTP m32` creates the
horizontal-distance bits used by the existing signed/absolute bit tests.
The source now names those operations directly rather than narrowing their
intermediate values to the VC4.2 eight-byte `long double` representation.

Each non-axis angle branch begins with `FLD1`, computes its observed ratio,
then uses `FXCH ST(1); FPATAN; FMUL m64`, optional `FADD m64`, and `_ftol`.
The pitch-positive branch uses `FILD y; FDIV horizontal`. Pitch-negative uses
wrapped negative Y and `FDIVR horizontal`. Yaw branches use paired signed
`FILD` operations and `FDIVP`, respectively X/Z, wrapped-negative-Z/X, X/Z,
and Z/wrapped-negative-X. Their offsets are respectively none, 900, 1800,
and 2700. Each converted signed 32-bit result becomes a camera double; the
axis bit stores and final signed target-roll conversion remain in C.
The apparently redundant zero-pitch test in the original does not justify
changing the established axis conditions.

The memory constants, read from the authenticated image, are:

| VA | Little-endian bytes | Double value |
| --- | --- | --- |
| `0047ae20` | `30597e90a9e78140` | `572.957795130822` |
| `0047ae28` | `000000000018a540` | `2700.0` |
| `0047ae30` | `0000000000208c40` | `900.0` |
| `0047ae38` | `0000000000209c40` | `1800.0` |

These typed C constants are arithmetic operands, not copied instructions.
The original instructions justify this assembly exception: direct x87 stack
retention, `FPATAN`, and the existing `_ftol` ST(0)/EDX:EAX ABI cannot be
represented by the prior GNU builtin expressions with VC4.2 `long double`.
Control flow, camera ownership, integer wrapping and stores remain typed C.
Existing field assertions remain; local assertions also bind position,
rotation and target-roll offsets used by this calculation.

## Validation and unfinished work

The focused comparison builds the complete production translation unit with
the pinned compiler. It remains **blocked** by the unchanged
`Lisa_PerspectiveExtendedPrecision` negative-size assertion; the compiler
also reports the three pre-existing prototype warnings. No function object
or instruction match is claimed. Do not compile an extracted version or
disable the assertion to obtain a receipt.

Eight other functions still use the guarded precision representation:
perspective gradients/rows, visibility matrix/collection, and four ordinary
or panorama vertex-transform functions. They require their own original
instruction and caller review. Once they are recovered, inspect actual
complete-TU COFF instructions, constant operands, relocations and register
allocation before claiming this function matches. The historical scene
pipeline behavioral receipts are not current byte-comparison evidence.

Production linking, original executable layout and source-to-image equality
remain unfinished. This is partial source recovery only.
