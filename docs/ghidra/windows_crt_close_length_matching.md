# CRT close/length and preserved mode schedule

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline5c0a8e6:628 relocation-aware matches,435 differences,1 blocked among1064
reconstructed functions/1130 inventory entries. All101 complete units compile.
Baseline complete build: build/matching/8c9a997305d241b8b676bbf23205314a.

## Ownership and original evidence

Keep _close RVA6A9D0/199 bytes, _filelength787C0/138 and existing matched
_setmode76190/128 in complete decomp/src/crt_stdio.c, the crt_stdio owner.
Initial preflight also covers get_osfhandle70D40/67, mapper6F8E0/105 and
commit6FAE0/111; context preflight covers fprintf69770/55, chsize73800/359
and setmode. Logs: build/crt-descriptor-control-preflight.log and
build/crt-descriptor-context-preflight.log. Only close/mode definitions change;
length, formatter, resize, headers, assertions, profile and bindings stay intact.

Read-only Ghidra get_program_info authenticates identity before complete original
reads, decompilation, every xref and48-byte caller windows. Retained results:
build/crt-descriptor-control-ghidra.json/log (getter7,close41,length35,mapper8,
commit1 call sites) and build/crt-descriptor-context-ghidra.json/log (fprintf4,
chsize1,mode2). Each complete extent is also decoded independently with Capstone
under the corresponding candidate directory. Original mapper table4BC210/360 and
error cells4BB0B0/8 are read without changing data. Close without saving analysis.

## Producer experiments and accepted source

The current C close/length differ at two opposite CMP/Jcc encodings each.
Their behavior and earlier failed C/assembly trials remain documented in
windows_crt_descriptor_close_matching.md, windows_crt_descriptor_bounds_refinement.md
and windows_crt_file_handle_matching.md. Existing mapper/commit producer limits
remain in windows_crt_error_commit_refinement.md. No historical failure is relabeled.

Eleven corrected complete pinned-unit native group trials are retained in
build/crt-descriptor-control-native-candidates/result.json, including each full
source/object, compiler command, hashes and comparisons against every old stdio
match. All five getter/close/length/mapper/commit schedules can match together,
but regress ten established functions and are rejected. The earlier malformed
forward-declaration/table-address generator attempts remain separately retained
in crt-descriptor-control-candidates and crt-descriptor-control-symbolic-candidates;
those failures are not compiler-limit evidence. The corrected mapper uses actual
symbolic table+4 field and table+360 end references, not absolute code/data blobs.
It remains rejected because of old-match regressions, as do getter and commit.

A smaller close-only native candidate also recovers the unchanged C length
comparison, but perturbs fprintf,chsize,setmode. Twenty-three complete-unit
restoration trials are in build/crt-descriptor-context-candidates/result.json:
six existing fprintf declaration orders, five meaningful capacity/condition forms
per mode/resize helper, and seven native helper subsets. No C variant restores
all old matches. A used capacity cache restores chsize alone. Native chsize groups
introduce other regressions and are rejected; no new stack-probe declaration is
installed. Adding only the symbolic native128-byte mode schedule preserves its
existing match and restores the untouched C fprintf/chsize functions as well.

Accept native-setmode: explicit symbolic close/mode instructions and actual C/API
references, retaining the plain C _filelength body byte for byte at source level.
Mode's generated complete body is identical to its established baseline match.
No unused declarations, opcode arrays, emitted bytes, padding, source movement,
new data, guessed addresses or weakened comparisons. Pinned CL10.20.6166 builds
the complete unit with /TC /O2 /Gy /Z7 in every trial. Source comments point here.
The exact internal compiler-context cause is not established; this is a documented
source producer exception, not a claim about the historical source arrangement.

