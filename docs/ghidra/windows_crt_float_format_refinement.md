# Scientific formatter address refinement

CRT floating-format ownership: complete RVA6BDB0, VA0046BDB0..0046BEE5,
310 bytes, ordinary cdecl char *(double *,char *,int,int). Target image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only Ghidra instructions and callers are retained in
build/crt-format-refinement-ghidra.json. Direct callers are6C0A0's adapter at
0046C0BB and the format dispatcher at0046C15C. No project analysis is changed.

The existing C body has the complete native extent. Its only differences were
the two register operands of ADD at function offsetsB4/B6 (operand bytesB5/B7).
The native expression adds the mode-dependent byte offset to cursor first, then
adds precision. The previous pointer expression instead added precision before
cursor. Commutative operations were never normalized by the comparator.

Express the first addition as native32-bit address arithmetic, cast its result
back to char *, then add precision. The existing pointer-width assertion binds
the cast to this PE32 target. This restores the native ADD order without assembly,
padding, changed addresses, compiler flags or comparison rules. The volatile
mode reads before and after strcpy remain distinct, preserving aliased/global
state observations. No precision clamp, exponent repair, output bound or behavior
change is added. The original complete-function byte comparison is the evidence;
ordinary source equivalence alone is not substituted for equality.

Focused complete-TU trials are retained in build/crt-format-refinement-trials.json.
Redundant parentheses and reversed source operand spelling leave the two bytes
different. The integer-pointer-cast variant produces a310-byte relocation-aware
match and preserves all12 prior matches in the complete15-function unit. The
other two formatters remain different. No other declared candidate is applied.

Full and actual-index audits must preserve all98 other runtime units, all14
sibling bodies/references and every496 prior match, with only6BDB0 added. The
complete non-debug data and relocation material must remain identical to HEAD.
Twelve initialized bytes (mode, exponent, rounded flag and e+000/NUL) and the
four-byte loader-zero digit-record pointer are authenticated separately. These
are existing canonical definitions, not new backing or a final placement recipe.

This is a relocation-aware function match. The experimental VC4.2 profile is not
historically qualified, and whole executable identity, production linking,
original section ordering and native game acceptance remain unfinished.
