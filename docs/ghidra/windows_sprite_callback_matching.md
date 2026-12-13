# Native sprite callback stack-side-effect removal

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline eb5d606:359 relocation-aware matches,454 differences,2 blockers among815
reconstructed functions. Owner: renderer; callback RVA572b0 and original caller
RVA57250. The successful preflight declares the complete renderer.c unit and this
document. An initial preflight typo57220 was rejected as unknown; no scope override
was used. No original assets, layout assertions, addresses or ranges are changed.

## Original instructions and caller

Fresh read-only Ghidra program identity precedes all eight function, disassembly,
decompiler and caller requests in build/sprite-callback-next-ghidra.json; all nine
requests succeed. The callback's complete extent is one RET, followed by alignment
outside the function. It has no loads, stores, downstream calls or relocations.
Its one recorded direct caller is457262 inside the complete96-byte draw-list walker.
That caller pushes ECX at457261 and removes four bytes at457267. The C signature
continues to accept a header and use caller cleanup. Ghidra's inferred no-argument
stdcall signature does not establish that ABI; the actual instructions do.
No claim is made about uninventoried or indirect references.

The reconstructed callback wrote its parameter into an invented volatile local,
producing20 bytes and an extra stack write. Remove only the volatile qualification.
The existing header local is now an ordinary C copy with no externally observable
side effect. The pinned compiler eliminates it and emits the complete original
one-byte function. This is the authenticated native no-op, not a linker substitute
for an unreconstructed implementation. No assembly, padding or copied opcode is
introduced. No other source function changes.

## Complete-unit verification and limitations

Focused build/matching/489080535e9e4d3a83358692f7731a39 compares all41 reconstructed
renderer functions:5 matches,36 different. The callback's full byte SHA256 is
ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e.
All40 other complete renderer definitions retain identical bytes and relocations
against the previous actual-index build81ce772d883a41e6b0104fc60254a32b.
Non-debug renderer data, directives and COMMON definitions are unchanged.
A discarded `(void)header`-only variant also matches the callback but changes three
later differing renderer definitions through compiler allocation. Retaining the
existing ordinary local avoids those incidental changes. This is an experimental
compiler constraint, not a claim about historical source declarations.

The retained caller stays94 versus96 original bytes; neighboring triangle
submission and all other incomplete renderer routines remain unfinished. The
byte audit binds actual object hashes and repeats complete other-unit/runtime
material checks for full and actual-index builds. Full workflow completion,
required unit/fidelity/export/audit checks and the normal staged hook must preserve
all359 prior matches and export the genuine callback result to SQLite and both
dashboards. No native whole-renderer or game execution, complete production link,
original executable layout or exact executable equality is certified by this fix.
The two code-region blockers and28 unresolved production-link symbols remain.
