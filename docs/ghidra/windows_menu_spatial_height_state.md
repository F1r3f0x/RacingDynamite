# Spatial triangle height: complete state and dependency closure

Owner `menu`, complete production `decomp/src/menu.c`; RVA `0x13380`, complete
71-byte original helper. Target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first read-only evidence in `build/spatial-height-state-ghidra.json`
retains the full instructions, decompilation and sole caller at004130C7 in the
matched958-byte raycast. No Ghidra change is saved. The native helper consumes
one pair pointer; the parent's extra X/Z stack words remain caller-owned and
are still pushed/cleaned by that real caller.

## Behavioral review

The [height helper](../../decomp/src/menu.c) reads both initial indices
before fetching the first Y coordinate. It reads the third index after
both of those coordinates. The [comparison](../../tests/menu_spatial_height/contract.py)
changes individual indices during these reads, checks selected access
faults, and covers wrapped vertex offsets, signed sum overflow and
translation overflow. The legacy X and Z arguments do not affect height.

The [native grid query](../../tests/menu_spatial_height/caller.c) places
two triangles at the same X and Z. Their heights are 9 and 3. Querying
each Y selects its corresponding object. The last recorded score for a
query at 9 is 6, the distance to the second triangle below the query.
The [review](../../tracking/behavior/0x13380.json) covers the height
helper and this use of the result. It excludes general grid traversal,
candidate capacity, private stack aliases and exception recovery.

## Historical native operations and compiler limitation

The original reads the pair argument before saving EBX/ESI/EDI/EBP. It reads
object and triangle pointers, captures the mesh vertex base, loads indices0/1,
loads their Y words, then loads index2 and its Y word. Additions wrap32 bits.
It divides the signed sum by-3 with hardware IDIV and adds object Y modulo32.
EBP is restored before the object-Y read; EDI is restored before CDQ/IDIV.
The final EDX is the signed remainder and ECX the captured object Y. No X/Z
interpolation, overflow repair, index validation or nullable-input guard is added.

The prior C emits61 bytes and already uses hardware IDIV. It saves only ESI/EDI,
loads/reuses indices and coordinates in a different order, and reads object Y
as part of the final ADD after division. Its ordinary average is useful but its
stack publications, live registers and partial-fault state differ from native.
Those details also affect inputs that alias the saved-register stack area.

Seven valid fresh complete-menu C trials retain size/global-optimization,
modular-sum, volatile/register-volatile-divisor, small IDIV-block and ordered-IDIV
hypotheses. They emit61,164,61,72,72,87 and87 bytes. Every trial uses hardware
IDIV; none matches the71-byte extent. Commands, complete sources, objects and
hashes are in `build/spatial-height-state-valid-candidates/`. These experiments
are not retained profiles or proof that all possible C formulations are exhausted.

The documented assembly exception expresses the complete71-byte helper with
named operations and checked canonical object/mesh/vertex offsets. There are no
instruction arrays, forced encodings, padding, altered ranges or comparison
exceptions. `MenuSpatialHeightFrame` is a borrowed24-byte view of four saved
registers, return address and consumed argument. Sixteen physical conditions
are retained in three assertion groups. Existing headers and every earlier
layout assertion are unchanged. The type allocates no storage.

The first ten-group version perturbs scheduling in neighboring functions.
Sixteen complete-unit grouping candidates retain every condition; group3
preserves all113 other instruction bodies and references, including the matched
raycast, and is retained. All initialized data,156 bytes of existing ray state,
COMMON extents, public storage symbols and compiler-private names remain
identical. There is no new global/address binding, allocation, compiler-profile
or region-map change.

## Fresh leaf execution and independent oracles

The leaf probe executes the actual complete compiled helper against authenticated
original instructions, with no callee model, service or original-code fallback
in the source lane. All2,445 cases agree in ordered accesses/fault tuples, complete
fixture data and stack, GPRs, flags, EIP and full physical x87 state. There are
2,407 normal returns and38 memory faults.

Every normal case passes independent wrapped-sum, signed quotient/remainder,
return-value, ECX, condition-flag and instruction-derived data-read-order oracles.
The arithmetic model uses arbitrary-width integers before explicit32-bit wrapping
and truncation, preserving native overflow behavior. Inputs cover all triples of
11 signed/carry boundary words,1,024 seeded full-word triangles, four alignments,
ordinary and extra-argument callers, duplicate indices and readonly input,
12 saved-frame alias cases, staged argument/push faults, guarded pair/object/
triangle/mesh/vertex/base-Y reads, six x87 controls and four initial stack depths.

Diagnostic prior-C executions observe60 register/stack/fault-state differences
and6 agreements within that diagnostic scope. Twelve cases also differ in return
value or fault outcome, including saved-frame aliases and the native extra-save
fault points. No ordinary arithmetic defect is claimed for cases that already
agree; the new full native-state reconstruction preserves their values.

## Fresh caller closure

A second probe executes the actual958-byte raycast, this71-byte helper and both
actual104-byte source kernels from the complete menu unit. Across425 cases,
ordered shared writes, full storage, fault accesses, processor exceptions, height
arguments/call counts, ABI, parent-frame bytes and unchanged physical x87 state
remain equal. There are396 normal returns,21 memory faults,8 IDIV exceptions and
868 height calls. All410 prior full-parent machine-state checks remain, and all
three former height-fault exclusions now pass GPR/flags/EIP and active-stack
checks. Full machine-state coverage is thus413 cases; there are no height-fault
exclusions. The12 kernel faults retain register/flag/active-stack checks with EIP
explicitly excluded because those source kernels still omit native inert NOPs.
Guard cases step each actual instruction to commit emulator lazy flags before
memory exceptions; no fault comparison is silently downgraded.

The395 independent live geometry, class/distance-selection, storage and ordered-
write oracles in that caller campaign remain strict. These component executions
do not establish native OS exception delivery, unrestricted alias/reentry/
concurrency behavior, original candidate-buffer allocation or native full-game
acceptance.

## Remaining production limits

The parent and height helper match their entire relocation-aware extents. The two
kernels still compare104 versus105 bytes; no NOP padding is introduced. Candidate
base0063A170 remains an incomplete undefined array with unproved extent; all
original storage/layout and linking prerequisites remain explicit. All517 prior
matches and98 other runtime units must survive full and actual-index rebuilding.
No complete production link, original executable layout or byte-identical image
is claimed by this batch.
