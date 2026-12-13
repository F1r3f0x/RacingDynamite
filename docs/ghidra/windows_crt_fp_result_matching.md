# Complete masked floating-exception result handler

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Existing owner crt_fp_exception, complete decomp/src/crt_fp_exception.c; original
source filename unknown. Baselinee01befc has751 relocation-aware matches,333
differences and zero blockers. Scope75150/704 is the result handler; inspect the
unedited exception bridge74DE0/876 and protect both existing187/232-byte wrappers.
Preflight: build/crt-fp-result-preflight.log. Fresh identity-first read-only Ghidra
bytes, constants and complete caller regions: build/crt-fp-result-ghidra.json/log.
Raw reads are independently authenticated against the target PE. Callers472158,
474C44 and474D04 belong to the real87-exception adapter and two math wrappers.
The bridge is called from the same three owners and remains different,884 versus
876 bytes; its source body and generated table extents are unchanged.

The original704 bytes decode as207 instructions with no embedded table or padding.
Twenty-five complete-owner C trials retain real status and decomposition callees:
16 vary overflow branch expression, explicit inexact state, separate adjusted
exponent lifetime and underflow labels; nine more invert the nonzero branch and
vary zero/mask call scheduling. None matches. Complete extents range696..707;
several704-byte forms still differ148/154 bytes. The703-byte closest form still
moves three mask updates before argument pushes, changes the zero branch layout
and swaps initialization scheduling. Artifacts: build/crt-fp-result-c-trials.py,
.json/.log, -c-refine.py/.json/.log, -original-compiled.asm and -best-c.asm.
Do not pad a C variant, normalize encodings, patch operands or split the region.

Use a documented symbolic assembly exception to preserve the native instruction,
x87, load/store, call and partial-fault order. The checked nonbacking44-byte frame
uses four saved words, fraction at16, decomposition output at24, return at28 and
arguments at32/36/40. Its12 local bytes are derived from offsets; pack4 and three
size/offset assertions describe existing stack layout without new runtime storage.
All old header/SDK layouts, assertions, qualifiers and writable numeric objects
remain intact. Every instruction is symbolic; no instruction bytes, filler,
assembler data directives, guessed addresses, new binding or profile is introduced.

Priority is invalid8/mask1, divide4/mask4, overflow1/mask8, then underflow2/mask10.
Only one priority branch runs; independent inexact10/mask20 handling follows.
Mask updates occur at the original points around real status raising. Overflow
uses the raw x87 comparison flags against zero and four rounding branches; positive
paths load the live high numeric word before the low word, while negative paths
load/negate/store the entire live double. Retain the original NaN/comparison and
unmasked-hardware-trap behavior; no modern floating-point policy replaces it.

Underflow reads high then low words, retaining signed zero unchanged on the zero
path while treating it as inexact. Nonzero values call the actual __decomp, spill
its x87 result and cache exponent minus1536. Below -1074, store positive zero,
including loss of a negative sign. Otherwise retain raw sign-comparison behavior,
clear the exponent, insert the hidden bit and shift the two-word significand only
when the adjusted exponent is below -1021. Lost low bits latch inexact; no rounding
increment is added. Apply the sign only on this latter path, publish high then low
words, raise inexact status if needed and clear the handled cause. Values outside
the normal intended scaling range are not clamped. Stack aliases, mutable constants,
unchecked pointers, partial writes and native fault state are preserved. Return
whether all low five cause bits were handled using the original register/flag order.

Focused pinned CL10.20.6166 build978d44226884433ca43522c383a87295 compares all704
bytes and verified references with zero differences. This is a relocation-aware
function match, not exact executable equality. The bridge's raw body stays884;
only equivalent compiler-local table-label names change. Both wrappers retain their
complete body/reference tuples. Require full completion preserving all751 matches,
264 tests, fidelity/database/export checks, append-only history, normal actual-index
gate and fresh production linking/code/data/layout audits. Preserve all20 relative
network starts and171 linker-fill bytes from the preceding layout batch.

A fresh native numeric observer links every complete production object with pinned
LINK and real DLL imports.36 finite/zero vectors cover all32 low cause combinations,
64 low masks and four overflow rounding modes:294,912 real handler calls and
1,179,648 checks against an independent integer binary64 oracle. Check exact output
words, priority/result return, four callee-saved register sentinels and x87 TOP.
Include both signs, minimum normal/subnormal inputs, exponent cutoffs460/461,
461..514 rescaling, discarded bits, exact powers and out-of-intended-range values.
All704 root bytes and the complete real __decomp/238, __set_exp/57 and hardware
status-raiser/91 bytes are independently rebound from fresh objects to the probe
image/map before execution. Retain source/object/image/command hashes in the unique
build/crt-fp-result-native/MANIFEST/result.json and final pointer
build/crt-fp-result-native-final.json. No service or production callee is replaced.

The native observer initializes masked hardware state. It does not establish
unmasked traps, asynchronous aliasing, native original execution, RaiseException
resumption or game acceptance. Its entry/oracle/ABI adapter are diagnostic only and
never enter the production link. Original absolute image layout, other function
differences, two clean identical builds and byte-for-byte EXE equality remain
unfinished.
