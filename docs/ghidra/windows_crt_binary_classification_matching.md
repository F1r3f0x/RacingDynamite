# Windows CRT binary64 classification and decomposition

Scope: existing complete crt_binary_math unit, original RVAs73780,759A0,75A70,
75AE0,760E0, protecting established75BD0/75BF0. Original image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Read-only program identity, complete instructions and callers are in
build/crt-binary-classify-next-ghidra.json and
build/crt-integer-type-next-ghidra.json. Original73780 loads the binary64 half
constant at47B480 in its FMUL instruction at4737C0. The source numeric initializer
is0.5, whose eight bytes agree with the authenticated original operand. This is
an address correspondence, not a guessed nearby constant or instruction patch.
The measured statuses and bounded validation are recorded below.

## Recovered dependency chain and behavior

The full production unit now contains seven functions. Five are added in this
batch; its established21/40-byte rounding/sign leaves remain unchanged. Both
classifiers, exponent replacement, decomposition and integer-type detection use
C only. No additional assembly exception or function-specific compiler override
is introduced. The union gains explicit16-bit/byte views; its existing size and
layout assertions remain, with an additional16-bit word assertion.

Special classification reads integer words only: positive/negative infinity
return1/2, quiet/signaling NaNs3/4, all other encodings0. General classification
returns the original ten bit masks: SNAN1, QNAN2, negative infinity4, negative
normal8, negative denormal10h, negative zero20h, positive zero40h, positive
denormal80h, positive normal100h and positive infinity200h. NaN classification
does not quiet the value or raise an FP exception. The special branch calls the
actual source-built special classifier, not a substitute lookup.

Exponent replacement preserves the low48 operand bits and ORs the original
sign/fraction nibble with the truncated16-bit result of (exponent+1022)*16.
It uses only the low16 exponent input bits, with intentional wrap and possible
sign-bit effects. The final FLD retains signaling-NaN and denormal effects for
the resulting encoding; this is not a checked scaling API.

Decomposition clears both signs of zero to positive zero and writes exponent0.
For normal and special encodings it writes the raw exponent minus1022 and returns
the original sign/fraction under exponent1022. Thus infinity and NaN inputs are
transformed into finite fractions; they are not passed through like a general
frexp implementation. For a denormal it remembers the original negative FP test,
shifts the two unsigned words with carry until the leading significand bit is
set, clears that bit, restores sign and calls the real exponent helper. This
preserves the denormal-operand status effect and outputs exponents down to-1073.
The output pointer is unchecked and receives one DWORD. An invalid pointer must
still fault after the return value has been loaded into x87.

Integer-type detection first rejects denormals using class mask90h, then invokes
the actual rounding leaf and compares, halves the value under current precision,
spills/reloads binary64 and rounds/compares again. The retained equality branch
layout naturally produces VC42's original TEST AH,40h gates: unordered counts as
equal. NaNs therefore return2, including their original invalid status effects;
infinities return2. Under24-bit precision, multiplication can turn a large odd
integer's half into an integer before the second test. This behavior and its
precision flag are preserved. No modern NaN/parity correction is introduced.

## Compiler results and concrete unfinished work

Focused build/matching/9febcd3d333b4076bf3af77c00733369 records five complete
matches in this unit: the two existing leaves and three new C routines:

| RVA | Function | Complete original/source bytes | Status |
| --- | --- | --- | --- |
| 73780 | __d_inttype |127/127|relocation_match|
| 75A70 | __sptype |99/99|relocation_match|
| 760E0 | __fpclass |162/162|relocation_match|
| 759A0 | __set_exp |57/57|different:19 bytes, first offset0Fh|
| 75AE0 | __decomp |238/209|different: complete extent length|

Exponent replacement has different stack-store/load scheduling. Decomposition
shares one exponent-helper tail call where the original has two and allocates
its field temporary differently. These are unfinished reconstructions; the
original extents and every comparison remain strict. Four additional exponent
copy-staging trials add no match and are discarded. Native behavior checks do
not upgrade either differing routine to a function match.

The half initializer is source-built numeric data, not copied original bytes.
Its entire readonly8-byte value and original FMUL target are authenticated.
The complete new readonly section also has a compiler-emitted unused zero literal;
no original placement for that literal is claimed. No new mutable storage, guessed
callee address, imported library substitute or instruction patch is introduced.

## Current-batch validation and limits

Native receipt build/crt-binary-classify-native/da7cb0efa16e428698ff344d327eeef1/result.json
binds source probe, input vectors, actual full production object, executable and
output. Object SHA256:
613c0bbeb53419d1baf2b04437d0a0046930a03b2c941406dfebbbb75030fc3a.
Pinned VC++4.2/LINK build a Kernel32-only /NODEFAULTLIB driver. It links all seven
real source-built functions with no math/service models or original instructions.
The fixture's unreferenced fltused datum supplies no runtime behavior and does not
replace the production FP linkage record.

An independent integer/Fraction oracle verifies133120 native calls:18432 each
for the two classifiers,71680 exponent replacements and6144 each for decomposition,
integer-type detection and the two established leaves. It covers every sign and
exponent with zero/nonzero and quiet-bit fraction samples, all65536 low16 exponent
arguments with unrelated high bits, both signs at every denormal leading-bit
position, boundary/random patterns, and twelve precision/rounding controls.
The oracle checks full80-bit returned encodings, integer/exponent outputs, all
six sticky exception flags, control word, TOP and result tags. Directed and
nearest-even rounding and reduced-precision multiplication use exact quotients,
remainders and binary quantization, not candidate or host rounding decisions.
Undefined x87 condition bits and unmasked traps are outside that native oracle.

Paired original/source component receipt
build/matching/9febcd3d333b4076bf3af77c00733369/crt-binary-classify-component-audit.json
checks15378 calls, including18 invalid-output faults, twelve controls and varied
preexisting sticky flags. It executes actual complete original/source callees,
compares integer/ST0, full output page and ordered writes, FP status/control/tags,
normal saved registers/stack cleanup, and fault addresses/errors. Emulator FP
accuracy is bounded; the separate native oracle supplies the independent hardware
check. Arbitrary output aliasing, native unmasked traps, whole-game execution and
original linker layout are not established.

Fresh read-only Ghidra evidence contains22 successful requests, no truncated
bodies or paged remainders. Batch audits independently decode all seven original
extents and inventoried callers, verify the half operand and compiled data, all
80 other production units/819 definitions and both prior binary-math leaves.
Completion and the actual-index gate protect every established match and export
the database to both dashboards. Three new matches add388 matched bytes; two
new source-complete routines remain different. The25 unresolved production-link
symbols and both pre-existing region blockers remain open. No exact EXE equality
or completed CRT math dispatch is claimed.
