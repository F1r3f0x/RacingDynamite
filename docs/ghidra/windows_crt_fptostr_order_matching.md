# Floating digit rounder initialization order

Owner crt_float_format, complete production decomp/src/crt_float_format.c.
Scope _fptostr RVA71C30/129 bytes, cdecl void(char *, int, CrtFloatingDigits *).
Authenticated Windows SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original filenames/TU boundaries remain unknown. Existing record offset/size,
pointer, binary64 and mutable-state assertions are retained.

Identity-first readonly Ghidra instructions/callers are in
build/crt-fptostr-order-ghidra.json. Independent full129-byte decoding and all
three complete callers are in build/crt-fptostr-order-original.json: scientific
formatter310 bytes (call46BE2E), fixed formatter251 (46BF63), general formatter176
(46C036). All737 caller bytes decode completely. The caller bodies and references
are unchanged; no claim of executing their digit-generation dependency is made.

The prior129-byte C body differs at eight argument-load/prologue/initialization
bytes. Native code reads the record argument into ECX before the buffer argument
into EDX, then loads its mantissa into EBP before initializing the ESI output
cursor. Separating the two existing pointer declarations from their initializers
and assigning mantissa before cursor recovers the complete native sequence.
The final change adds no alias local, volatile view, assembly, branch, access,
compiler option, byte insertion or comparison exception. It does not infer
historical variable names or compiler qualification from this function match.

Five complete-TU trial sets retain66 sources/objects/exact commands/comparisons:
build/crt-fptostr-order-candidates (12), -refine-candidates (32),
-sequence-candidates (16), -final-candidates (4), -minimal-candidates (2).
Twenty match; all preserve the other14 complete function bodies/references and
unit data. The selected minimal C-separate1-record0 from the last set uses only
the original cursor/mantissa variables. Both minimal candidates match; comma
sequencing, typed volatile reads and the extra record alias are unnecessary.

The decimal algorithm is unchanged: prefix the guard digit0, copy/pad exactly the
positive requested count, terminate, and round when the next signed byte is at
least ASCII5 and the original count was nonnegative. Carry through9s may change
the guard to1 and increment the signed decimal-point field with native32-bit wrap.
Otherwise the compiler's native forward intrinsic strcpy removes the guard,
deliberately overlapping buffer+1 and buffer. Negative count suppresses rounding.
No capacity check, character validation, overflow repair, memset replacement,
modern host formatting or error handling is introduced.

Fresh /tmp/probe-crt-fptostr-order.py executes all129 source bytes with no external
callee/API model and no original-code fallback in the source lane. All958 paired
states agree in ordered reads/writes, faults, GPR/EIP/EFLAGS, x87, stack and data:
906 normal cases and52 faults. Independent integer/decimal-string arithmetic
checks792 complete destination buffers and record increments, including negative/
zero counts, padding, ties, carry, leading zeroes and INT_MAX record wrap. Other
cases cover non-digit bytes, mantissa/output aliasing, guarded argument/record/
mantissa/output reads and writes, and20 prior-C terminal fault differences.
All958 prior read/write traces differ in startup argument-read order. Sixteen
incoming-DF cases are explicit machine fixtures, not a supported C ABI extension.

The direct target uses no globals/relocations. Separately, four unchanged complete
unit initializers authenticate12 file-backed bytes (mode, exponent, rounded byte,
e+000/NUL literal), plus the four-byte COMMON digit-record pointer against the
original loader-zero virtual tail. No padding address recipe or final linked
placement is inferred. All other98 runtime units, all14 sibling function tuples,
headers, data and established matches must survive full and actual-index gates.

A fresh pinned native fixture archives all59 complete CRT objects and fails at
_Menu_InitModelDataThunk and _WinMain@16. No native executable runs; the planned
rounding fixture is not a native validation pass. Full production linking still
needs missing game definitions and original layout. Expected full comparison is
543 relocation-aware matches/485 differences/one blocker among1029 reconstructed,
preserving all542 prior matches. The general formatter remains175 versus176;
source-built byte-for-byte executable equality and game acceptance are unfinished.
