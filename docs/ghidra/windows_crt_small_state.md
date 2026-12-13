# CRT carry and bounded scan: complete native state

## Scope and original evidence

The existing `crt_float_convert` owner supplies `Crt_AddMantissaWord` at RVA
`0x73E20` (35 bytes), and `crt_bounded_copy` supplies `Crt_CountStringBytes` at
`0x73DF0` (44 bytes). Both are compiled as complete production translation units
with the pinned VC4.2 profile. The authenticated original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

Identity-first, read-only Ghidra inspection in `build/file-small-state-ghidra.json`
retains every instruction, decompilations, all seven carry callers, the scanner's
single caller and 64-byte caller windows. The same inspection refreshes
File_ReadAt at RVA `0x57420` and all 23 callers. A second session,
`build/crt-small-family-state-ghidra.json`, authenticates the complete shift
routine at `0x71820` (173 bytes) and conversion core at `0x718D0` (459 bytes),
with their four/two callers. Neither Ghidra session saves changes.

## Source exceptions and compiler trials

The prior carry C already emitted 35 bytes, but reversed both unsigned compare
operands and their branch conditions. This preserves the C return/store result
while changing the surviving native condition flags, including fault state at
the result store. Nine predicate trials and twelve later declaration/lifetime
trials are recorded in the [conversion evidence](windows_crt_float_convert_matching.md)
and [small-leaf evidence](windows_small_leaf_matching.md). The pinned LIBC archive
independently identifies the original helper as `__addl` in mantold.c; archive
instructions are never substituted for the source-built helper.

The source now uses named assembly operations for the entire 35-byte helper.
It saves ESI, loads right then left, computes a modular sum with LEA, compares
both original words against that sum and performs the single result store.
The final compare flags and original register/fault state survive. A borrowed
20-byte frame, with four grouped assertions covering all eight physical checks,
describes the saved register, return address and three arguments. It adds no
backing or extra runtime frame.

The prior 44-byte scanner assigned its remaining count to EDI and temporary
count to EDX; native uses the opposite assignment. Nine fresh complete-unit C
trials vary declaration order, explicit unsigned countdowns and definition
placement. Ordinary forms retain the register difference; unsigned forms emit
46 bytes. All are rejected. The retained 44-byte assembly uses the actual native
EDX countdown, EDI temporary and signed-input bit pattern. Its borrowed 20-byte
frame and four assertion groups retain all eight physical checks.

Even a zero count reads the current source byte. A nonzero count tests bytes
until NUL or exhaustion and then performs the native terminal-byte test where
required. Negative counts are modular countdowns, not an early exit or clamp.
NUL inside the loop is not redundantly re-read. The original EAX result, EDX
countdown, condition flags, stack and partial-fault state are retained.

Neither exception uses copied instruction arrays, padding, changed extents,
new address correspondences or compiler-profile overrides. Existing header
layout assertions remain unchanged.

## Complete-unit effects and unfinished bodies

The scanner's assertion grouping preserves the two other bounded-copy bodies
and references exactly. Eight grouping candidates retain every check; groups
one through four preserve those bodies, and four is retained.

In the float-conversion unit, eight other function bodies/references, all 48
readonly descriptor bytes and all runtime data/COMMON definitions are unchanged.
The pinned compiler changes code generation in two unedited, still-differing
C routines when the carry helper becomes an assembly exception:

- ShiftMantissaRight `0x71820` changes from 172 to 171 source bytes, versus
  173 original. Its stores, register allocation and instruction scheduling change.
- ConvertExtendedCore `0x718D0` remains 459 bytes; one equivalent signed
  CMP/branch pair reverses operands and condition.

Eight assertion groupings and eleven helper-definition placements retain these
two effects; no unrelated C body is rewritten to steer their allocation. Their
full strict comparisons remain different, and this batch makes no native
register/fault-state equality claim for them. Fresh native conversion checks
cover their numerical/overlap behavior through the complete dependency unit.
All seven established float-family matches and the existing bounded-count match
must survive the full and actual-index gates. All 97 other production units
retain identical runtime material.

## Fresh component and native evidence

The two leaf probes execute the complete actual source functions from their
complete production objects against authenticated original functions, with no
callee model, service substitute or original-code fallback in the source lane.
Ordered accesses, faults, data, stack, GPRs, flags, EIP and full physical x87 state
agree in every paired case.

Carry covers 2,492 cases: 2,468 normal returns and 24 memory faults. All normal
cases pass independent arbitrary-width addition, result-storage, condition-flag
and ordered data-access oracles. Cases include word/sign/carry boundaries,
seeded raw words, four byte alignments, readonly/unmapped/trailing destinations,
and aliases of the caller arguments, return slot and saved ESI. Diagnostic
prior-C lanes show 124 state differences and 20 agreements; storage, carry
results and fault addresses agree. These are state/flags differences, not false
claims of different ordinary arithmetic results.

Scanning covers 1,816 cases: 1,792 normal returns and 24 memory faults. Every
normal case passes independent result, storage, condition-code, EDX countdown
and ordered byte-read oracles. Coverage includes all NUL lengths 0..64 plus longer seeded cases, positive,
zero and negative count bit patterns, nonzero byte values 1..255, alignments,
readonly source and guard/trailing/null reads. The 56 prior-C diagnostic cases
retain equal EAX/storage/faults while differing in live register state.

A separate fresh native driver links the complete current float-conversion
object with the pinned LINK and Kernel32 only, with no default CRT or substitute
helper. Under Wine, all 38,768 conversions pass the independent arbitrary-width
significand model: 19,384 ordinary and 19,384 overlapping-input/output conversions
from 9,692 vectors. The model preserves the observed sticky-bit exclusion,
rounding, signed-zero, overflow/underflow and status quirks. This validates
consumed conversion behavior, including the changed shift/core scheduling; it
is not an original-binary native differential or full-game acceptance test.

Objects, fresh manifest/input hashes, probe/driver hashes, native executable and
vector hashes, original caller inspections and audits are retained in the
matching-build directories and `build/crt-small-state-*`. Relocation-aware
function matches remain distinct from production link/layout and exact executable
identity; all differing/blocked bodies remain unfinished.

## Independent file-wrapper limitation

File_ReadAt remains exactly the prior complete C source. Its 123-byte source
extent differs at the fread-result CMP operand byte: native compares ESI,EAX,
source EAX,ESI. Prior complete-unit predicate/result/subtraction/XOR/branch and
hybrid experiments remain documented; this fresh inspection does not manufacture
an additional match or map a literal under a guessed compiler-private name.
