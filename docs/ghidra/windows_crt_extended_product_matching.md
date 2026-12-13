# Extended-product instruction schedule

The existing `crt_extended_scale` owner reconstructs `Crt_MultiplyExtended` at
VA 00476240/RVA 76240, complete extent 678 bytes. This batch changes that function
only. Its matched 123-byte scaler at 004764f0 and both immutable 348-byte decimal
factor tables remain unchanged, as do the packed types and layout assertions.
Both owner functions now match, totaling 801 code bytes. This is relocation-aware
function equality, not original executable layout or whole-image equality.

## Authenticated evidence and callers

`build/crt-extended-product-ghidra.json` records identity-first read-only Ghidra
inspection of the authenticated Windows image, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-extended-product-original.json` records all 210 instructions, the
complete extent and both direct callers with original 56-byte instruction windows:
`Crt_FormatExtendedDigits` at 004747d0 and `Crt_ScaleExtendedPowerOfTen` at 004764f0.
The complete original multiplier SHA-256 is
`ceb8b049cbe061400b6168da709ffb75cdd2df5990fa48439590e4d61d68a1e0`.
The source calls the real carry and left/right integer-shift helpers. No callee,
global correspondence, code range or comparison rule changes in this batch.

## C experiments and assembly exception

The original vintage C compiled to 673 bytes. There are 256 retained, unsuccessful
complete-translation-unit C trials under the pinned CL10.20.6166 `/TC /O2 /Gy /Z7`
profile, in `build/crt-extended-product-candidates/` (128),
`build/crt-extended-product-init-candidates/` (64) and
`build/crt-extended-product-refine-candidates/` (64). Their manifests bind objects,
commands and real comparisons; none was installed. Some rejected spellings also
changed the scaler, and those are regressions, not acceptable candidates.

The trials vary product initialization, row/window setup, separate sticky paths,
exponent tests, declaration/read order, counter widths, output OR spelling and
volatile round-store/read constraints. Explicit nested zeros recover the full
678-byte length. The best complete C result still differs in 42 bytes, starting
at offset 10: the initial exponent read and saves, zero stores interleaved with
operand reads, sticky/shift register allocation and final output/restore schedule.
Volatile stores alone do not preserve the required subsequent comparison order.
No production compiler flags, pragma or shared header were changed.

The documented exception uses symbolic x86 instructions, named internal branches
and real C callee symbols. It retains both original infinity-return blocks and
all original accesses. After the four saves and 28-byte allocation, the frame has
sign WORD at +16, exponent WORD at +18, product at +20, row at +32, position at +36,
remaining at +40 and arguments at +48/+52. These are evidenced frame roles, not
padding added to an approximate routine. There are no opcode arrays, `_emit`,
copied instruction blobs, padding/truncation or substitute helpers.

## Preserved arithmetic rules

The product is the triangular sum of fifteen 16-by-16 partial products whose limb
indices sum to at least four. Discarded lower products do not contribute carries.
The 96-bit retained product is normalized using the original signed WORD exponent
and actual shifts. Denormal handling starts the sticky counter with the entire
low DWORD and counts shifted-out ones with 32-bit wrap; it is not a Boolean.
Rounding increments only when the discarded WORD is strictly greater than 8000.
An exact tie stays down. Rounding carry can increment the exponent into infinity.
Early underflow clears the complete left operand to positive zero; the distinct
zero-operand branches and both infinity stores retain their instruction order.
The final guard, low DWORD, sign/exponent and high DWORD stores retain the original
interleaving with register restores. Right operands and same-pointer operations
retain the original semantics.

## Fresh validation scope

`/tmp/probe-crt-extended-product.py` compares authenticated original and actual
compiled code, with the prior C object as an additional diagnostic lane. It loads
four real function bodies from three complete compiled units, with verified
relocations and no modeled helper or original-code fallback in the source lane.
Its 2,133 cases include 2,115 independent retained-product numeric oracles,
1,583 aliases (including partial and unaligned overlaps), and 18 faults at operand
reads, output stores, stack saves and argument reads. All ordered accesses, fault
states, general registers, flags, complete data/stack and physical x87 state agree.
The old C object differs in 1,199 final binary states, including all 18 faults;
there are no ordinary numeric-output differences. This reaches 207 of the 210
root instruction starts. It deliberately omits 125 long zero-product normalizations
from the emulator matrix; these are covered by the native numeric suite rather
than counted as emulated returns. No instruction-budget exhaustion is accepted.

`/tmp/native-crt-extended-product.py` links three complete actual production objects
with pinned LINK and Kernel32 only, without default CRT or replacements. Fresh
Wine execution checks 7,810 multiplication vectors (880 same-pointer), 6,188 power
scalings and two null-input/zero-power calls, totaling 93,422 checks. Independent
integer oracles cover strict ties, rounding overflow, late infinity and a constructed
sticky-counter wrap; factors come from the exact-ratio recipe. Linker-map addresses
verify five complete linked bodies (952 code bytes) against their COFF payloads and
references, and both readonly tables (696 bytes) against their compiled arrays.
Native receipts are unique under `build/crt-extended-product-native/` and bind the
fresh manifest, complete objects, observer, vectors, executable, map and check data.
This does not execute the original binary or certify native fault states or game
acceptance.

The batch gate rebuilds all 99 units, preserves all 551 prior matches, runs the
compiled factor check, full tests, fidelity and database/export audits, then rebuilds
the actual index through the normal staged hook. Results are 552 relocation-aware
matches, 476 differences and one unchanged LISA region-mapping blocker across 1,029
reconstructed functions. The added match accounts for 678 bytes (53,887 total).
Fresh production linking remains unfinished with the same twelve missing game/data
definitions. No complete image or native game certification is claimed.
