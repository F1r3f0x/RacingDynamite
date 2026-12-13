# Windows decimal-parser integer arithmetic

Scope: RVAs 73e50 (102 bytes), 73ec0 (62), 73f00 (54), and 73f40 (232),
owned by the complete direct `crt_extended_arithmetic` unit. Original filenames
and translation-unit boundaries remain unknown. This unit groups the adjacent
little-endian 96-bit helpers used by the missing string-to-extended parser; it
does not split any established production unit.

Authenticated instructions and fifteen direct inventoried call contexts are in
`build/crt-extended-arithmetic-original.txt` and
`build/crt-extended-arithmetic-callers.json`. Read-only Ghidra inspection, with
get_program_info first, is in `build/crt-extended-arithmetic-ghidra.json`.

The accumulator is three 32-bit unsigned words, least significant first, unlike
the output converter's most-significant-word-first mantissa. Add12 calls the
existing source-defined carry helper at 473e20, propagates low carry into the
middle/high words, then adds the middle and high source words in that order.
Source reads occur after preceding carry writes: identical or overlapping operands
must preserve this ordering, even where it differs from abstract wide addition.
Left/right helpers shift exactly one bit, propagating the appropriate boundary
bits between the three words and discarding overflow.

Mtold12 consumes decoded signed bytes, not ASCII, with a 32-bit count and a caller
output pointer. It clears twelve bytes, multiplies the accumulator by ten through
three shifts and two additions per digit, and adds the sign-extended byte as the
low DWORD with zero middle/high words. Negative bytes are unchecked and therefore
contribute an unsigned 32-bit low word, not a signed 96-bit integer. It normalizes
in 16-bit and then single-bit steps until bit 79 is set, decrements a wrapping
16-bit exponent initialized to 404e, and stores that exponent at offset 10.
The original does not terminate for zero magnitude, including count zero. No
zero guard, digit validation, arithmetic reassociation or overlap repair is added.

The shared packed extended layout and new 12-byte integer layout are asserted.
There is no native floating arithmetic, copied instruction data or assembly
exception. Matching remains complete-function, relocation-aware object evidence;
production link/layout and executable equality remain unfinished.

## Source refinement

The retained source produces complete matches for Add12 (102 bytes), Shl12 (62)
and Shr12 (54), totaling 218 bytes. Shl12 extracts each carry with a Boolean
high-bit test; Shr12 selects its carry mask conditionally. These natural C forms
retain the native mask/shift instructions, while direct bit-shift, multiply/divide
and wider temporary probes did not match and were discarded. No assembly, padding,
volatile workaround or CPU-profile override is used.

The digit converter explicitly advances count/input after the first doubling and
caches the high normalization word for the loop test, following the authenticated
instruction order. It now occupies the complete original 232-byte extent, with
46 register/instruction byte differences still unresolved. It remains different.
The integer count is a 32-bit signed machine argument and the exponent is an
explicit wrapping 16-bit field. No new global address correspondences are needed:
all callees are actual source-defined functions at their authenticated entries.

Native validation links both complete integer-arithmetic and binary-conversion
production objects with Kernel32 only, without default CRT or substitute helpers.
The probe uses arbitrary-width arithmetic for distinct additions, one-bit shifts
and decoded-digit conversion. Aliased addition expectations follow authenticated
carry-write/source-read ordering, including self-addition's extra carry effects.
It includes signed invalid digit bytes and leading zeros. Separate worker threads
observe nonreturn on empty/all-zero input for 100 milliseconds and are terminated
by the diagnostic driver; the static zero-normalization loop is the primary proof
of nontermination. Probe inputs, executable, logs, hashes and results are preserved
under `build/crt-extended-arithmetic-native/`.

## Validation result

Focused comparison of both complete units is
`build/matching/bb39cd7b9b6e4b13b6b001c6c26aa104/comparison.json`: the three
new matches and all six established binary-conversion matches survive, while
six routines across those two units remain different. The new digit converter
accounts for one of those differences and is not reported as matched.

`build/crt-extended-arithmetic-native/result.json` records success for 16,684
addition vectors (distinct/self/overlapping operands), 8,392 one-bit shifts,
4,680 decoded-digit conversions, guard-word checks and two 100-millisecond
zero-input nonreturn observations. The latter supplement static instruction proof,
not a proof of infinite duration from timing alone. All 109 repository tests pass.
This supplies real integer dependencies for the parser at 474030; that parser
and complete production linking/layout remain unfinished.
