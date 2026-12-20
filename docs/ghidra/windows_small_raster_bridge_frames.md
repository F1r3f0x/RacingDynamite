# Compiler-managed rasterizer initializer bridges

## Scope and original evidence

The existing complete owners remain menu.c and lisa3d.c. Both public wrappers
have three signed32 cdecl stack arguments (width, height, opaque mode), call the
real private initializer with EAX/EBX/ESI, and return1 even when it fails. Preserve
that unconditional result, all argument bits, access/fault order and register saves.
The private121-byte initializer at RVA4F070 begins PUSHAD and consumes those three
registers. Its interface is positive evidence for the existing narrow assembly
bridge; no new assembly exception is introduced.

| Public entry | Owner | RVA / complete bytes | Original SHA-256 |
| --- | --- | --- | --- |
| Menu_InitRasterizer | decomp/src/menu.c | 2BE0 /27 | 37592fa9bbdb9645c1bdfa7eef5d8eda42a6f0ce146facdf652c2b0aae9b255a |
| Lisa_InitRasterizerBridge | decomp/src/lisa3d.c | 3E6A0 /27 | d8f59ea6172881449acd8aec910aeb5eaee078c7f9640b569ba3197ce3cbe952 |

Target is the authenticated standard Windows image, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only Ghidra evidence, full wrapper/private callee bodies and
actual caller windows are retained under
`build/small-raster-bridges-20261129/evidence/`. `original-evidence.json` contains18
responses, SHA-2563ebffccca18afe0127dc450341391c3b92ff8da468414764cd1a2aad4e722ca2.
The independent LISA wrapper and callers are in
`lisa-bridge-original-evidence.json`; its authentication receipt binds every read
and original fingerprint independently to the PE. Unsaved analysis is discarded.
Historical language and original source boundaries remain unknown. Production
keeps each complete owner's C frontend, header paths, linkage and processor profile.

## Source and frame recovery

Replace each naked body with named parameter transfers inside the existing
private-register assembly block and an ordinary C return1. VC4.2 supplies both
outer saves, the constant result and the epilogue:10 of27 instruction bytes.
The three actual argument transfers and real call remain17 bytes of inline
assembly. Both complete instruction/reference tuples are identical to their
protected controls. This moves two functions from whole assembly to hybrid;
assembly-free C/C++ totals and total function matches do not increase.

The complete original FPO table has1012 records. Both native frames have zero
locals, three argument words, two saved registers and a two-byte prologue:
`(entryRVA,27,0,3,0x0202)`. Each compiler naturally emits
`(0,27,0,3,0x0202)` instead of its old naked zero-flags placeholder. The original
record is present; it cannot be omitted. No metadata writer, new runtime object,
instruction producer or data/address correspondence supplies this recovery.

Mandatory source guards require the complete strict body match, unique exact
original frame and already-correct compiler FPO record, including its relocation
and section flags. Mandatory linked guards require the actual function/owner,
complete executable extent and unique exact overlapping FPO record at the actual
map RVA. Tests reject old placeholders, altered fields, missing/duplicate/removed
rows, wrong relocations, changed bodies, trimmed extents, overlapping preceding
frames and foreign linked owners. Full linked-game instruction auditing remains
mandatory. The earlier menu32-byte natural-absence guard is unchanged.

The ten private LISA initializer adjustments (seven original absences and three
parameter corrections,617 code bytes) remain intact, outside this new public
bridge check. Their recipe, source parameter caveat and existing counters retain
their previous meaning. The new public bridge has its actual three stack arguments.

## Complete-owner controls and preservation

Baseline commit is18e1046202cea9bf135a0a322c941ec0c612e522.
Each wrapper uses one fresh unchanged canonical control and one candidate: two
actual compiler invocations per hypothesis, below the eight-case limit. Sources
are retained by reachable candidate Git trees; actual objects/logs remain at
recorded build paths. Scratch checkouts and Wine prefixes have command lifetime.

`menu-formal/review.json` independently checks296 artifact hashes and228 complete
function comparisons, retaining all114 raw code/reference tuples, backing/publics,
private numeric identities and107 existing matches. Only its target FPO changes.
`lisa-formal/review-complete-regions.json` checks296 artifact hashes,210 source
function comparisons and212 complete-region comparisons. All106 physical bodies
and all backing/publics remain;96 existing matches and9 differences are preserved.
Only that target FPO changes. Neither source edit requires new global mappings.

The initial independent LISA review used the calibration helper's single-region
case model and therefore reported95/10. The existing production comparator already
handles Lisa_DrawPerspectiveRows' two complete regions (1111+2174 bytes). The
corrected independent review uses the same explicit region mappings and strict
complete-region comparisons, retaining both regions without trimming. The original
review and correction remain; no production comparator or claimed match changes.

Full preservation must verify all804 physical game bodies, all790 raw frame records
and1909 publics, all existing layout assertions and initialized/zero backing.
Only the two native FPO payload flags may change. The actual linked image review
must measure its changes; source matches do not certify original absolute layout,
literal executable equality, two clean target-identical builds or native acceptance.
Calibration retains all25 existing assembly-free cases. Shared debug tooling
requires the full test suite, audits/exports, production link and fresh manual/index
and normal commit-hook gates before adoption.

## Rejected race wrapper and concrete retry condition

The independent32-byte Race_ExecuteRasterCommands at38030 was also tested with
C-managed frame/result/return around its existing private ESI call. The wrapper
matches exactly and naturally has no FPO row, agreeing with the original. It
cannot be adopted: the complete owner loses the protected C-only particle updater
Race_UpdateSceneryParticles/496 and a compiler-private lap-time numeric lookup.

Six actual compiler invocations and their source snapshots/objects are retained
in race-frame, race-caller-scope, race-caller-predicate and race-caller-break.
The initial wrapper context grows the updater to500 bytes, first differing at
raw offset193. A block-local remainder restores the native x87 FCOM/FSTP loop and
496-byte extent. Two signed CMP/Jcc opcodes remain different at offsets428/434
(VAs43433C/434342): native CMP[count],EDI/JG versus CMP EDI,[count]/JL. Reversing
the equivalent relation and an explicit live-count exit both retain those two
mismatches. The latter can rename compiler-local labels; its raw caller body is
unchanged and the strict placed-region comparison still reports two differences.

A written reassessment bounds that final distinct control-flow case using the
previously documented live-break mechanism. Afterwards the target rotates.
One read-only preparation assertion used435 instead of the measured434; its
zero-compiler-invocation correction remains recorded. No source-name grid,
unused declaration, instruction/extent modification or assembly replacement is
used. Production race.c, its C-only updater and matching.json remain unchanged.
The exact wrapper alone is insufficient; retry requires a new compiler/lifetime
mechanism that restores the protected caller and evidence-backed numeric identities.
Failed trials do not establish original handwritten assembly or abandon the target.
