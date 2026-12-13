# Windows finished-voice reclamation

Owner: `audio`, complete production `decomp/src/audio.c`. Authenticated target
SHA256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline97ef8f7/run534 has700 relocation-aware matches,384 differences and zero
blockers. This batch recovers the complete85-byte function at RVA67120. It also
records the independent unresolved volume-table encoding investigation at66030;
that production function remains unchanged and different.

## Original and caller evidence

Fresh identity-first, read-only/discard Ghidra inspection is retained in
`build/audio-reclaim-ghidra.json`, with decoded original/caller instructions in
`build/audio-reclaim-disassembly.txt`. The complete85-byte body has no callees.
The incoming call465F31 pushes the real pool pointer and performs caller cleanup
before prioritization465F3A and scratch clearing465F42. Existing36-byte voice and
10252-byte pool types, their field/layout assertions and shared data views remain.
Original Windows source-unit identity remains unknown; this is the existing
reconstruction owner.

The original loads its argument into ECX before any saved-register pushes, then
saves EBX/ESI/EDI. EDX is the current voice and ESI the previous retained voice.
Frequency+16 must equal zero and retention_mode+28 must differ from exactly one
before removal. Negative/noncanonical frequencies remain retained; noncanonical
retention values other than one do not prevent removal of a zero-frequency voice.
The function publishes the following link to head or previous->next_active,
appends the removed pointer at pool+9220+4*live_free_count and increments the live
count at+10244. It then reloads current->next_active at+32 after those stores.
That reload is essential for overlapping links/counter/free-stack aliases.
Removed descriptors are not freed, cleared or sanitized. Capacity, indices,
cycles and pointers remain unchecked. Empty and normal completed calls return1.

## Complete-unit vintage C recovery

The old C emits85 bytes but20 bytes differ, including the initial stack-read/save
order and current/previous register allocation. Sixteen complete-unit C trials
vary the two consumed-local declaration/initialization orders and loop spelling:
`build/audio-reclaim-c-trials/` retains full sources, objects, source hashes,
compiler commands and logs. CL10.20.6166 uses unchanged /TC /O2 /Gy /Z7.

Declaring current before previous, while preserving the existing initialization
and every statement, emits the authentic complete85 bytes. This is the only
production code edit. No new assembly, helper, unused declaration, pragma, runtime
data, header/type/layout change, correspondence, mapping or comparison exception
is introduced. The whole original extent is compared, with no relocations,
trimming or padding. All1086 other function/reference tuples across119 complete
owners, including all700 established matches and the pending table, remain
unchanged. Historical notes and matching runs stay append-only.

## Current-machine validation

The paired diagnostic executes original and actual complete source bodies,
comparing all GPR/flags, full fixture/stack memory, ordered memory accesses and
fault prefixes.219 cases comprise203 returns,13 faults, two bounded cyclic-list
prefixes and one observed corrupt-return escape stopped before foreign code.
All33 original instruction starts are covered.196 independent normal list and
free-stack oracles check retained order, removed publication order, untouched
removed links/fields and final counts. Ten alias/count/stack cases exercise the
original unchecked behavior. Bounded cycles and corrupt returns are not relabeled
successful function calls and do not execute a fallback body.

Fresh native diagnostics link every actual complete production object with
pinned LINK and the established support/import recipe. Both lanes prepare pools
by executing the actual original/source88-byte initializer, then invoke their
actual85-byte reclamation bodies. Independent normal oracles and original/source
comparisons cover all GPR/flags, entire65536-byte fixtures,8192-byte guard prefixes
and1634848-byte shared-zero backing. Native cases include unaligned pools,
noncanonical predicates, head/frequency/previous-link/count aliases, protected
head/link/free-slot/counter state and guard faults at individual descriptor reads.
An additional caller with its argument slot inaccessible checks that the first
argument read faults before any saved-register store.

The original lane is separate authenticated diagnostic PE input, loaded with
HIGHLOW relocation and RWX probe pages. It provides no production instructions.
Exception observation records access faults/partial state and redirects solely
to observer stack restoration, never resuming or repairing reclamation. There
are no modeled game callees, source fallbacks or default CRT substitutions.
Native constructor/reclamation execution does not establish whole-game or
original loader-protection acceptance.

Full completion, required unit/fidelity/database/export checks, preservation and
strict linked-layout/import/retention audits accompany the batch. The ordinary
actual-index gate rebuilds all119 owners and both numeric producers; literal
compiler/support artifacts are retained and checked through a fresh final link
and probes. SQLite and both dashboards export from the genuine current run.
Receipts retain exact fresh results, command/input/artifact hashes and limitations.
Relocation-aware function matching remains distinct from original executable
layout, two clean identical builds, native game acceptance and exact executable
equality; different and unreviewed reconstruction remains unfinished.

## Current complete-owner C restoration

The later envelope context temporarily required a protected assembly reference.
The current recovery at [windows_audio_reclaim_c_recovery.md](windows_audio_reclaim_c_recovery.md)
restores the ordinary C body after DirectSound silence, preserving all65 audio
matches and the natural original0307 FPO row. Its fresh converter-context diagnostic
and complete-owner controls supersede assumptions that earlier C failures made the
assembly permanent. Historical component receipts above are not reused as current
validation or whole-executable certification.
