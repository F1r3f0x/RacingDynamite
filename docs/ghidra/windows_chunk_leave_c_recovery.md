# Matching C recovery of chunk-stack release

The [C behavioral review of the tail predicate](../ports/chunk-remaining.md) supersedes the historical assembly-backed status below for `ChunkInput_HasRemaining`.

Owner: the complete `decomp/src/chunk_input.c` translation unit. The recovered
routine is `ChunkInput_Leave`, RVA `0x68BB0`, 73 bytes. The compiler-context scope
also includes its still-different parser caller at RVA `0x68300`, 2,125 original
bytes. Baseline `83414162` has 729 relocation-aware source matches, 74 differences
and zero comparison blockers. This replaces an existing assembly match with C;
it adds no matched function or matched-code bytes.

## Original instructions and live state

The authenticated Windows image SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The release extent SHA-256 is
`8ebb3af1046dcd626bea17297b66be29b85cd010f5c402e017877a375cb6e79f`.
Its original FPO row is `(0x68BB0, 73, 0, 0, 0x0108)`.

Identity-first, read-only Ghidra evidence is retained in
`build/chunk-leave-c-evidence/original-evidence.json`, SHA-256
`49cd491f13ecf0ae98e47922369eafedb5832f4898a8db6f87f9dee5ebec9394`.
All memory reads in its 15 responses are checked independently against the
file-backed PE. They include both complete routines and the actual caller
windows. Nine direct parser calls target release. No original analysis changes
are saved. The separate unsigned-remaining investigation retains identity-first
release/remaining evidence in `build/chunk-stack-frontend-evidence`.

The original first compares the live head and saves ESI. A null head returns
without touching cursor or freeing storage. Otherwise it captures the owning
link of the final node. It reads length before start, adds them as wrapping
32-bit values, publishes the cursor, reloads the owning link for the real CRT
`free`, and clears that captured link after the call. Callback mutation of the
head or link is not repaired. Cycles, invalid nodes and aliasing remain unchecked.
The C uses the existing 12-byte node, volatile views, actual globals and real
`free` declaration. It adds no storage, helper, assembly or validation policy.

## Complete-owner controls and adoption

Restoring the ordinary C body from `ff516b9` now produces the complete matching
73-byte routine under the current pinned `/TC /O2 /Gy /Z7` conditions. Earlier
72-byte failures in `windows_chunk_input_matching.md` describe their historical
complete-unit contexts, not an impossibility proof or original-language evidence.
The historical source language remains unknown.

The nine-function owner retains all eight prior matches and its complete ordered
non-debug storage: section names, flags, logical sizes, bytes and relocations.
The other seven matching code/reference tuples remain identical. The compiler
emits the original release FPO fields directly; the prior naked implementation
emitted zero flags. No public header, layout assertion, address correspondence,
processor profile, runtime-library policy or original range changes.

The unedited parser changes from 2,097 to 2,101 compiled bytes, against 2,125
original bytes. Register allocation, spills, scheduling and local switch offsets
change; it remains explicitly different. Its source statements and frame fields
remain unchanged. This is not a new parser match, full machine-state preservation
claim or native parser/game certification. The existing parser's private-frame
and read-schedule limitations remain unfinished. The full preservation review
must identify this one changed code/reference tuple rather than report all
804 compiled definitions unchanged.

Used inline-end accessors, local lifetime/definition positions, meaningful local
names, actual field-declaration groups and word types do not remove that parser
side effect. Sources, actual compiler commands, objects, hashes, logs and strict
reports remain under `build/chunk-leave-inline-controls`,
`build/chunk-leave-c-context-controls`, `build/chunk-leave-c-declaration-controls`,
`build/chunk-leave-c-field-controls` and `build/chunk-leave-c-type-controls`.
Two early local-rename generators also renamed a structure member and fail C2039;
those are invalid generated candidates, not evidence against valid C. Corrected
name controls are retained separately in the field controls.

## Independent exclusions

`ChunkInput_HasRemaining` at RVA `0x68C00` stays assembly-backed. Complete-owner
C and explicitly C-linked C++ comparison forms produce 65 versus 62 bytes. `/G4`
does not fix that result; `/G5` emits 75 bytes and regresses another owner match.
Unchanged C++ first fails five legacy implicit `void *` conversions; explicit
allocation conversions compile and preserve the assembly baseline's eight matches,
but do not recover the remaining predicate in C++. Built-in `bool` is unsupported
by this pinned frontend. These are concrete rejected hypotheses, not evidence of
the game's historical language or assembly provenance. Receipts remain in
`build/chunk-stack-frontend-controls` and `build/chunk-stack-processor-controls`.

The placement loader at RVA `0x19A90` remains 315 bytes with 18 differences after
three meaningful name controls and four scoped-lifetime controls. The backend
selector at RVA `0x56AF0` remains 30 bytes with two differing register operands in
both frontends, six definition contexts and used inline-initializer controls.
Their production code is unchanged. Their fresh original backend evidence is
`build/backend-c-evidence/original-evidence.json`; the complete-owner comparison
reports remain in `build/placement-name-controls`, `build/placement-scope-controls`,
`build/backend-c-context-controls` and `build/backend-c-inline-controls`.

## Required preservation and remaining work

The calibration recipe adds live linked-tail release as case 16 across ten
complete owners. Two fresh baseline builds must retain all sixteen complete
matches and reproducible code/reference signatures. Full completion, all tests,
fidelity/export audits, a fresh pinned-default-library link and the normal staged
gate must preserve all 729 matches, 1,093 assertions and runtime provenance.
Expected source-form change is C/C++ 308 to 309, hybrid 24 unchanged, and assembly
397 to 396. Current proof artifacts are retained under
`build/chunk-leave-c-adoption`; prior assembly remains recoverable through Git.

The 74 differences, assembly/hybrid recovery debt, absolute code/data/debug
placement, two clean identical release builds and native smoke acceptance remain
unfinished. A successful production link or relocation-aware function comparison
does not establish literal executable equality.
