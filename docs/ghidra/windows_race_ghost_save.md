# Ghost-file completion and championship accumulation

## Reviewed C behavior

The [C saver](../../decomp/src/race_ghost_save.c) runs at the end of the
viewport fade. The [review](../../tracking/behavior/0x222b0.json) covers
19 comparisons against the Windows executable. With a best time of 200
centiseconds and elapsed time of 2 seconds, the original and C both save
at 64-bit x87 precision and skip at 53-bit precision. When the capture
index is zero, both read the preceding record. Each fill copies six words
and preserves progress. Serialization includes all seven words.

Only a zero write result triggers the log and exit. The nonzero errors
2000 and 2020 from [File_Write](../../decomp/src/file.c) therefore pass
through to pool destruction and settings persistence. The
[comparison](../../tests/ghost_save/run.py) scripts those results and
checks ordered writes, championship updates and the complete file image.
The [native test](../../tests/ghost_save/caller.c) runs the linked viewport
call and exit-state store, verifies two championship places through the
score and order fields, and reads back a 302,412-byte ghost. Changing the
place calculation to 5 minus rank fails three comparisons and the native
control. Fault register state, a complete viewport frame and a race finish
remain outside this review.

## Original investigation

Complete796-byte Windows root222B0 belongs to race_ghost_save; original filename
and translation-unit boundaries are unknown. The complete204-instruction SHA256
is ac498414479ce9260a8cec5efcabf0687039f53cdac83b50606f405d31029963.
The only direct caller is viewport36990 at437FB7, with no stack arguments. It
calls when its fade/music-volume conversion drops below1 while the finish flag
563C60 equals1, then publishes state2 at563D88. This child does not replace the
still-unsourced viewport. Its other two missing direct children remain38A60 and
3EF30, with further unsourced descendants.

Identity-first read-only/discard transcripts are build/race-finalize-ghidra.json
and build/race-ghost-save-data-ghidra.json. The complete796-byte read, caller
window, coefficients, numeric neighbors and13 score-view xrefs authenticate to
Windows target7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Independent Capstone evidence covers all204 instruction starts in
build/race-ghost-save-instructions.json. Original assets/Ghidra are unchanged.

## Native behavior

Save requires mode2, an unwrapped record counter, and the signed stored best time
multiplied by binary64 0.01 to compare greater than the live first-racer time.
The native x87 extended product matters: best200 * this coefficient is slightly
above2, so elapsed2 can pass at64-bit significand precision. Unordered skips.

For record indices below21600, fill from index-1 into all remaining records,
copying only six WORDs. The seventh progress WORD remains untouched. Index0
therefore reads the preceding record; negative and wrapping indices retain the
original unchecked32-bit arithmetic. Each component reloads the live buffer/index.
Allocate a fresh pool and302412-byte zeroed file image without new failure guards.
Store three low WORDs (car, track, private FTOL(time*100)), then unbounded `%s`
player-name formatting at+6. Serialize all seven WORDs of21600 fourteen-byte
records at+10; the final two bytes retain allocation initialization. Name overflow
can overlap the subsequently overwritten records. Format the52-byte local filename
with `GHOSTS\\%s.GST`. A zero file-write result logs and calls exit(1) without pool
release; success destroys the pool. No new truncation, bounds or cleanup policy.

Mode0 with signed current-track < reset-track increments the packed progress word
at639493 with32-bit wrap, then clamps only signed values above6. Positive racer
counts accumulate score-table words from racer+3A0 into563D00 with484Ch stride.
Reload count and base for the second phase, writing6-rank into the packed settings
view at6394D3. No racer capacity or new index guard. The existing225D0 settings
persistence child is unconditional on paths that return.

## Historical source and assembly exception

The complete initial vintage C owner emits797 bytes/195 instructions. /G3, /G4
and /GB retain797; /G5 emits811, all different under strict complete extents.
Literal source and exact-hash diagnostic are retained as
build/race-ghost-save-C-candidate.c and build/race-ghost-save-C-probe.py, with real
compiler objects/logs in fc49b502552b4411956701264544f036 and processor trials.
Seventy-five paired fixtures agree on file bytes and public game data, but all12
guarded memory-fault cases expose changed CPU context: direct global FILD becomes
an integer load/spill and delayed FILD after a base load; only two registers are saved; WORD copy and
championship register allocations/access schedules differ. The native four-save,
52-byte frame and partial-store fault state remain observable through exceptions.

The adopted explicit symbolic schedule preserves those accesses/registers, one
original internal scheduling NOP and the private conversion boundary. There are
no opcode blobs, _emit, copied code bytes, manufactured fill, shortened regions
or substituted production helpers. Ordinary numeric C defines the data. The
complete pinned owner compares all796 bytes and all verified references. The
assembly exception reflects measured C/fault differences, not a claim that the
historical source filename or language is known.

## Data ownership

Five new correspondences bind readonly binary64 0.01/100 at479A40/479A48,
the30-byte writable error string at4991B0, the14-byte filename format at499164,
and a36-byte numeric physical view at492A24. The latter preserves rank0 reading
the preceding1.3 high DWORD, ranks1..6 yielding10/7/5/3/2/1, and ranks7/8 reading
following3/7. This observed window establishes no logical table capacity or
allocation end; out-of-view placement and complete initialized layout remain open.

The loader20240 now references the same named filename object. Its complete1480
compiled bytes are unchanged; one DIR32 target renames the former identical
COMDAT string to the same authenticated VA. No duplicate filename storage is
introduced. Other loader-owner function bytes/references remain unchanged.
All packed settings, ghost records, player/racer views and shared-zero backing
reuse existing canonical owners. File/image offsets, extent and14-byte record
layout are asserted; no pre-existing assertion is changed.

## Historical validation scope

The diagnostic executes the real root, FTOL,225D0 persistence, normalized RNG and
CRT RNG from complete units. Explicit service boundaries are pool create/allocate/
destroy, File_Write, sprintf, Log_Printf and exit. No source instruction falls
back into the original executable sections. Independent oracles check serialized
files, packed championship results and final settings writes. The original
post-exit stack cleanup is not observed because exit does not return; all796
bytes still participate in the comparison. The existing differing225D0 child
retains caller-saved GPR differences and one unused FP6 value after its shuffle;
this batch does not certify that child's byte identity or native filesystem/game
execution. Full workflow, preservation audits, tests, exports and the actual-index
gate are required on final inputs. Complete viewport linking, original executable
layout and exact executable equality remain unfinished.


Final-input targets are643 relocation-aware matches,430 differences and1 blocker
among1074 reconstructed entries (56 unreviewed). Unique matched code is99280
bytes,796 more than the preserved baseline. The focused root has64 references.
The75 fixtures comprise62 returns,12 guarded faults and1 modeled fatal exit;
18 independent complete-file,19 championship and58 final-settings-write oracles
check the public results. All12 fault GPR/flags/ESP values and normalized root PCs
agree with the native schedule. Coverage is203/204 root starts, with only the
nonreturning exit cleanup unobserved; all16 FTOL and47 settings-child starts are
observed. The110 complete code owners, numeric producer and current non-code
components must pass the normal completion and actual-index gate. Native shared
storage observation is a component check, not native ghost-file or game execution.
