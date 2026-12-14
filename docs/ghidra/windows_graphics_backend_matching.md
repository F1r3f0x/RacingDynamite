# Graphics backend selection extent and branch layout

The later [C behavioral review](../ports/startup-backend.md) covers real memory startup and ordered dispatch publication. The compiler and register experiments below describe the former byte-matching workflow.

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline4f50871:363 relocation-aware matches,451 differences,2 blockers among816
reconstructed functions. Owner: graphics_dispatch, complete production unit.
Preflight declares selector RVA56af0/30 bytes, source and this evidence. The
experimental profile correspondence in matching.json applies only to this unit.
No original range, callee/data address or layout assertion changes.

## Authenticated instructions and retained source

All five fresh read-only identity, metadata, full instruction, decompiler and
caller requests succeed in build/graphics-backend-next-ghidra.json. Independent
complete original selector/installer instructions and inventoried callers are
retained as graphics-backend-original-callers.json in audited build directories.
The native selector loads backend into ECX, tests it, and branches past the two
installer calls for every nonzero value. Zero calls surface then sprite installer
and returns1, ignoring both results. Nonzero returns2. No switch table exists.

The baseline C returns early for nonzero. Its29-byte object uses a stack-memory
CMP and puts that error return before the zero-backend call path. Express the
zero case first and use the bounded /G5 experiment for this complete unit. It
now has the original30-byte extent and original block/call/return layout. All31
established graphics functions remain strict matches, with identical raw bytes
and relocation references. Runtime data/directives/COMMON are unchanged; full
and actual-index audits also require identical material in all77 other units.
No assembly, padding, copied instruction payload, new state, dummy local or
comparison exception is introduced. The overall compiler profile stays unqualified;
these results do not establish the historical processor or exact original flags.

## Unresolved register choice and rejected alternatives

Two actual instruction bytes remain different, offsets1 and5: the compiled
MOV/TEST use EAX where the original uses ECX. Every other placed byte agrees,
including both complete actual callee references and both returns. This remains
different and unfinished. Nonzero-return ECX differs; before the first installer
call, original EAX is incoming and ECX is0, whereas source EAX is0 and ECX is
incoming. The audit records this witness explicitly. Ordinary cdecl return/call
behavior is not a claim of private-register or full instruction identity.

Default-profile zero-first/switch and volatile-parameter probes remain29 bytes.
Whole-unit /G3,/G4,/GB probes also remain29. /G5 with the old block order has30
bytes but17 differing bytes. Return-result, conditional-expression and definition-
placement variants add no strict match and are discarded. Only zero-first C at
its original definition position plus the evidenced /G5 trial is retained.
Complete32-function trial reports remain in build/graphics-backend-*-trials-next.json.
The adopted focused build499a9c401b2049c48eb84fade6eb04a2 honestly records31
matches and one difference, never a transient success claim.

## Component checks, independent file work and remaining scope

The complete original/source selectors execute for8192 paired operand/installer-
result fixtures:4096 zero values and4096 boundary/seeded nonzero DWORDs. All zero
cases call both installers in order and return1 even when the fixtures report
failure. Nonzero cases make no calls and return2. Return, stack/callee-saved ABI,
flags and stack bytes agree; the private-register discrepancies above remain
recorded. One paired inaccessible-argument probe faults at the initial load
with identical state and no calls. Installer services are explicit component
fixtures; native graphics initialization or complete-game behavior is not claimed.

Independent file preflight/inspection is in build/file-wrapper-operands-next-ghidra.json.
Seventeen complete-unit transferred-result/type/opaque-stream probes preserve all
seven old file matches but add none: File_ReadAt retains its one CMP operand byte;
File_Write retains its ESI/EDI assignment differences. Those source changes are
restored exactly and their genuine unrecorded trial reports remain in
build/file-wrapper-operand-trials-next.json. No failed candidate enters SQLite.

Full completion, required tests/fidelity/DB audit/export checks and the normal
actual-index gate must preserve all363 prior matches and export only the honest
new difference details to SQLite and both dashboards. Counts remain363 matches,
451 differences and2 blockers. The27 unresolved production-link symbols, original
layout, full byte-for-byte executable equality and native game acceptance remain
unfinished; extent agreement is not a function or executable match.


## Native register-flow follow-up afterde4768c

This follow-up supersedes the earlier unfinished selector status. Historical
source/behavioral/compiler observations above are retained.

Declared owner is the existing complete graphics_dispatch production unit.
Affected extent is Gfx_SelectBackend56AF0/30. Identity-first read-only original
body/caller evidence is retained in build/graphics-backend-ghidra.json, bound to
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
No public header, dispatch storage, callback ABI, address correspondence,
original extent, layout assertion or sibling function is changed.

Backend zero calls the real surface installer and then the real sprite
installer, ignores both returned values and returns1. Every other raw signed
backend value returns2 without calling either installer. The original loads
the argument into ECX before TEST; the previous30-byte C producer used EAX.
Six fresh complete-unit C forms at default scheduling are retained in
build/graphics-backend-c-candidates. Early-invalid, result-default/inverse,
switch, conditional-return and shared-result forms emit28..36 bytes. None
matches, although all preserve the31 established sibling matches. These are
finite tested producer limitations, not a claim that all C spellings are
impossible. The same six forms are also compiled under the actual retained
/G5 unit profile in build/graphics-backend-profile-c-candidates: four produce
30 bytes with17 differences, the others29/37 bytes. None matches, and all31
siblings remain unchanged. The existing /G5 policy and its historical evidence
are retained; no compiler/profile override changes.

A documented native register-flow exception expresses the complete nine
instructions through ordinary mnemonics, real named calls and a local branch.
The pinned compiler, under the retained whole-unit /G5 profile, emits the
whole30-byte match. No emit/padding/payload,
original-code call, fallback, extra globals or comparison/profile changes are
used. All31 sibling instruction/reference tuples and the unit's complete
runtime data/COMMON storage remain unchanged.

Fresh paired execution loads seven complete matching functions from three
complete production owners: selector30, surface installer146, sprite installer
181, workspace initializers84/84, handle initializer62 and descriptor copy114
bytes. Only malloc is modeled. All installer, workspace, handle-loop and
zero-ID descriptor-copy instructions execute from each lane's real body.
The source lane contains only compiled closure code and cannot execute any
unmodeled original code. Whole functions are loaded; no region is sliced to
make a comparison or run pass.

The86 cases produce68 returns and18 memory faults, with48 independent normal
return/state oracles. There are44 actual surface,42 sprite,78 workspace,38
handle and36 descriptor-copy entries. All nine selector starts and107 of138
closure starts are reached in both lanes; the remaining descriptor-copy
nonzero-ID branches are outside this initializer call scope. Full instruction
step GPR/EIP/flags, ordered memory/fault, final data/stack and x87 register/
environment state agree. Backend extremes, preallocated workspace combinations,
six null-allocation positions, allocation-time shared-state mutation, protected
dispatch/flags/pool/default/stack, return faults, repeated installation and
both DF values are covered. DF=1 retains the native backward descriptor-copy
behavior; null allocations still leave allocated flags set without an error.
Fresh manifest/object/probe hashes and coverage are retained as
graphics-backend-paired.json beside each checked build.

Full completion and actual-index checks still rebuild all100 units, preserve
all586 prior matches and refresh SQLite plus both dashboards. The intended
addition is one relocation-aware function match, not a new reconstruction or
resolved mapping blocker. Real heap/graphics/game execution, complete production
linking, original executable layout and whole-file equality remain unfinished.
