# Windows extended multiplication and decimal scaling

Scope: RVAs 76240 (678 bytes) and 764f0 (123), owned by the complete direct
`crt_extended_scale` unit. Historical filenames and translation-unit boundaries
remain unknown. Authenticated complete instructions and callers are retained in
`build/crt-float-parser-original.txt` and `build/crt-float-parser-callers.json`.
Read-only Ghidra evidence is in `build/crt-float-parser-ghidra.json` and
`build/crt-float-parser-decompile-ghidra.json`, each starting with get_program_info.
Decompiler library labels are hints, not compiler-version qualification.

The multiply kernel uses five little-endian 16-bit mantissa limbs from each
operand. It sums the fifteen partial products whose limb-index sum is at least
four; lower diagonals and their carries are discarded. Its 96-bit work accumulator
uses overlapping 32-bit windows at two-byte offsets, matching the original x86
unaligned accesses. A carry increments the next 16-bit limb. The final window's
carry is unreachable: all partial sums are nonnegative and bounded by the upper
96 bits of an 80-by-80-bit product. The shared carry/shift helpers are real source
implementations, with no substitute runtime or copied instructions.

Sign/exponent checks precede zero tests. Overflow, NaNs and infinities canonicalize
to signed infinity; early underflow and explicit zero branches lose the sign.
Denormal exponents are adjusted, the product is normalized with a signed 16-bit
exponent, and underflow shifts use the original wrapping 32-bit sticky accumulator,
initialized from the full low DWORD rather than a Boolean. Rounding is strictly
above 8000 in the discarded low word, so exact ties stay down. These details are
preserved rather than replaced with generic IEEE or host floating arithmetic.
Packed product views and all existing extended-layout assertions remain intact.

The two factor arrays start at VA 4bc970 and 4bcad0, each 29 twelve-byte records.
Their power sequence is 1..7, 8..56 by eight, 64..448 by 64, 512..3584 by 512,
and 4096. Each record combines the nearest-even 64-bit significand and exponent
with the low guard word from an independently rounded 80-bit significand.
`tools/extended_power_tables.py` regenerates all 696 bytes from exact integer
ratios; all 58 original records agree (`build/crt-extended-power-table-evidence.json`).
The source arrays are numeric initializers produced by that mathematical recipe.
This does not reconstruct section order, intervening padding or whole-image layout.

The scaler's running address starts eight records before the selected array and
advances by seven records before selecting each nonzero base-eight digit. Source
retains the native biased row pointer, advancing it before selecting a factor.
No prefix object or guessed absolute address is introduced. This deliberately
models pinned-x86 pointer behavior rather than a portable array-bounds contract. It copies factors whose guard
is at least 8000 and decrements only the copied low significand DWORD, preserving
the original correction without a borrow into the high DWORD. Power zero leaves
the input entirely untouched; otherwise use_guard zero first clears its guard.
Unsigned magnitude negation preserves the native wrapping NEG; an explicit
signed cast preserves arithmetic right shifts. Unchecked table bounds follow the
original.
The parser at 474030 remains a separate, unfinished dependency.

## Retained source result

The complete scaler matches its original 123-byte extent and verified references.
The multiply kernel is 673 versus 678 bytes and remains different. Packed operand
views, byte-offset limb indexing and a zero-initialized product recover the native
cached operand/offset structure without inventing stack padding. Further product
initialization/sticky-assignment probes regressed the scaler and were discarded.
No matched result, extent or comparison rule is relaxed to accommodate the kernel.

Numeric validation uses an independent arbitrary-width sum of the fifteen retained
partial products, closed-form normalization and the authenticated strict rounding
and sticky rules. Its constructed cases include an exact tie, a rounding overflow
and a wrapping sticky counter that must not be replaced by a Boolean. Three entire
production objects are linked with Kernel32 only, without substitute helpers or
default CRT. This remains behavioral validation, not a kernel match or executable
certification. Native probe artifacts are in `build/crt-extended-scale-native/`.

## Validation and gate

`build/crt-extended-scale-native/result.json` records successful execution of all
7,810 multiply vectors (880 with the same operand), 6,188 scaling vectors and two
null-input/zero-power checks. Guard words and untouched right operands agree.
Constructed cases exercise strict ties, normalization rounding overflow and a
wrapping sticky counter that changes a tie result if incorrectly made Boolean.
All three complete production objects are linked without default CRT or substitute
helpers. These are original-rule integer oracles under Wine, not original-binary
differential execution or an exact-image claim.

The factor checker is required after fresh compilation by workflow completion and
the actual-index gate. It verifies the bound manifest/object hashes, all 696
original/regenerated/compiled data bytes and immutable non-code storage. Tests
reject changed objects and incorrect compiled initializers. Historical matching
or behavior receipts do not replace these fresh checks.

The final validation suite contains 116 tests, including five exact-ratio/table
rounding tests and two adversarial compiled-data gate checks. The focused three-unit
comparison is `build/matching/bbeada11d732411f87c2d8e6133dd1b4/comparison.json`:
ten complete-function matches survive, including the new scaler, while seven
functions across those units remain different. Both complete compiled factor arrays
also agree with their mathematical and authenticated originals.

## Subsequent complete product match

The later batch documented in [windows_crt_extended_product_matching.md](windows_crt_extended_product_matching.md)
replaces the historical 673-byte different multiply kernel with a documented
symbolic instruction-schedule exception after 256 unsuccessful complete-unit C
trials. All 678 bytes now match with verified references; the 123-byte scaler,
696 immutable factor bytes and packed layouts remain unchanged. Both owner
functions match, totaling 801 code bytes. Fresh original/source state comparisons
and native arithmetic receipts are bound to that batch's actual compiled inputs.
The earlier partial result above remains historical evidence. Complete executable
layout, linking and game acceptance remain unfinished.
