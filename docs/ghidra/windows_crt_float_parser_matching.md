# Windows extended decimal input parser

RVA74030 is the 1867-byte seven-argument cdecl parser, reconstructed as
Crt_StringToExtended in the complete crt_float_parser translation unit.
Original source filename is unknown. It coordinates existing classification,
decoded-digit conversion and extended power scaling owners. Original executable
instructions and caller contexts are retained in build/crt-float-parser-original.txt
and build/crt-float-parser-callers.json. Read-only Ghidra inspection verified
program identity before decompilation; the result is retained in
build/crt-float-parser-decompile-ghidra.json. The original extent includes compiler
switch tables, which remain part of strict whole-COMDAT comparison.

Twelve lexical states distinguish initial/sign/leading-zero input, whole and
fractional digits, leading point validation, exponent marker/sign/zero/digits,
termination and optional markerless exponent signs. Only space, tab, LF and CR
are skipped. A failed sign or leading point rewinds to the initial string before
whitespace; an initially invalid character terminates after skipped whitespace.
Malformed exponents rewind to their marker or implicit sign. D/d are accepted
alongside E/e. Explicit exponent digits, including only zeros, suppress scale;
any accepted decimal point suppresses the decimal-position adjustment.

The parser retains25 decoded signed digit bytes, increasing the decimal adjustment
for discarded whole digits but not discarded fractional digits. Leading fractional
zeros decrease the adjustment; trailing retained zeros are stripped before the
nonzero-only integer converter. When25 digits were retained, the original checks
the24th digit against5 and increments that same24th byte, discarding the25th.
This bug is preserved, including the value10 resulting from incrementing9.
No new IEEE or modern-library parsing behavior is substituted.

Exponent accumulation caps at5201 while consuming remaining digits. Effective
power combines the signed exponent, digit adjustment and optional scale/decimal
position using the original32-bit wrap. Effective powers beyond +/-5200 produce
flag2 signed infinity or flag1 signed zero; endpoints call the real scaler. Actual
scaler overflow/underflow does not introduce new parser flags. No digits gives
flag4 zero. Initial sign is applied even to zero and invalid signed input.

The original epilogue transiently loads uninitialized digit storage on paths whose
output fields are then completely overwritten by the zero/infinity cases. Source
constructs the final defined output fields without invented uninitialized reads.
Output stores preserve the original order: guard, low DWORD, sign/exponent, high
DWORD. Prior matches and original field-layout assertions remain protected.
Matching status comes from current complete-unit comparisons; source reconstruction
and numeric integration do not establish whole-executable equality.

The current focused complete-unit build emits1859 bytes versus1867 original,
so the parser remains different. In particular, VC4.2 orders lexical termination
and result assembly blocks differently; equal-looking aggregate sizes are not
a match claim. A native integration attempt must include the full locale and
stdio owners for real errno backing. The previous classification integration
records eight unresolved stdio dependencies in
build/crt-character-classification-native/link.log; no substitute errno/helper
or narrowed source variant is authorized as a runtime receipt.
