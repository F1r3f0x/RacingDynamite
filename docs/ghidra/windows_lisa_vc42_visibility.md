# Windows LISA visibility collector: guarded VC4.2 recovery

Owner `lisa`; complete production TU `decomp/src/lisa3d.c`. This batch affects
`Lisa_CollectVisibleObjects`, RVA `0x48e70`, 1531 bytes at VA
`00448e70..0044946a`, authenticated SHA-256
`b6de6aa33de45addd6d77982cee15730a5d849cbc30545a49a452e86846f575e`.
The target Windows PE SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No extents, hashes, ownership or layout assertions were changed.

The separate project-local Ghidra session reported this target with
`get_program_info` before successfully disassembling the collector and returning
its caller xref at `00446727`. Authenticated PE disassembly independently shows
the scene testing camera option `+3ch`, conditionally calling the collector, then
reloading the camera at `0044672c`. The existing source caller retains this flow.

## Original arithmetic

For nonzero grid size, `00448e92..00448ef3` loads camera yaw as binary64 and
multiplies by the positive rotation constant. Integer size/3 is loaded with
`FILD`, then `FLD ST(1); FCOS; FMUL ST(1)` forms the forward-Z conversion.
The original yaw and signed third remain on the x87 stack across `_ftol` and
the following camera-Z `_ftol`. `FXCH ST(1); FSIN` precedes integer row-index
work; `FMULP ST(1)` then consumes the retained third for forward-X conversion.
Camera X is loaded and converted next. The source now names those instructions
and retains their live stack; no C eight-byte temporary substitutes for yaw.
Original signed divisions, wrapped index calculations and grid traversal remain C.

For zero size, `0044906a..004490bd` scales pitch and yaw separately by 0.01
and converts each with `_ftol`. The integer pitch*36 calculation occurs between
the yaw multiply and conversion. Camera Z is loaded before combining yaw into
the index. Camera X is loaded at `004490a2`, before the visibility-offset and
row-template reads, and is converted only after the row-stride multiplication.
The source preserves that early load and delayed conversion instead of storing
camera X in a C `long double`.

The culling loop at `00449315..00449338` loads signed object X/Y/Z with
`FILD m32`, subtracts the corresponding binary64 camera coordinate with `FSUB`,
then calls `_ftol` separately. Object offsets are `0ch`, `10h`, `14h`; camera
offsets are `0`, `8`, `10h`, consistent with existing checked types. No rounded
C intermediate appears between load, subtraction and conversion.

All conversions use the pinned helper at VA `0046950c`, consuming ST(0) and
returning signed64 EDX:EAX while preserving lower x87 values; callers use EAX.
The original branches drain their retained stack before collection traversal.
Neither the control word nor the original NaN/invalid-operation behavior is
replaced by a C range check or a modern trigonometric library call.

Authenticated typed binary64 operands:

| VA | Little-endian bytes | Value |
| --- | --- | --- |
| `0047ae40` | `7b14ae47e17a843f` | `0.01` |
| `0047ae48` | `0662b70371985c3f` | `0.0017453292519943333` |

This assembly exception follows the original math instructions: VC4.2 uses an
eight-byte C `long double`, so the former GNU builtin/expression representation
cannot preserve the extended stack across conversions. Integer control flow,
unchecked grid/table access, linked-object collection, publication order, actual
matrix child call, radius/depth calculations and the original horizontal OR
clip condition remain in C. There is no copied instruction blob or prologue.

## Current validation limits

Focused comparison compiles the complete production TU with the pinned compiler.
The unchanged precision assertion still blocks compilation; the three existing
prototype warnings remain. No current COFF match or runtime acceptance is claimed.
The old scene-visibility behavioral evidence remains historical, not a byte receipt.

Only perspective gradients and perspective rows still require precision recovery.
After they are recovered, inspect actual complete-TU COFF and address mappings
before claiming this collector matches. Production linking and executable equality
remain unfinished.
