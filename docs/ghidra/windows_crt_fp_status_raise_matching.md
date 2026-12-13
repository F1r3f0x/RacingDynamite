# Windows CRT raw x87 flag generation

Scope: complete91-byte helper RVA755F0, owned by crt_fp_status_raise. Original
Windows SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Read-only Ghidra program identity and complete instructions/callers are retained
in build/crt-fp-status-raise-next-ghidra.json; Ghidra's empty C decompilation is
incorrect and is not adopted. Original xword loads establish exact10-byte numeric
operands at4BC920 and4BC930. Canonical80 fields encode2^1041 and
(1+2^-63)*2^-4095 respectively; explicit integer initializers and layout assertions
reconstruct those finite values without copied instruction or opaque data blobs.
No original padding between operands is claimed as reconstructed. Measured
matching and validation are recorded below.

## Recovered operations and compiler boundary

The original caller is the still-unsourced masked-result handler75150, which
passes raw hardware flag bits1,4,8,10h,20h from its corresponding error branches.
The helper processes invalid, overflow, underflow, divide-by-zero, then inexact;
flag2 and other bits are ignored. It does not clear preexisting sticky flags or
change the caller's control word. Invalid conversion uses the huge80-bit operand
and FISTP32. Overflow stores that operand to binary64 and retains the two waiting
status captures and intervening waits. Underflow stores the tiny80-bit operand to
binary64. Division uses FLDZ/FLD1/FDIVRP and pops the result. Inexact stores FLDPI
to binary64. Overflow and underflow also set precision when masked; these effects
are not replaced by directly ORing a status word.

The retained source uses C for all five bit tests, stack allocation and return.
Only the hardware instructions and waits use inline assembly. Typed scratch has
an asserted12-byte layout: integer conversion at0 and binary64 store at4. The
canonical80 operand has asserted10-byte size and word/exponent offsets0/4/8;
integer, half-word, flag and double widths are also checked. Both numeric operands
retain writable source storage, matching their original .data permissions; this
routine does not modify them. Their mathematical meanings are independently
validated from the complete compiled significands/exponents, not merely by a raw
initializer prefix comparison. Global correspondences identify actual xword-load
operands, not nearby equal constants. No padding/section-order recipe is claimed.

An initial all-assembly block with manual ESP changes caused a VC42 EBP frame and
93 bytes. A compiler-owned typed scratch candidate had91 bytes but seven initial
prologue bytes differed. Naked/zero-offset variants naturally shortened an operand
and remained different; no encoded instruction or padding byte was inserted.
An intermediate DWORD-based scratch trial was rejected because VC42 used DWORD
store width despite the explicit QWORD override on the typed field. The retained
scratch uses a real double field with an explicit width assertion. Moving the
ordinary conditional gates into C lets the compiler schedule the flag load before
allocation, recovering the entire original91-byte body naturally. None of the
naked/manual-stack or incorrectly typed variants is retained.

Focused build/matching/deb1311634a049138b51f05ce840fae0 reports a full
relocation-aware match. Original code SHA256:
58a92f6769f5c0f8b834d6ef1e0e6c716d90eeefda66f1d96724826c60588fe0.
Three DIR32 operands resolve to the two authenticated source-built numeric values;
all remaining instruction bytes, branches, waits and return agree. This is a
function match, not an exact executable or reconstructed historical compiler
profile/layout. No previous match or comparison rule is relaxed.

## Native hardware validation

Current-batch receipt
build/crt-fp-status-native/a82f86c4457842f5bcda54fd618e337c/result.json
binds the actual complete production object, probe source, vectors, executable,
masked results and five trap records. Tested object SHA256:
be0284efcc5e6dc81a2dffcdd0234658ff4221d87c5cde5eac3da7b5ca0458c4.
Pinned VC++4.2/LINK build this whole unit into a Kernel32-only /NODEFAULTLIB
probe. There are no service models, copied original instructions or substitute
math helpers. A fixture-only unreferenced fltused datum supplies no runtime
behavior and does not replace the production FP linkage record.

6144 normal native calls cover every low8-bit flag combination,256 seeded full32
patterns, twelve precision/rounding controls and64 preexisting sticky-flag values.
An independent integer bit-mask oracle checks all six returned sticky flags:
invalid1, divide4, overflow8 plus precision20h, underflow10h plus precision20h,
inexact20h. Two live x87 values, TOP, tags and the original control word are checked
unchanged. Undefined x87 condition bits and unused empty register payloads are not
asserted by this independent oracle.

Five additional fresh native processes unmask one exception each. An actual OS
exception filter records the hardware-delivered exception and terminates the probe;
it does not rewrite context, manufacture a fault or resume the helper. Observed
classes and source-relative fault offsets are:

| Requested flag | Exception | Function offset |
| --- | --- | --- |
|1|C0000090 invalid operation|16h|
|4|C000008E divide by zero|48h|
|8|C0000091 overflow|29h|
|10h|C0000093 underflow|3Ch|
|20h|C000008F inexact result|56h|

Each saved control word and corresponding cause status bit is checked. All five
offsets identify actual waiting instructions in the complete original/source
instruction sequence. These are native source observations, not original native
execution, general trap-resumption certification or proof of every CPU workaround.
The first continuation-based fixture was discarded after recurrent traps; the
retained observational fixture exits on the first real exception and makes no
continuation claim.

Full completion and the staged gate must preserve all374 previous matches, all82
existing units/833 definitions and export authoritative SQLite to both dashboards.
This helper adds one91-byte function match and two10-byte data correspondences.
The inspected unary/binary exception handlers74C30/74CF0, masked-result handler75150
and record bridge74DE0 remain unsourced. Their complete original instructions and
callers are retained in build/crt-fp-exception-next-ghidra.json and
build/crt-fp-exception-original-next.txt. The record's preserved fields, the
uninitialized exception-code path and the original control-field restoration
masks require separate reconstruction; no partial bridge or guessed record is
introduced here. The two region blockers,25 unresolved production symbols,
complete CRT dispatch, original executable layout and exact EXE equality remain
unfinished.
