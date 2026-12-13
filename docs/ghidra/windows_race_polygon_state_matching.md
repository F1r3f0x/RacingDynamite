# Windows polygon state and extended accumulation matching

Owner race, complete decomp/src/race.c. RVA295E0 has1065 complete authenticated
Windows bytes and sole caller429D17. Fresh identity-first read-only inspection is
build/race-polygon-state-ghidra.json. Target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The original caller passes polygon A/count A/polygon B/count B through ordinary
cdecl stack words; no fastcall or64-bit-result inference is accepted.

## Concrete C differences

The prior source recorded in windows_race_collision_geometry.md is a1272-byte
C traversal with scoped global-optimizer suppression and small x87 gates. Its
bounded contact outputs agree, but register and physical FP snapshots differ,
and arbitrary extended accumulation was explicitly unfinished. A fresh complete
three-TU baseline rebuild reproduces that source, retained and hash-bound as
build/race-polygon-state-before.c. The stricter probe rejects the first no-edge
case's ECX/flags state (build/race-polygon-state-before.log).

A separate live-work-buffer fixture demonstrates the remaining numeric difference.
After four ordinary crossing contacts are emitted, before the first centroid
read, both actual functions receive the same binary32 X values2^60,1,-2^60,0 and
zero Z values. This is an explicit memory-interleaving fixture, not a claim those
four inputs arise from the particular polygon geometry or a native concurrency
certification. The original keeps both accumulators on the x87 stack, retains the
unit through cancellation, rounds the final sum then divides by four: X=.25.
The C binary64 accumulator loses the unit and publishes X=0. The diagnostic is
build/race-polygon-state-centroid-before.log; no routine or arithmetic is modeled.
Earlier C precision/unordered failures remain historical evidence in the prior
document. No claim that all possible C formulations are impossible is made.

## Documented x87/frame exception

The replacement uses a named96-byte frame with reused32-bit union spill roles,
existing8-byte point view and all prior scratch/packet assertions. Hardware x87
operations retain selected binary32 spills, binary64 sign arguments, extended
cross-product intermediates, both live centroid sums and hardware FPATAN. Actual
Math_SignDouble and private FTOL source bodies remain the production callees.
The ABI keeps the original interleaved local initialization/register saves,
endpoint-read order, traversal counters, normal/overflow returns, comparison flags,
restore timing and final angle publication. The previous function-local optimizer
workaround is removed; pinned compiler flags and all later functions are audited.

Canonical contact arrays4CD808/28 remain exactly eight floats each, with unchanged
center563C0C/601690, angle54F90C and parallel-zero479E68 correspondences. No new
backing, guessed capacity, address mapping, opcode-byte payload, padding, instruction
patch or comparator change is used. Whole1065-byte COMDAT now obtains a strict
relocation_match; no bytes or regions are excluded.

## Fresh component and scope

The642-case component executes three actual functions from three complete race,
scalar_math and crt_float_to_integer TUs, with no services modeled or original-code
fallback. Every checked integer register/flags/ESP, all eight physical x87/control/
status/tag registers, ordered polygon/scratch reads, writes, full64KiB input fixture,
complete binary64 sign arguments, FTOL extended inputs, returns and fault access
tuples agree. There are20 memory-fault cases,317 positive returns,305 zero returns
and84 independent geometry checks. The live cancellation fixture yields exactly
.25; zero/ninth-contact returns, ties and scratch retention remain authentic.

Fixtures include empty/negative counts, disjoint/contained/self-crossing/duplicate
polygons, exact crossing coordinates, NaN/Inf and large/tiny/random data, unaligned
polygons, six x87 controls, nonempty FP stacks, partial/missing inputs, protected
contact/center/angle outputs, inaccessible argument slots and frame faults.
No EIP/FIP/FDP/full CPU/OS exception-delivery, arbitrary native interleavings,
parent29A40/game behavior, complete link/layout or executable equality is certified.

Fresh full/index audits must preserve506 established matches, every other race
body and98 other runtime units, all existing data/COMMON/headers/compiler flags
and correspondence maps. This batch changes one existing function and adds no
runtime data. The original executable and assets remain untouched.
