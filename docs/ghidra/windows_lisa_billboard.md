# Windows scene billboard emitters

The assembly exceptions and byte-layout qualifications below are historical.
Both complete producers now have C [behavioral contracts and explicit
limits](../ports/lisa-billboards.md), including native FP outcomes and the ratio
spill boundary. Consult `python tools/port_status.py` for qualified live status.

Target `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with image base `0x00400000`. The FPO extents for the two scene dispatch
targets are:

| RVA | VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| `0x4D0F0` | `0x0044D0F0` | 318 | `e1e5d0dd509422ac6e0f6a47f812c2fbdebc6508e001ef0be03e0b4cde8dd828` |
| `0x4D230` | `0x0044D230` | 355 | `7cb57d5d7bf2b8ed3d5398de5cd72849b8395d8c2fa34e265dde48a7032703ba` |

Ghidra identifies the functions as `Lisa_DrawBillboard_Op07` and
`Lisa_DrawBillboard_Op08`; each calls the original `__ftol` three times and is
selected through the original scene table, rather than a direct call. Both
advance a 36-byte polygon record even when vertex depth is at most 200. Above
that threshold, they emit an opcode 7 packet of 68 bytes, publish its cursor,
and link the command into the depth bucket. Their input rectangle arithmetic
uses wrapping integer sums and signed division. Bucket selection converts
`depth * 2.8` via the original 64-bit integer conversion, shifts the low word,
applies the object's conditional bias and upper clamp, and preserves the
original behavior for negative indices outside the guarded branch.

The first emitter uses unmasked projected coordinates, the active track shade
pointer at `0x0063B5F0`, and `4.0 / depth` for both extents. The second masks
the low eight coordinate bits, uses the race-owned transparency pointer at
`0x0063C5F4`, and scales extents from the camera's projection-scale-y field.
Its original x87 constants are single-precision bits `0x3b81848e` and
double-precision bits `0x3f73be5a4707089e`. The focused menu fixture models the
race-owned pointer because it does not link `race.c`; the executable uses the
actual pointer owner and its existing initializer.

The scene contract compares 1,020 original/production executions per routine,
including depth threshold and bucket cases, sign and conversion edges, multiple
camera scales, object bias, aliased input/packet memory, ordered writes, stack,
and preserved registers. Comparisons use the 53-bit x87 precision initialized by
the provisional startup bridge. Other x87 precision and rounding modes, status
flags, arbitrary invalid memory, complete native rendering and gameplay are not
established by this component evidence.

### Billboard scale operands

| Emitter instruction VA | Original x87 operand | Read-only VA | Stored bits |
| --- | --- | --- | --- |
| `0x0044D187` | `fld m32real` | `0x0047AEA4` | `0x40800000` |
| `0x0044D1BB`, `0x0044D319` | `fmul m64real` | `0x0047AEA8` | `0x4006666666666666` |
| `0x0044D2C6` | `fld m32real` | `0x0047AEB0` | `0x3B81848E` |
| `0x0044D2F1` | `fmul m64real` | `0x0047AEB8` | `0x3F73BE5A4707089E` |

VC++ 4.2 promoted the two single-precision literals to double-precision
memory operands in the original source reconstruction. The function-local
read-only floats now retain their authenticated four-byte representations.
Each has one COFF relocation in its owning emitter. The two double-precision
operands still use compiler-private literal storage. The original operand VAs
establish correspondence independently of the current linked placement.
The complete candidate bodies still occupy 326 and 368 bytes respectively.

## Complete pinned producers (2026-11-20)

The active source baseline has987 relocation-aware function matches,112
source differences and zero blockers; compiler-provided runtime functions are
outside those totals. This batch owns only the existing LISA emitters at
RVAs4D0F0/4D230 and their shared readonly depth operand. A fresh identity-first,
discard-only Ghidra session reads both complete original bodies, the12-byte
4.0/depth-factor span and both handler-table references. The authenticated target
hash remains the one above. Evidence responses are retained in
`/tmp/ignition-billboard-evidence.json` (SHA256
0f5b930f0e1800b202bbd6adf96f9f53c5c8896476cabe7efed02110dee62f3e).
The native scene handler table selects the entries at49C8FC and49C900; these
are indirect dispatch targets rather than direct-call entries.

The complete C owner emits326/368 bytes with a different register, x87 and live
packet-read/write schedule. The symbolic assembly exceptions reproduce both
native complete bodies:318 and355 bytes. Local size optimization selects the
original implicit-one SAR encoding and is reset after each function. The first
emitter retains its actual scheduler NOPs at44D1D5/44D1FD; no extra padding,
original instruction arrays, emit directives, clipped extents or alternate
compiler is used. Both functions call the real ftol provider three times.

The first emitter preserves the input vertex depth on the x87 stack across both
extent conversions. Its scale is4.0/depth, with the native multiply/FXCH/convert
order and no extra binary64 spills. The second retains camera scale on the x87
stack, consumes the original binary32 width factor, then the binary64 height
factor before rereading vertex depth for bucket selection. Live operand loads,
low32 conversion results, wrapping integer rectangle arithmetic, signed-word
object option and conditional negative-depth bias remain in original order.
Both publish the advanced polygon even when depth is at most200. Neither adds
bounds checks, null checks, clamps outside the native branches or validation of
negative unguarded bucket indices.

The shared depth constant is one ordinary readonly C double initialized to2.8,
with an evidenced correspondence to47AEA8; both actual FMUL relocations target
that same definition. The existing function-local float constants stay intact.
The second emitter's named readonly height double is initialized to
0.004820206304829848 (bits3F73BE5A4707089E), replacing its compiler-private literal
identity at47AEB8. No new numeric value or guessed allocation boundary is added.
The private24-byte frame view asserts the four saves, depth offset16 and caller
return offset20; the second emitter retains its unused reserved DWORD. Existing
camera/object/packet declarations and every earlier assertion remain present.

The complete-owner candidate comparison retains all86 prior LISA matches and
adds these two, leaving17 LISA differences. Focused production comparisons must
also agree before workflow adoption. Complete code/data and default-library
production linking, the source regression gate, tests and export audits remain
required. These are relocation-aware object matches; original absolute layout,
whole-executable equality and native game acceptance remain unfinished. The
historical behavioral fixture described above is separate prior evidence and is
not being reused as a current native acceptance receipt.

## Billboard FPO metadata

The code-matching baseline is commit `dec9a360`, with 989 source function matches,
110 differences and no blockers. Its two naked-function compiler FPO records have
the correct extents but zero local/prologue/register fields. This follow-up owns
the same two billboard RVAs and extends the existing LISA scene-packet frame
checker; the five earlier line/point frame recipes remain mandatory.

A fresh identity-first Ghidra session authenticates both complete bodies and their
scene-table references without saving analysis changes. Responses are retained in
`/tmp/ignition-billboard-fpo-evidence.json`, SHA-256
`0f5b930f0e1800b202bbd6adf96f9f53c5c8896476cabe7efed02110dee62f3e`.
The original FPO payload is a file-only debug overlay, rather than mapped Ghidra
memory. Its two records are at file offsets `0xDCED0` and `0xDCEE0`, within the
authenticated FPO payload beginning at `0xDB910`.

Both prologues reserve four bytes, save EBX/ESI/EDI, load the canonical polygon
pointer into ESI, then save EBP. The last save ends at byte 13. The following
instruction loads the canonical vertex pointer into EBP, proving its general
register use outside the prologue. Both epilogues advance the polygon by 36 bytes,
restore EBP/EDI, publish through the canonical polygon pointer, restore ESI/EBX,
release four bytes and return. The checker requires the complete native extent,
these exact frame operations and a single RET. Full relocation-aware body equality
is required separately before any metadata binding.

| RVA | Complete bytes | Local DWORDs | Argument DWORDs | Prologue bytes | Saved registers | Uses EBP |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `0x4D0F0` | 318 | 1 | 0 | 13 | 4 | yes |
| `0x4D230` | 355 | 1 | 0 | 13 | 4 | yes |

The packed flags are derived as `13 | (4 << 8) | (1 << 12)`, or `0x140D`.
Every field must agree with the original structured FPO record. The second
function retains its reserved local word even though it never reads it.

On a link-only object copy, the binder replaces only the verified compiler
`.debug$F` placeholders. Both unchanged DIR32NB relocations still name the actual
function entries. Code/data payloads, symbols, relocation records, section flags,
and all earlier frame recipes remain intact. The final PE overlay must agree with
the actual link copies. Completion, the actual-index gate and both production
links require the complete seven-function frame proof.

Negative tests cover altered frame operations and canonical roots, incomplete or
changed complete bodies, conflicting native FPO fields, partial frame sets,
unqualified field values and altered compiler placeholder flags/relocations.
The binding test permits only local-count/flag bytes to change. This reconstructs
two semantic debug records; it does not establish original absolute entry RVAs,
whole-executable equality or native game acceptance.
