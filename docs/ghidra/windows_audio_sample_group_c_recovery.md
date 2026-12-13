# Sample-group release and mixer table

The audio owner at commit `76f748b5` contains 67 tracked functions. The two
definitions changed here are Audio_FreeSampleGroup (RVA 0x594D0, 53 bytes) and
Audio_BuildMixerVolumeTable (0x66030, 106 bytes). Both already matched. Their
original SHA-256 fingerprints are respectively
`37133490a229fe1b88ccbf7066df6314fe38476029f7575eb34edac7e1a876e7` and
`5589f3fb22052fdad03ad9befd7f15906ddb46687032ced6387f6a0362d3b61c`.

## Release and its callers

Calls at VA 0x458CE3, 0x458D58 and 0x45942B pass a group pointer on the stack.
The callee captures the base in ESI, walks 16 four-byte slots with EBX and
decrements EDI. Each nonnull slot is passed to Audio_FreeSample. After the walk
it passes the captured base to the runtime free and returns one. The C loop
retains both lifetimes and the unchecked reads. The neighboring reset routine's
128-entry scan of a 16-entry group remains as observed. The original FPO tuple
is (0x594D0, 53, 0, 1, 0x0307). The C compiler now emits those frame fields
directly. The earlier assembly definition emitted zero flags.

The table caller at 0x465EA4 passes the step. The producer captures the table
base, loops over 128 rows and reloads the caller word once per row. Both
128-element half rows use wrapping 32-bit additions and a signed right shift by
16 before storing a word. In both ramps EBX holds the accumulator and ECX the
store cursor. The negative ramp starts at minus 128 times the level.

## Complete-owner experiments

Under pinned VC4.2 /TC /O2 /Gy /Z7, the count-first release loop matches in its
existing definition position. With the former table declarations this changes 38
of the table's 106 bytes, starting at offset 3. Single declaration swaps and
initialization order controls leave differences. Testing a shared group capacity
or array type also disturbs the release or the silence producer. A separate series
tested the lifetimes of the half-row counter, sample and output address.

Keeping both loop counters' declaration positions and testing the four remaining
live table variables recovers both strict matches. The declaration order is
index, row, accumulator, table, level, column. The adopted complete owner retains
all 65 matches and every initialized and zero-storage contribution. The previous
assembly reference remains in Git at the baseline commit. The shared table step
qualifier, production flags, public declarations and source order carry over.

The same complete candidate compiles under /TP. Its decorated symbols leave all
67 existing mappings unresolved. Wrapping the owner in external C linkage as a
separate experiment restores 63 matches, with differences at the table and
silence entries as well as the two previously differing functions. Audio's
historical language remains unknown. The cdecl group callers use ordinary pointers.
DirectSound's vtable calls through the COM interfaces are SDK evidence. The
authenticated NB10 record identifies a PDB by signature 0x338AD983 and age 1356.
The local original asset tree contains no matching compiland records.

## Other emitted code

Only the already-differing Audio_ConvertScratchToOutput (0x66150) and
Audio_InitDirectSound (0x67920) change code/reference tuples in the audio owner.
Their extents change from 4,304 to 4,300 and from 1,456 to 1,460 bytes,
respectively. The original extents are 4,036 and 1,531 bytes. Neither receives
match credit. No source statements in either function changed.

Across 4,929 PCM fixtures the old and new builds agree on the measured outputs,
faults and global-read traces. Both agree with the original on 4,913 core
observations. The 16 inherited-direction-flag cases and 4,285 original
global-read trace differences remain. Separate arithmetic checks cover 1,024
stable-format inputs plus the live-sign alias case. These checks cover the
converter only. Native whole-game acceptance remains open.

Complete trial sources, commands, objects, comparisons and read-only Ghidra
captures are under `build/audio-group-release-review`. The two captures start
with program identity and check every memory read against the authenticated PE.
Their SHA-256 digests are
`62629e10521d2512c72a173c24cc5f59547c83cd513b2938427f6ad0dce83ddc` and
`6559ab5cbbf63851ff8a6c32f3e1e32e92468c0577d2104e80e680169bdd5b37`.