Focused current-source comparison:
build/matching/5ff8c738ad724748ad7436601783ad12/comparison.json passes all three
whole199/138/128-byte COMDATs. Close and length add337 matched bytes; mode adds
no new match. Full101-unit completion and actual-index gates protect all628 prior
matches. Expected current totals are630 matches,433 differences,1 blocked,
85,198 matched bytes (game327/library302/shared1). Required171 tests, fidelity,
DB/provenance/history/ownership/export audits and diff checks apply. Refresh DB,
SQL, inventory, registry and both dashboards from the same genuine report.

## Preserved behavior and execution checks

Close checks unsigned bounds and active bit before APIs. For descriptor1/2,
fetch handle2 before1 and suppress CloseHandle when equal. Always call real
_free_osfhnd afterward, ignoring its status, including after failed CloseHandle.
A cached nonzero API error maps after release and returns-1 while retaining the
old flags. Success reloads the live block, clears flags and returns0. Invalid
native handle/release failures retain their error writes even when close returns0.
Standard-handle publication can fail and is ignored. Error capture precedes that
publication; a later LastError does not replace close's cached error.

Length validates before three actual _lseek calls: current position, end, then
restore only if different. Only exactly-1 current position aborts. An end failure
still permits restoration; its result is returned. Restoration failure is ignored,
including its retained errno/doserrno side effects. Existing EOF clearing and
32-bit signed/unsigned positions are not normalized. Mode validates active state
before accepting4000h/8000h, modifies only text80h, returns the previous mode,
and preserves doserrno on invalid mode/descriptor. No original bug is repaired.

/tmp/probe-crt-close-length.py binds each fresh manifest, actual complete stdio
object and script hash. Reports crt-close-length-paired.json retain870 paired
cases:861 returns and9 processor/memory faults. Compare every instruction state,
memory trace, fixture/private-frame/global byte, call and result. There are no
original-code fallbacks or modeled-service faults. All starts in close,length,
mode and real _free_osfhnd execute. Seven real source functions run, also including
_lseek and _read/_write in two text/binary/write/seek/read/length/close/read sequences.
473/659 total starts execute; unexecuted support seek/read/write starts remain
explicit in the report rather than an exhaustive/native acceptance claim.

Independent oracles cover440 close,225 mode,132 length and2 sequence cases.
They check exact returns/errors/flags/handle release, API suppression and seek
counts/positions, including ignored restore failure. Fixtures cover descriptor
31/32 boundaries, closed/out-of-range slots, shared standard handles, invalid
native handles, API failures, live block replacement during standard publication,
readonly state, malformed blocks and private stack faults. The eight explicit
modeled boundaries are the still-different error mapper and handle lookup, plus
ReadFile,WriteFile,GetLastError,SetFilePointer,CloseHandle,SetStdHandle. Scripted
seek values and service responses are fixtures, not native Windows API evidence.

## Other code/data and remaining limitations

Every data/COMMON owner, header and100 other runtime units remain unchanged.
Fifty-six other stdio code payloads are exact, including mode. Two of these change
only compiler LABEL names at equal owning COMDAT offsets. The third LABEL rename
is in the existing DIFFERENT _output body, which also reorders three loads from
the same uninitialized private word [ESP+54h] into ESI/EBP/EDI, and reverses its
two padding SUBs. The three loads retain the uninitialized read; all three registers
receive the same word before the next instruction. The SUBs retain the same32-bit
result and their flags are overwritten by TEST EBP,0Ch before branch/call. All
other bytes of that2442-byte body agree. Its original2466-byte mismatch remains
explicit; no _output match or complete behavioral certification is asserted.
Existing source, history and notes are retained with superseding evidence appended.

No blocker or production-link prerequisite is resolved by this batch. Getter,
mapper, commit, tell, init and formatter producers remain different; LISA's537DC
discontiguous mapping remains blocked. Missing game definitions, native OS/game
execution, original link layout and exact source-built IGN_WIN.EXE equality remain
unfinished. Local whole-function matches do not certify the executable.

## Superseding tell/error schedule evidence

windows_crt_tell_error_schedules.md records the accepted coupled complete-unit
schedules, preserved existing matches, retained C getter limitation and fresh
comparison/execution scope. Historical rejected results above remain retained.
