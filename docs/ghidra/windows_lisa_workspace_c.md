# Workspace callbacks in ordinary C

Baseline `b75f886af7fe306c8d3b2c3bb66abf811ed7a6b1` has803 source functions,
730 relocation-aware matches,73 differences and zero comparison blockers.
Matched forms are315 C/C++ without assembly,24 hybrid and391 assembly bodies.
Local C replacements match both protected assembly references, but have not passed
project-wide preservation and are not adopted. Production retains the original
protected implementations and complete112-byte matched range union. Original
source language, return declarations and compiland boundaries remain unknown.

## Ownership and original interface

The complete owner remains `decomp/src/lisa3d.c`. The two entries are
Lisa_InitRasterizerWorkspacePrimary RVA4FF20/56 and B52010/56. Their header declarations
and two address-only entries in `decomp/metadata/lisa_command_tables.c` belong
to this scope. The native dispatcher4F070/121 and already-differing consumers
4BB90,4FF60,50693,51470,52050,52800,52ECB are inspected dependencies. No complete
extent, source owner, original address, flag or compiler option changes.

Both workspace entries read the allocation flag once into EAX. A nonzero guard
returns that raw word. A zero guard allocates7208 then2408 bytes, publishes each
result, sets the flag1 even if allocation fails, and returns the second pointer
word in EAX. No success check, cleanup or retry is added. The actual dispatcher
invokes table addresses without C stack arguments and saves/restores EAX, EBX,
ESI and EDI around each call. These two callbacks consume no register arguments.
Both actual C/register adapters and the complete40-byte initializer table agree.

Authenticated original FPO records are `(RVA,56,0,0,0)`: zero local and parameter
words, zero prologue/save flags. The old reconstruction's three unused formals
instead emit `(0,56,0,3,0)` despite identical instructions. The no-argument C
definitions naturally emit `(0,56,0,0,0)` without metadata rewriting.

## Specific C hypothesis

A uint32_t result initialized from the volatile guard and returned on both paths
preserves the native MOV/TEST and EAX result. The second malloc result is stored
and returned directly, with no extra volatile pointer read. Every nonzero guard
word remains distinct; the return is not converted to an allocation-success
boolean. Complete production-unit controls retain both56-byte code/reference
tuples and recover both original frame records.

Unsigned, signed-word and pointer-return controls also produce the native code.
None proves the historical source signature or language. The selected uint32_t
model describes the observed raw machine word. The earlier void-C CMP-memory
failure was not evidence that these workspace entries required assembly. Their
protected references remain in production. Other genuine register-input callbacks
retain their protected implementations and independent recovery debt.

The existing callback array is an address view consumed by the assembly
dispatcher. Two explicit LisaRasterizerCallbackFn casts retain this view for
the no-argument word-return entries. No C expression invokes that incompatible
table type. No adapter, helper or runtime operation is added. Complete code-free
table controls preserve132 initialized bytes,32 DIR32 relocations, the original
order and sole public table definition.

## Complete-owner experiments and authentication

Thirteen complete-owner controls retain all96 existing LISA matches and nine
differences across1365 strict comparisons. They cover A, B and both replacements;
existing versus moved definition order; unsigned, signed and pointer results;
an unchanged source/header copy; an unchanged/candidate pair at identical paths;
and no-argument A, B and both definitions. Production files are not changed by
these controls. Sources, headers, commands, objects, logs and hashes remain under
`build/workspace-return-*`; the combined audit is
`build/workspace-return-controls-audit/report.json`.

Copying unchanged headers already changes five differing functions. The fixed-path
pair isolates further compiler-context changes. Already-differing high-level
consumers can change register/scheduling choices; their source statements remain
unchanged and their reconstruction remains unfinished. These effects never justify
downgrading a prior match, changing a prototype without ABI evidence or adding
unused declarations. Fresh production comparisons must protect every other owner.

