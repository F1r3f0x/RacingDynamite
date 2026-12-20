# Particle gateway: complete C recovery

Baseline `8e017ce6` has803 source functions,730 relocation-aware matches,
73 differences and zero comparison blockers. Matched forms are315 C/C++ without
assembly,24 hybrid and391 assembly bodies. The complete race owner contains104
functions,75 of which already match. This batch targets Race_UpdateSceneryParticles at RVA34190,
496 complete bytes. The production frontend remains C; historical language and
original source spelling remain unknown.

## Authenticated instructions, data and callers

The original Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The gateway fingerprint is
`8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e`.
Its complete extent includes449 instruction bytes, three compiler alignment
bytes and the44-byte eleven-entry switch table. None is excluded or supplied
from the original. The caller is Game_StateDispatcher, RVA172B0.

Identity-first, read-only Ghidra evidence is retained in
build/particle-timer-c-evidence/original-evidence.json, SHA256
`ebbe5d0d5167f501230a2612af97247d8db8692a6b1fdb13bb414bcbc473490b`.
Its seven responses cover the complete gateway/caller and incoming call windows.
Producer evidence in the producers/original-evidence.json child has SHA256
`9afd1554a91b4b2b577ff054d907d2ab9da6df8d2d00aa26dc3d4323e07dc7da`.
Those seven responses cover reset1FE60/556, elimination44890/898 and callers.
Every returned byte is independently checked against the authenticated PE;
Ghidra analysis changes are discarded.

The original loads the seven-track integer interval directly with FILD, before
publishing the incremented binary32 timer. It compares the integer against the
published timer. After Menu_UpdateItemGroups it reloads the interval/index,
compares before spilling the interval, and compares each extended subtraction
before its timer spill. The gateway's unordered paths and zero/negative-period
nontermination remain part of reconstruction.

Reset1FE60 initializes the elimination count from the live racer count;44890
decrements that same DWORD. The gateway reads it before adding the racer offset,
then compares the racer's39C field. Existing HUD readers and both producers
remain unchanged instructions. These are mutable data cells, not MMIO or
thread-synchronization declarations. The compiler declaration hypothesis is
tested against actual instructions; no historical type qualifier is claimed.

## C expressions and controlled hypotheses

Retain the existing mutable interval storage and values6,20,2,4,12,9,12,
the writable elimination-count zero backing, all neighboring data and assertions.
Agree ordinary mutable declarations in race_scene_init.h, race_state_reset.h
and the duplicate reset declaration. No object becomes const and no new backing
or original address is introduced.
The exact typed-extern spelling in zero_fill.json agrees with that declaration;
all recipe addresses, evidence, dimensions, labels, flags and emitted zero-region
bytes remain identical. The declaration check remains exact.

In the pinned compiler, the former volatile integer interval view produces a
MOV/stack-copy/FILD sequence. The ordinary mutable view permits the native direct
integer load. Real calls still separate the two interval observations. Removing
the unnecessary volatile elimination-count qualification permits its native
load before the pointer addition. Widths, signedness, storage and ABI stay fixed.

Used int32 period and float timer/interval values express the actual lifetimes.
The negated greater-than tests retain unordered entry; the subtraction loop's
greater-or-equal test retains its different unordered exit. This reconstruction
depends on the pinned compiler's native x87 excess precision and spill schedule.
It is verified from all emitted instructions, not inferred from standard C
arithmetic or assumed portable to another compiler/profile.

Reuse the existing unsigned slot counter for both loops. Declare the real
unsigned byte offset before that counter, initialize the offset after the live
racer-count gate, and retain modulo32 address arithmetic and the484C stride.
Both values are used; no dummy declaration, empty assembly barrier, added check,
allocation, padding, donor, source split or new callee is introduced.

Twenty-nine audited copy-path controls cover the initial C expressions,
compare/publication order, mutable interval view, offset/count gate, distinct
counter and pointer snapshots, expression trees, array/record indexing, timer
value lifetimes, copied header qualifier control and shared-counter declarations.
The best distinct-counter form matches496 bytes but renames private numeric
labels and changes one already-different sibling's code generation. Reusing the
counter with offset declared first retains the match and all103 other complete
race code/reference tuples, including existing private identities. No address
map change is needed. One additional expression control compiled before a
driver variable-name error stopped its audit; it is retained separately and
excluded from the29 audited controls. The corrected v2 controls supply results.

All trial sources are complete translation units under build/particle-timer-c-evidence.
Reports retain sources, commands, objects, hashes, full owner comparisons and
complete non-code storage checks. Copied-path controls are experiments until the
actual production-path and full preservation gates pass.

## Production qualification and remaining work

The complete real-path C gateway strictly matches496 bytes using existing
correspondences. It naturally emits FPO `(0,496,1,0,5134)`, agreeing with original
`(34190,496,1,0,5134)`: four local bytes, no parameters, four saved registers,
EBP used as a general register and14 prologue bytes. The former hybrid emitted
524 bytes and FPO `(0,524,3,0,517)`. No instruction or frame record is patched.
The hybrid reference remains available in Git at8e017ce6.

Full completion must retain every prior match and source form, all803 other
complete code/reference tuples,1927 public identities,1093 layout assertions,
complete initialized/zero/unused storage and all other native frames. Run the
unchanged20-case/thirteen-owner calibration, required tests, fidelity/export
audits, fresh pinned-library production link and both normal staged gates.
Receipts live under build/particle-gateway-c-adoption. The accepted result must
be731 matches,72 differences and zero comparison blockers; matched forms must
be316 C/C++,24 hybrid and391 assembly. Only the new496-byte C match is credited;
compiler-provided library routines remain external provenance.

This does not certify the whole game or executable. Remaining differences,
other assembly-backed source recovery,175 unproduced renderer-fragment bytes,
absolute image layout, complete metadata, two clean identical release builds
and required native smoke checks remain unfinished. Literal executable equality
must still be established separately.
