# Complete vector-family C recovery

Target: authenticated IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Scope: all twelve Vec3d routines at RVA65910..65B91, moved from math3d.c to the
complete vector_math.c owner; all six remaining Math3d graphics routines at
64B80,64C00,64FF0,65030,650B0,655F0 are protected dependencies. Their complete
extents and every existing layout assertion remain unchanged. The original
filename, translation-unit boundary and C/C++ language remain unknown.

## Authenticated instructions and callers

Fresh identity-first read-only Ghidra evidence is retained at
build/math-c-evidence/original-evidence.json, SHA-256
ab7ba202e33a34edd54a3b801d0d1049078bf1e0ad7d4d7deccd8ce660739303.
All20 responses include complete dot/cross/lighting/quad extents, xrefs and
caller windows; every memory response was checked against the authenticated PE.
Earlier complete vector range/type evidence remains in windows_math3d_vectors.md.
Dot RVA65960 has29 bytes and routine SHA-256
64d49f50826ed3219aa51ee2b1d8bc13189212bc3830319420c7ae928b4aefb6.

The dot loads b into ECX and a into EAX, multiplies b.y*a.y and b.z*a.z,
adds those extended x87 results, then adds b.x*a.x. It returns extended ST0
without a binary64 store/reload. Preserve (Y+Z)+X, operand-read order, zero/NaN
behavior, 24-byte vectors and component offsets0/8/16. The existing four dot
layout guards remain compiled. Public cdecl names and all callers remain intact.

## Complete-owner hypotheses

Direct C expression/pointer controls retain operand/register differences. A live
static inline component-product helper gives the complete dot in C, without an
emitted helper function. Monolithic-owner trials then disturb cross or quad
entry scheduling. No new assembly, byte payload, padding, fake declarations,
address guesses or comparison changes are justified by these failed controls.

The authenticated vector family is contiguous and has a shared interface. Test
that complete family as a reconstruction owner, retaining all twelve functions,
while keeping all six graphics consumers together. This is a source-organization
hypothesis, not recovered original compiland evidence. In the complete vector
unit, place the recovered dot and its used helper after vector addition. C matches
all twelve; the unchanged C++ frontend control differs in cross product. This
supports the selected reconstruction frontend, not historical C.

The complete graphics unit initially has a13-byte lighting register swap. Moving
the unchanged complete lighting definition after texture modulation and before
quad setup preserves all six complete bodies. Other tested positions and a used
pixel-helper alternative remain different. The earlier private FTOL include now
precedes lighting; compiler declaration/definition context is recorded rather
than padded with unused declarations. No graphics implementation is rewritten.
Actual full commands, logs, sources, hashes and comparisons are retained in
build/math-family-trials-v2/report.json and
build/math-graphics-order-trials/report.json (direct-before-setup).

## Storage, private identities and adoption

The only canonical unit/zero backing remains in math3d.c at47AF10; the vector
owner uses its actual shared extern. All original initialized/BSS/unused-zero
storage stays intact. Qualify compiler-private numeric identities by comparing
the complete ordered non-code, non-debug section sequence, flags, logical extents,
payloads and relocations against the accepted math object. The unchanged16-byte
section has SHA-256
266d520b0cb2eeadbc8c0b65fb322c0c2b82a5dee78dbaa51cf34ddc4be58163.
Its actual static type0/storage3 definitions at offsets0 and8 map old $T657/$T658
to new $T582/$T583 at authenticated47AFB8/47AFC0. Original instruction-width/value
and address evidence remains in windows_resource_projection.md. A scan of all64
accepted production objects found no other definitions/references to either new
name, and neither name was already configured. These are used numeric identities,
not guessed instruction donors. Keep historical aliases for earlier receipts.

Adoption requires focused comparisons of all eighteen routines, full completion,
two-build twelve-case calibration, required tests/audits/exports, fresh production
linking, all804 code/reference checks, all1093 retained layout assertions, and
the normal staged/commit gate. Synchronize source ownership, calibration cases and
authenticated code-order source paths without changing original ranges or hashes.
Only dot changes source form, hybrid to assembly-free C/C++; total matches stay
separate from that recovery. Old assembly remains in Git history. Final executable
layout,75 differing routines and native game acceptance remain unfinished.
