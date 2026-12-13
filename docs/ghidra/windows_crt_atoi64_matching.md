# Windows CRT signed64 decimal input

Owner crt_integer_input, existing complete production translation unit. Scope
RVA0x6A0D0+223, with established atol6A010+164 and atoi6A0C0+14 preserved.
Baseline2792720 has413 relocation-aware matches,462 different,two blocked among
877 reconstructed functions. Authenticated target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first original instructions/callers are in build/crt-atoi64-inspection-next.json.

The pinned archive's member at109820 defines all three original functions in
separate complete COMDATs. The new parser is appended to that existing whole
production unit, not split into a per-function replacement. It reuses the same
classification expression and actual compiler64-bit multiplication helper.
No persistent storage, guessed address, assembly exception or runtime substitute
is introduced. Full comparison and component behavior are under validation.

The original reads and skips table-classified byte whitespace, consumes one sign,
then multiplies modulo64 and adds a signed32 digit delta extended to64. That
sign extension matters for nonstandard mutable classification tables marking a
byte below ASCII zero as a digit. Both accumulation and negation use unsigned
arithmetic to preserve original wrapping, then return signed64 bits. Invalid
inputs and overflow do not update errno; input reads remain unchecked. Original
pointer/callee fault order and alternate locale paths are not modernized.

## Complete-byte and behavioral evidence

build/crt-atoi64-library-identity-next.json authenticates all401 bytes across the
three full original COMDATs, every relocation and the archive linker member.
Locked library SHA2562605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370;
member offset109820, SHA256
7ea19df23e3cb251f3d35d40cdfa21c228f03ded18ff4cc124b00b26fb43545e.
The member's .file record says atox.c; this is qualified archive filename evidence,
not a claim about the final application's historical compile/link layout.
Original atoi64 extent SHA256:
cf141bb34374cd8cef0591692df9b6bb35ae2f86612ac25ad53cdc6f1562f0b3.
The archive is read-only evidence and is never linked into production or tests.
The Ghidra xref query finds no defined caller for this static original entry;
that empty result is recorded without inventing a call site.

Focused whole-unit build/matching/18f62a126b24471abfdb4aeecb9c12e3/build.json
matches all three functions in full:164,14,223 bytes, with zero differing bytes.
The prior178 matched bytes and references remain unchanged. No alignment gap is
trimmed, acquired or copied, and the matching profile/correspondences are unchanged.

The focused directory's crt-atoi64-native-receipt-next.json identifies a fresh
native Wine test linked from five complete actual production objects: integer
input, arithmetic, locale, heap and small-block support, plus a pinned-compiler
probe and the real kernel32 import library. /NODEFAULTLIB excludes a host CRT.
There are38376 native calls (12792 per parser), each checked against an independent
Python modulo32/64 oracle. Default and two custom classification tables, limits
0/1/2/4, signs, long overflow strings, embedded NUL, all nonzero byte values and
random inputs are covered. The genuine classification and compiler multiply code
execute; unused locale/heap bodies are not replaced. The native component provides
an explicit four-byte errno fixture because its actual stdio storage owner is
outside this link. It supplies no helper or API implementation. Native results
preserve that scalar, the full28-byte x87 environment and two live80-bit values.
The receipt binds source-object, probe, vector, result and executable hashes.

crt-atoi64-component-audit-next.json binds27285 additional paired original/source
executions through the five genuine parser/ctype/multiply bodies. There are26982
independent integer oracle checks and303 matched faults. Inputs end at a guard
page and are read-only; null/unmapped text and class pointers, NUL classified as
space/digit, signed extreme multibyte-limit values, mutable tables, caller errno/
doserrno, two live x87 values, callee-saved registers and stack cleanup are checked.
The models contain no helper or OS substitute. Unexpected source transfers into
original code and NLS services are rejected. These tests do not certify real NLS,
native invalid-pointer handling, all possible alias/uninitialized states, a full
CRT/game execution or executable equality.

The final full-queue and actual-index builds must preserve every413 baseline
match, the prior two definitions in this unit, and all91 other units' runtime
material. The new function owns no persistent data. Required tests, fidelity,
database/export audits and fresh production-link results are retained with the
full build. Unmatched regions and unresolved game/math functions remain unfinished.