The first direct shared-header production trial is rejected by the preservation
gate:718 matches,80 differences and five unresolved private names, with twelve
prior matches regressed. The rejected receipts remain under
`build/workspace-return-c-adoption/rejected-direct-prototypes`; no matching-history
row is appended. Protected baseline730 is unchanged. Affected old matches are
3DF0,4380,C520,E690,FFA0,115B0 in menu;18130 in resources;200E0 in platform;
20D10 in race_countdown;407C0 in race;5A3C0 and5A830 in network. Five failures
are unresolved renamed compiler-private identities. Of the seven comparison
differences, six change instructions or extent; one has identical instructions
and a renamed constant correspondence. Narrow declaration placement and visibility need complete-owner controls,
not dummy declarations, incorrect prototypes or relaxed comparisons.

The production-path audit also observes EDX/ESI allocation changes in the unchanged
623-byte phase function51470, which remains different from its629-byte original.
References are identical. This is another unfinished dependency, not a new match
or fresh native execution certificate.

Fresh identity-first, read-only Ghidra sessions retain32 responses and20 memory
reads independently checked against the authenticated original SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The receipts in `build/workspace-return-word-evidence`,
`build/workspace-return-expanded-evidence` and
`build/workspace-return-caller-table-evidence` cover complete original bodies,
actual caller windows, both adapters and the full callback table. Analysis
changes are discarded. Original frame checks use the authenticated debug overlay
and actual complete-unit COFFs, not a fabricated placeholder.

## Later complete-owner controls

Further production-path controls test private workspace declarations, zero-stack
private initializer prototypes, /G3,/G4,/GB, /Op and /Op-, existing-definition
order and bounded menu expressions. Evidence-backed same-slot private-symbol
correspondences recover reference-only failures; they do not cure code changes.
Removing the redundant parent declaration in menu.h from the zero-stack trial
restores Menu_FilterCarIndex. Menu_SignDouble still changes its native55-byte
duplicated x87 compare to51 bytes; countdown and network code also regress.
No header, mapping or compiler-profile change is adopted.

A complete-menu /TP control needs explicit C runtime linkage, four used pointer
casts, a string terminator correction that preserves every data byte and a writable
caption view. With the contradictory duplicate declaration removed, it compiles
and retains complete non-code contributions, but produces92 matches,17 differences
and five unresolved private constant identities, regressing15 prior matches.
The five blockers concern four previously public constants becoming private;
invented aliases are not adopted. Correct COFF logical section names, rather than
raw string-table offsets, are used for the data audit. These results establish
neither historical C nor historical C++.

The expanded original context receipt has124 responses and SHA256
`248ff11e9dfa978f381c65bdcb610a87b9a7cb26d20bc3ebcc2eadc0a039ddb3`;
the menu compatibility evidence has126 responses and SHA256
`89288ea285f6c618e21c38a35954a0d728e2848741099a1e9a98555afcdf4d0f`.
They are retained under build/workspace-header-context-evidence and
build/workspace-menu-cpp-evidence. Complete controlled sources, actual compiler
commands, objects, reports and restoration checks remain under the corresponding
build/workspace-*-controls directories. The source/header files are restored to
b75f886. No rejected trial appends matching history or changes accepted counts.

## Preservation and limits

Adoption requires fresh full completion, calibration, required tests,
source/data/public/frame/layout audits, fidelity/exports, a pinned-default-library
production link and the normal actual-index/commit gate. The local candidate would
move two functions from assembly to C/C++, but that progress is unqualified.
Accepted forms remain315 C/C++,24 hybrid and391 assembly bodies; total matches730,
differences73 and blockers zero. The rejected and investigative proofs live under
`build/workspace-return-c-adoption`. Compiler-owned routines remain external
provenance. Original absolute layout, remaining high-level recovery, whole-game
native smoke acceptance, two clean identical release builds and literal executable
equality remain unfinished.
