# Scalar x87 assembly exceptions: RVA 0x46330 and 0x46390

This is the historical assembly-adoption receipt. The subsequent
[scalar C recovery](windows_scalar_c_recovery.md) replaces RVAs46330/46390 with matching
ordinary C in the complete existing owner, preserving numeric backing and native
frame fields. Its controlled C/C++ and definition-order results supersede the
earlier finite compiler exclusions as a claim of necessity. Both prior assembly
references remain recoverable through Git; historical language is still unknown.

The authenticated Windows target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete original extents are:

| Routine | RVA | Bytes | SHA256 |
| --- | --- | ---: | --- |
| Math_NormalizeAngleRadians | 46330 | 93 | 9128cd5fe1e206f6c46d383539a2937a9a8de90ced8a94e33e147583576ad83e |
| Math_WrapRange | 46390 | 113 | ed8a35d7e7a37ebc74cb672c06c30d71549ced0825e3e1f7721c2c9d21a8b578 |

`build/scalar-x87-exceptions-next-ghidra.json` retains fresh program identity,
metadata, complete instructions, decompilation and callers. Radians callers are
VA41D95F/41DA67 in car mesh unpacking,423145 in collision resolution, and
445CDA/445D18/445D57 in the matrix/angle consumer at445C10. Range-wrapper calls
are VA4233D7/423490 in collision resolution and43EE5D/43EE88 in wrong-way heading.
All calls and complete routine extents are independently authenticated from the
original image. Ownership stays in the complete `scalar_math.c` production unit;
the original source filename remains unknown. Default pinned flags are unchanged.

## Why assembly is required here

The C refinements and limitations are documented in
[the unordered-gate investigation](windows_scalar_nan_gate_matching.md) and
[the preceding scalar refinement](windows_scalar_wrap_refinement_matching.md).
`build/radians-trials-next.json` retains named-constant, subtract-negative,
goto and expanded-while complete-TU compiler experiments. These do not recover
the original radians negative-loop scheduling. The ordinary compound-add C
form emits95 bytes with an extra x87 constant load; the original93-byte form
adds from numeric storage and duplicates the extended accumulator for comparison.
A named volatile constant changes comparison scheduling as well.

The range wrapper's ordered C comparisons miss the original unordered entry:
finite1 with NaN range must subtract once and return NaN. Early-return and nested
do-loop variants either retain the wrong gate or spill the accumulator on each
iteration. The last validated199-byte C form recovers tested masked behavior
using integer binary64 classification, but differs in gate/trap scheduling and
negative-loop operand order. Its evidence and source remain in Git and retained
build receipts; it is not relabeled as a previous byte match.

Two explicitly documented assembly exceptions now express the x87 contract.
They use mnemonic instructions, symbolic numeric objects, C argument signatures
and local semantic loop labels. There are no instruction blobs, emitted byte
arrays, original-address literals in production instructions, hidden callees,
padding, range slicing or comparison exemptions. Naked declarations preserve
the original stack-relative cdecl ABI and prevent compiler-generated spills or
prologues from replacing the stated hardware behavior. Existing scalar width
assertions remain. The degrees normalizer, sign routines and compiler profile
retain their existing C implementations and established matching scope.

## Stack and floating semantics

Radians checks ordered negativity, accumulates additions in extended x87 state,
spills only after that loop, then performs positive subtraction normalization.
Both loops compare duplicates of their live accumulator. NaNs bypass arithmetic
and return through the original load; some infinite inputs do not terminate.

The range wrapper retains the original redundant negative test and its floating
side effects. Its negative loop holds range and accumulator in the original
operand order and returns directly, preserving the tiny-negative positive-range
endpoint. The positive gate enters on equality or unordered and exits only for
ordered range greater than value. Its positive subtraction loop compares before
the final spill. Signed zero, signaling/quiet NaN payload/sign behavior, status
updates and argument-slot stores follow the actual x87 sequence.

These are full complete93/113-byte function comparisons with authenticated data
relocations, never prefix or semantic-only matching claims. A function relocation
match does not establish final symbol placement or whole-executable equality.

## Numeric objects and remaining layout work

The six existing public numeric objects keep their values and actual COFF offsets
0..47. Two named readonly doubles replace formerly private referenced literals:
`g_mathWrapBoundary` at object offset48 maps to original VA47ADA8 (+0), and
`g_mathRadiansPeriod` at56 maps to VA47ADA0 (6.2831853071796). The addresses come
from original FCOM/FADD/FSUB operands; exact numeric initializers authenticate
all eight bytes of each object. No writable alias or duplicated live backing is
introduced for the same original cell.

The degrees constant remains a private360.0 literal: actual `$T277` at offset72
maps to original VA47AD90. It replaces the previous `$T286` spelling; old private
zero/period correspondences are retired. All three unchanged scalar bodies retain
their complete code and numeric target references. No private names involved here
collide with any of the other71 production units.

VC42 also retains **unreferenced** private `$T267`, an eight-byte +0 at offset64.
It is not padding and receives no guessed original address. The readonly section
is therefore80 bytes versus the preceding72, retaining all compiler output.
Final data-section ordering/dead-data handling remains unfinished layout work.
Putting new constant declarations before the degrees routine changes its code
generation; that trial was rejected. The final declarations follow its unchanged
C body so that its established full match survives. No linker layout assertion
is removed or weakened.

## Fresh behavioral evidence

`build/scalar-x87-component/bec7fef8ec6f49f0aad6771e44869aef/result.json` retains
8208 paired cases/39816 checks:1971 radians and6237 range-wrapper pairs. Complete
original and source bodies use actual compiled numeric sections/symbol offsets.
Active x87 encodings, full status/tag/control words, argument words and writes,
stack/nonvolatile ABI, EAX and EFLAGS agree. The nine masked control words are
007F/027F/037F/047F/077F/087F/0B7F/0C7F/0F7F. Inputs include finite/inexact ranges,
zeros/subnormals, boundary neighbors, infinities, signaling/quiet NaNs and payload
signs. Equal30000-instruction bounds compare stopped offsets and machine state
for18 radians and594 wrapper nontermination cases; they do not prove arbitrary
termination behavior. There are no modeled external services.

`build/scalar-nan-native/e2daae9cfdef4969b114ce187ef763f2/result.json` records
2372 successful native Wine wrapper output checks, using exact-rational
per-operation53/64-bit nearest-even expectations including inexact ranges.
`build/radians-x87-native/1c4ff953423a4bdfb9a8ac14bb401d5d/result.json` records
426 successful native radians checks, including negative-loop binary64 spill
before positive normalization, signed zero, subnormals and period neighbors.
Both probes link the real complete scalar production object, explicit kernel32
and a fixture-only compiler marker with no runtime references. Neither includes
original instruction bytes or substitute scalar routines.

These receipts do not certify enabled x87 exception handling, arbitrary concurrent
argument writes, complete native gameplay, production linking, readonly layout,
two clean identical executables or byte-for-byte original executable equality.
