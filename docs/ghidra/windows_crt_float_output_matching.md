# Windows CRT binary floating output

Owner `crt_float_output`: `_fltout` RVA71cc0/103, binary64-to-extended helper
RVA71d30/188, decimal output RVA747d0/923. Original filenames/TU boundaries are
unknown. This complete production unit owns binary-to-decimal output and its
shared result buffers, independently of text formatting and decimal input.

Read-only Ghidra queries authenticate the program first in
`build/crt-float-output-ghidra.json` and `build/crt-decimal-output-ghidra.json`.
The wrapper's real callers are cftoe46bdfb, cftof46bf3b and cftog46c000. Its
by-value double is copied through a ten-byte extended payload, with two unused
stack bytes untouched, and passed to the decimal routine as three DWORDs with
precision17, flags0 and buffer525d48. It publishes signed byte sign, signed WORD
decimal position, status and pointer525d4c into the16-byte record525d68.

The binary64 converter uses integer bits, not x87 conversion. Both signs of
zero become positive zero; finite subnormals normalize by repeated pair shifts;
normal values add exponent bias3c00 and insert the integer bit; infinities/NaNs
map exponent7fff and retain shifted payload bits. Stores consume10 bytes and
leave the following two bytes untouched. Input words are captured before output
stores, preserving observed overlap. No new range/NaN/NULL validation is added.

The decimal routine's special strings are authenticated readonly bytes:
47b488 "1#QNAN" (7 including NUL),47b490 "1#INF" (6),47b498 "1#IND" (6),
47b4a0 "1#SNAN" (7). The output layout is short decimal position at0, signed
character sign at2, byte count at3 and22 digit bytes at4. Its26-byte buffer and
16-byte public result are distinct zero-initialized BSS definitions, evidenced
by all references and the maximum digit writes; intervening layout is unfinished.

For finite output it estimates a decimal exponent from the binary exponent/high
significand byte, calls the real power-of-ten scaler, and optionally multiplies
by the original truncated extended0.1 constant. It then uses real96-bit shift/add
helpers to generate count+1 digits, rounds from the final digit and strips trailing
zeros only on the round-down path. Count is capped at21; fixed-format flag1 adds
the decimal exponent first and may return positive zero. Negative and unusual
precision inputs are not sanitized. The original zero-sign loss, special-value
classification and half-up digit carry behavior remain intentional.

These are source reconstruction plans supported by original instructions, not
function matches or exact executable equality. Complete comparisons, actual
native validation and production linking remain required.

Precision adjustment explicitly uses modulo32-bit addition before its signed test.
Digit cursors use the complete output object representation so negative precision
retains original reads of preceding metadata bytes without adding a bounds guard.

The binary converter preserves the original separate volatile top-WORD/high-DWORD/
low-DWORD reads before its first write. Its ordered volatile destination view also
retains the two DWORD reloads/stores during subnormal normalization and the zero
path's WORD/high-DWORD/low-DWORD stores. The trailing WORD is never initialized
by this converter. No x87 instruction or additional runtime helper is introduced.

## Final focused result and actual native proof

Complete four-owner report `20644b9cda4442a48c64b6203485f116` preserves all10
established matches in the unchanged arithmetic units and adds the complete103-byte
_fltout relocation match. The binary64 converter remains184 versus188 bytes and
the decimal routine726 versus923. All original FPO extents remain complete and
unchanged. No opcode blob, source padding, trimmed region, new assembly exception
or relaxed comparison is used. The old external __fltout alias is replaced by
its actual source definition at the same authenticated VA.

`build/crt-float-output-data-check.json` verifies all26 immutable string bytes,
read-only ownership and absence of relocations. The two real COMMON definitions
have exactly26 and16 bytes and map inside authenticated loader-zero virtual data;
they are not replacement globals. It does not claim intervening section padding
or an original data-section layout recipe.

`build/crt-float-output-native-final/result.json` binds all four complete production
objects: output, binary conversion, extended arithmetic and extended scaling. The
pinned VC4.2 compiler and actual kernel32-only /NODEFAULTLIB executable supply no
substitute helper/global, copied original instruction bytes or _fltused marker.
Independent Python arbitrary-width arithmetic derives the expected bit conversion
and original decimal policy. The scaler/multiplier oracle is the existing independently
validated integer model rerun here, not a reused historical receipt.

All6192 cases pass600057 assertions:1836 binary64 patterns,2520 raw extended
format/precision/flag cases and1836 actual wrapper calls. Patterns include signed
zeros, subnormal boundaries, normal extrema, infinities, signaling/quiet NaNs,
indefinite output and seeded random bits. Precision cases include INT_MIN,-1,0,
1,2,6,17,21,24 and INT_MAX with both flags. Every conversion also runs at six
input/output overlap offsets, checking the complete surrounding40-byte buffer;
the standalone trailing WORD stays unchanged. Decimal checks compare the entire
26-byte record, including unwritten bytes. Wrapper checks verify actual shared
result/payload pointers, sign, decimal position, status and all buffer bytes.
Both actual BSS records start zero. No replacement libc formatter is used.

These are actual native tests under Wine, not differential execution of the
original binary or whole-game smoke checks. A fresh complete-code/reference/
material-data audit must bind the full-workflow objects to the actual tested
objects, and the data check must pass on the fresh output object. Full comparison
and the actual-index gate preserve all336 HEAD matches and update both dashboards
and DB. The two differing callees, remaining game/runtime dependencies, Lisa
multi-range mapping, original executable layout and exact equality remain unfinished.

## Binary64 access-order follow-up

The complete188-byte converter now matches via a documented symbolic partial-
register/ordered-access assembly exception after64 unsuccessful complete-TU C
trials. _fltout103 and all data/assertions are preserved. The unchanged decimal
C body emits730 rather than726 bytes under the new compiler context and remains
different from923. See windows_crt_binary64_order_matching.md for1924 fresh paired
states,1872 independent bit/untouched-byte oracles, and the fresh four-unit native
pipeline run with6192 cases/600057 checks. Earlier184-byte converter limitations
above are historical; no old native success receipt establishes the new result.
The decimal instruction match, production link/layout and executable equality
remain unfinished.

## Complete decimal digit builder

The subsequent batch documented in windows_crt_decimal_builder_matching.md recovers
Crt_FormatExtendedDigits747D0/923 through an explicit symbolic assembly exception
after112 complete-TU C trials. All three functions in this owner now have complete
relocation-aware matches, totaling1214 code bytes. Fresh four-unit native output
validation passes6192 cases/600057 checks and authenticates the actual linked
923-byte builder through linker-map addresses. The matched103/188-byte siblings,
26 immutable string bytes,42 COMMON bytes, all types/assertions and strict original
ranges are preserved. This supersedes the builder's previously different status;
complete original game linking/layout and exact executable equality are unfinished.
