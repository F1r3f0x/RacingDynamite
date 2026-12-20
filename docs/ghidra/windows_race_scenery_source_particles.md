# Scenery-source particles at RVA2B5D0

Owner race, complete decomp/src/race.c. Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Native extent1612 bytes, sole observed no-argument gateway call4342C2. Identity-first
read-only Ghidra disassembly/decompilation/xrefs and data/caller records are retained
in build/race-secondary-source-update-ghidra.json and
build/race-scenery-source-data-ghidra.json. Existing Ghidra weather naming/comment
is not accepted semantic evidence: this producer handles source kinds302 and305.

The source pointer is the observed zero DWORD525E6C, published by unsourced scene
initialization at41C1D0. Its consumed records have descriptor/kind/timer/phase words
at0/4/8/12 and16-byte stride; no allocation capacity or array backing is inferred.
The existing live count552F78, canonical animated descriptor pointer54F908/32-byte
layout,100-byte scratch639330, UV table497FF8 and real RNG/FTOL/publisher are reused.
The second UV pointer498088 is the existing table at row9, not duplicate storage.
Sixteen consumed readonly binary64 cells479FD8..47A050 are numerically initialized
as1,150,75,.5,1024,3,10,100,50,20,5,7,4,25,2,0. No guessed address or raw code is used.

Kind302 increments its wrapping timer, compares its fresh value against RNG+1,
and may emit smoke/reset the freshly reread source timer. A separate RNG*10/FTOL
choice may emit a type5 spark. The following kind305 test rereads the source base
and kind independently; it is not an else-if. Kind305 starts a phase after timer40,
computes two random positions on every positive phase, emits only on even phases,
and increments/resets the phase after15. Its vertical RNG is deliberately consumed
and discarded before loading0, adding10 and multiplying1024. The resulting velocity
is constant10240 under the ordinary control word. Do not repair this quirk.

All source/descriptor index arithmetic, coordinate shifts, timer/phase increments
and descriptor-Y+200 use native32-bit wrapping. Descriptor pointers are reread or
cached at the actual call boundaries; no null/index guard is added. Smoke initializes
scratch through byte91 but preserves the last8 bytes. Spark writes only through
byte79; the remaining20 bytes stay live/stale. Publisher arguments retain the same
canonical scratch address and existing25-DWORD copy/priority behavior.

## Pure C review

The [review](../../tracking/behavior/0x2b5d0.json) replaces the six X/Z
assembly blocks with C. Smoke and burst keep the Y descriptor for Z even if
the base changes during the Z draw. Spark reloads it. Resetting the kind 302
timer during the gate draw can suppress smoke while still allowing a spark.

The [differential replay](../../tests/scenery_source/run.py) compares 106
cases including ordered shared accesses, boundary faults, packet bytes, pool,
seed, x87 control, exception flags and stack balance on return. Changing burst
field 0x2c from 399 to 398 fails 24 cases. The [native gateway](../../tests/scenery_source/caller.c)
with seed 219 consumes 24 draws for smoke, spark and burst in that order.
It also rejects the mutation. These checks exclude residue in empty x87
registers, private fault frames, rendering and whole-game equivalence.

## Historical matching trials

Integer control, pointer publication, comparisons, affine random arithmetic,
the wrapped Y+200 expression and the deliberate discarded RNG use ordinary C.
Only the six X/Z position blocks retain scoped x87 operations/FILD timing across
actual RNG/FTOL calls. They are arithmetic, not opaque instruction blobs or
copied original code. No integer register is pinned outside these blocks.

The full initial candidate emits1602 bytes; C arithmetic reduces it to1595.
C-discard and wrapped-Y forms pass the component. A direct C position form
emits1583 but changes physical x87 residue at ordinary case301 (kind302,timer2,
seed14), despite agreeing on integer publications. A direct cached-Z form also
fails physical x87 state at case468 with descriptor-base mutation. Both are
rejected; see build/race-scenery-source-c-positions-paired.log and
-c-cached-z-paired.log. These reproducible observations qualify the remaining
position assembly exceptions; they do not prove every possible C form impossible.
The final combined C gate/Y form remains different from all1612 native bytes.

The first C gate trial passed a weaker live-pointer fixture. The fixture was
strengthened to replace the source timer with zero during the actual RNG call,
changing the emission decision. The combined C gate/Y form also passes that
stronger check; earlier receipts remain historical. Executed source trials are
retained in build/race-scenery-source-{c,more-c,live-gate}-trials.json. No assertion
or physical x87 comparison was removed to accept a source candidate.

The fresh522-case component executes five actual source functions from four
complete production units: producer, normalized RNG, CRT generator, private FTOL
and particle publisher. It has no callee models, erases original executable code
in the source engine and checks all eight physical x87 registers plus control,
status and tag. Ordered fixture writes, call sequences,100-byte publications,
faults, final data and cdecl preservation agree, including12 memory-fault cases.
General integer register/flag snapshots still differ and are not certified equal.
Neither are FIP/FDP/full CPU, native game, thread atomicity or executable layout.

Independent checks include455 emission/RNG/timer/phase cases,247 complete scratch
publication cases and47 constant-vertical-velocity cases. Fixtures cover nonpositive
and live multi-record counts, both IDs and ignored IDs, timer/phase overflow,
phase15/16 reset, arbitrary descriptor indices, signed coordinate endpoints,
wrapped Y+200, non-default x87 controls/nonempty stacks, partial/protected records,
bad descriptor pointers, protected scratch/pool, a full pool/distance rejection,
and live source/count/descriptor/kind changes at actual child entries. These
bounded fixtures are not general concurrency or original heap ownership proofs.

Full and actual-index audits must preserve every504 established match and every
existing race body/reference, all98 other runtime units, all prior data and all
headers/profile flags. Only four mutable bytes (the source pointer) and128 numeric
readonly bytes are introduced. A fresh link must remove only_Race_SpawnScenerySourceParticles from the
previous14 unresolved roots, without substitute helpers or duplicate definitions.
Required tests, fidelity/import/data audits, current database/dashboard exports
and a fresh staged rebuild remain mandatory. Matching and complete production
layout remain unfinished; this is no executable-equality certification.
