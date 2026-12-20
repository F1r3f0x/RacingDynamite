# Typed ghost car-copy cursors

Owner: complete `decomp/src/race_ghost_motion.c`. The changed routine is
`Race_LoadGhostData`, RVA `0x20240`, complete original1571 bytes. Its713-byte motion
sibling at `0x45940` remains protected. `Race_LoadStage3`, RVA `0x18C40`/386,
calls the loader at `0x18CB0`; no caller, header or ownership changes.

The authenticated Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The loader extent SHA256 is
`51b6a1acb30bae8a170bb1d1b60ae354ae6be1f46355d72549144c70da063014`.
Identity-first read-only original/caller evidence remains in
`build/ghost-record-stream-20261129/original-evidence.json`, SHA256
`06bdec379e95686831f3f1e585da81247882b5075f45715ef705912cbf99feba`.
The materialization review independently rechecks all three complete original
extents and the actual caller against the PE. No analysis changes are saved.

## Source change and original loop

The car copy now uses two real typed DWORD cursors inside the positive-count
gate. Source is the captured model; destination is the existing2000-DWORD car
mesh. The unsigned index still resets to zero, increments once per copied word,
and is tested as signed against the same explicitly wrapping total expression.
The bound is recomputed for every admitted iteration; the capacity check and
real error/exit calls remain. Source and destination accesses stay volatile,
ordered read then write, with the native unchecked forward overlap behavior.
No bulk-copy library call, extra guard, count cache or storage is introduced.
The private car-word macro is removed because no use remains.

This complete source context emits the full70-byte car gate/copy span at loader
relative offsets `[0x268,0x2AE)` exactly, including native inputEDI/outputEBX and
counterEDX. The prior implicit indexed loop selected the opposite cursors.
The117-byte record stream at `[0xDD,0x152)` also remains exact. These are
instruction diagnoses within a still-different function, not new function
matches or additional accepted matched-code bytes. Relocation normalization
uses only authenticated correspondences; the full1571-byte comparison is retained.

The candidate is the exact retained C source in
`refs/candidates/ghost-car-copy-cursors-20261129/carcursors-g5`, SHA256
`88683ca54dc38b3cad660386d70453c8632f2f4475f951f58307452af7f19c5c`.
Every other source statement, extern declaration, existing21 ghost assertions,
header, initialized/zero value, processor setting and runtime policy remains.
Production stays C with the existing ownerG5 setting; historical language and
compiler flags remain unknown. No assembly reference is retired.

## Qualification and unfinished reconstruction

The complete loader still emits1551 versus1571 bytes. The first nonbranch
instruction mismatch after the exact copy is car-face compaction at relative
`0x2AE`; wheel copying, face allocation and descriptor scheduling also differ.
The complete comparator still reports different. This source correction earns
zero new matches and makes no native execution or executable-equality claim.

Qualification artifacts are retained under
`build/ghost-car-copy-adoption-20261129`: complete67-owner preservation, the
25-case compiler calibration, required tests, audits/exports, fresh production
linking and the actual-index/normal hook gates. The existing733 relocation-aware
matches and352 C/C++/22 hybrid/359 assembly forms must remain. All790 raw frame records,1924 defined publics and non-debug storage are
checked against the accepted baseline. The803 other bodies retain their complete
code/reference tuples. A successful link still does not certify original layout or equality.

Broader rejected research remains available through reachable candidate trees
and `build/ghost-context-followup-review-20261129/review-final.json`. Ordinary
wheel counters and separate cursor declaration/initialization recover native
local/cursor details and an18-byte subspan in another differing source context;
those larger candidates are not adopted. Same-source Z7/Zd/Zi controls produce
the same loader instructions. None proves original assembly or language.
