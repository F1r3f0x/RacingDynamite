# Windows memory/CRT references and small vector recovery

Owners: `memory`, `crt_heap`, `math3d`; complete production TUs `mem.c`,
`crt_heap.c`, `math3d.c`. The vector header return declaration is included.
The shared exit correspondence also declares the production `resources`,
`race` and `platform` error-path consumers; their source is unchanged.
Affected RVAs: `0x46560`, `0x6ae60`, `0x65960`, `0x65aa0`, `0x65ac0`,
`0x65b70`. Target Windows PE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No authenticated extent, layout assertion or comparison was changed.

The separate project-local Ghidra session called `get_program_info`, then
successfully disassembled all six functions and retrieved their caller xrefs.
Authenticated PE disassembly independently confirms their instructions. Callers
include asset-load error paths to `00446560`, the CRT allocation retry call at
`00469459` to `0046ae60`, vector-lighting callers of the dot product, the
normalizer's call at `00465ac9` to length, and lightmap callers of normalize/add.
These are Windows instructions and call sites, not DOS or old behavioral receipts.

## Reference recovery

`Mem_FatalOutOfMemory` is the complete 24-byte entry at VA `00446560`. It pushes
`004997b0`, calls log entry `0045b5c0`, removes four bytes, then calls original
exit `004697e0` with argument 1 and retains its original cleanup/return sequence.
The emitted compiler literal
`??_C@_0CM@ODKA@Out?5of?5memory?0?5please?5refer?5to?5t@` contains exactly
`Out of memory, please refer to the manual!\n\0`. Its full bytes, including NUL,
were compared with the authenticated target at `004997b0`; that exact operand
address is now bound. The function source and its message remain unchanged.

Resolving that literal exposes the remaining `_exit` COFF callee operand.
This is the C name `exit` with its compiler decoration. The complete original
18-byte wrapper at `004697e0` loads status from `[ESP+4]`, pushes 0, 0, status,
and calls `00469840`, then cleans up and returns. The adjacent quick-exit
wrapper at `00469800` instead pushes 0, 1, status. The correspondence binds
the observed normal cleanup wrapper, not the adjacent quick-exit entry.
Its authenticated code hash is
`4525e85d65a85a1dba87b79c38eaaa8b0fccffaa35859f0062c497cc1c36fa39`.
The common routine's zero cleanup flag traverses exit callbacks and initializer
tables before process termination. This establishes the call correspondence,
not byte identity of a complete source-built CRT shutdown implementation.

The complete 33-byte `Crt_CallNewHandler` entry at VA `0046ae60` reads the
callback DWORD at `00525c1c`, returns zero for a null callback or zero callback
result, and otherwise returns one. It pushes the caller's size DWORD, calls
the loaded pointer, and removes four bytes. This directly binds the existing
volatile `g_crtNewHandler` with its cdecl size argument; it does not reconstruct
the still-adapted raw allocator or new-handler installation/lifetime policy.

## Vector arithmetic and observed return dataflow

`Vec3d_Length`, VA `00465aa0`, has a complete 27-byte original extent. It loads
and squares X, loads and squares Y, adds, then loads and squares Z, adds and
uses `FSQRT`, returning the x87 result. The former single C expression caused
the pinned compiler to emit X/Z/Y accumulation. Sequential named C accumulation
produces the observed X/Y/Z order without assembly or new spills. Focused
comparison verifies the entire 27-byte COMDAT, not a prefix or numeric tolerance.

`Vec3d_Add`, VA `00465b70`, has a complete 33-byte original extent. EAX is
loaded from the second stack argument, ECX from the first; each component is
loaded through EAX, added to ECX's component and stored through ECX. EAX remains
the source pointer at RET. The C definition and header now represent that
observed result as `const Vec3d *`, returning `b`. This is a representation of
the binary's EAX dataflow, not a claim about the unknown original C declaration.
Existing source consumers ignore the result; pointer arguments, cdecl cleanup
and in-place writes are preserved, including aliases. Explicit source-first
addition and this result liveness produce the complete original 33 bytes.
Original calls at `00465422`, `0046546a`, `00465491`, `004658a8`, `004658c4`
and `004658dc` retain their two-pointer calling interface.

## Normalize zero and retained comparison behavior

The complete 53-byte normalizer at VA `00465ac0` calls length, compares its
extended ST(0) value with binary32 positive zero at `0047af14`, then spills
length to binary32 before reading status. `TEST AH,40h` decides whether to call
scale/divide. The original comparison-before-spill and unordered behavior must
remain; do not repair the tiny/nonfinite input behavior through a new C check.

The compiler's unnamed `$T610` operand was not bound globally: such local names
can collide across TUs or change when source evolves. Instead the source names
the same binary32 positive-zero value as the unique external C symbol
`g_math3dNormalizeZero`. Its const-volatile type retains the memory comparison;
the emitted FCOM/spill/status sequence remains the original one. The target's
four bytes at `0047af14` are `00000000`. This is an operand correspondence,
not a claim of completed linked data placement or pooling.

## Explicit unfinished dot product

`Vec3d_DotProduct`, VA `00465960`, remains different. Its original 29 bytes load
the second argument into ECX before the first into EAX and multiply the first
two Y/Z pairs in the observed operand order. The current pinned C output has
the same length but eight differing bytes in argument-load/register and multiply
operand selection. Equivalent expression/temporary/volatile-read trials did
not solve it; the original source body was restored. Do not count it as a match
or disregard NaN operand order because the arithmetic is usually commutative.

All comparisons use complete pinned-compiler production TUs. Existing matches
must survive the full workflow and actual staged rebuild. Relocation-aware
function matches do not establish CRT/link layout, a complete source-built
executable, two clean identical executable builds or native game acceptance.
