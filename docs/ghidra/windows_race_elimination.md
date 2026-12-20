# Elimination coordinator

Owner: existing complete race.c. Race_UpdateElimination is a void cdecl routine occupying
all1144 original bytes (312 instructions). Identity-first read-only evidence in
build/race-elimination-ghidra.json authenticates the full body/caller and complete
5552-byte mesh-unpack1D190 writer in4096/1456-byte chunks. Numeric/string evidence
is build/race-elimination-data-ghidra.json. Original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The first scan snapshots the racer count, ignores finished racers and starts the
highest lap at zero. The second scan reloads live count and remembers the last
unfinished racer below that maximum. Exactly one trailing racer proceeds except
network mode4, where event3 and mode4 force the published quitting-player index.
The index is not validated. The selected racer proceeds only for raw +/-zero in
its60C double: nonzero subnormal, infinity and NaN all suppress elimination.
The100-byte frame starts uninitialized. Its first DWORD is the candidate home;
text later reuses the same union. No initialization or separate buffer is added.

The actual log receives index, finished DWORD and the complete delay double as
cdecl varargs. Set exploded, publish one type3 request using front X/Y/front Z
scaled by1024 and FTOL, retain untouched scratch words, set delay1, then play
sample4 at the first racer's direct binary32 X/Z (not the eliminated racer's
position and not FTOL-first). Mark finished and copy the stored race position.
Single/split-screen and ordered negative timer tests retain their live reloads,
low/high DWORD store order and two existing shake cells.

Six locale strings preserve exact original text and byteC8 in Italian, including
the odd Swedish spelling. Unknown locale values skip formatting and pass the
uninitialized frame to notifications. sprintf remains unbounded, so a long name
may overwrite the return address and caller storage. Split screen publishes
notification0 then1; otherwise publish-1. Counters wrap32 bits. When exactly one
racer remains, finish every still-unfinished racer, copy positions and update
rank count using live bases/count. A negative timer clears the indexed shake
DWORD through the original pointer walk; this may exceed the existing observed
two-DWORD view. No capacity, default racer count or enlarged backing is inferred.
Mode3 publishes event3 and quitting index. Selected0 or selected1 with split==1
sets cinematic state3, debounce100 and clears timer/indexed shake.

One numeric const double479B20=1024 adds8 readonly bytes. Seven semantic char
arrays add109 writable string bytes (including NULs), matching the original
writable data: six localizations4991D0..499220 and diagnostic49922C. Compiler
inter-object alignment is inspected, without claiming original section layout.
The existing race-owned debounce DWORD4949A8 gains an authenticated correspondence;
no duplicate backing is introduced. Language uses the existing1431-byte saved
settings object plus593, not a new cell. All other mutable owners are reused.
Borrowed field and100-byte union assertions add no storage or removed assertion.

Complete-TU C produces1011 bytes. The documented symbolic native schedule emits
1144, preserving the union traffic, vararg/x87 lifetimes, live publications and
entire CFG/stack merges. All calls/branches/relocations are emitted by pinned
VC4.2; no _emit, instruction blob, padding, altered flags, unit split or trimmed
comparison is used. A rejected temporary name collided with an older unrelated
47ABE8 coefficient; its logs/source are retained in the rejected-name-collision
candidate subdirectory. The accepted479B20 owner has its distinct actual address.

Full mesh-unpack inspection confirms projection527F80 with200-byte stride,
wheel5537D0 and shadow603710 loops use the live racer count. It authenticates no
complete static allocation bound. These three storage definitions remain missing;
1D190 remains unsourced. This is concrete storage evidence, not a capacity guess.
The collision coordinator22680 stays unsourced; sourcing23620 reduces its remaining
unsourced direct children from9 to8. Production linking, original executable
layout and exact equality remain unfinished.

The fresh210-case paired receipt has201 returns,8 actual processor faults and
1 separately labeled modeled-service memory fault. All312 root instruction starts
execute in both lanes. Actual children enter FTOL429 times, Log_Printf145,
vsprintf143 and sprintf140 across four complete compiled owners. Independent
checks cover124 full elimination fixtures/service outputs and64 suppressed
fixtures/control states. Six masked x87 profiles, both signed zero delays, NaN/
nonzero delays, negative/zero counts, forced negative indices, every locale,
uninitialized unknown-locale text, long names overwriting the return address,
readonly faults, live base/count/mode mutations and wrap arithmetic are covered.
Every captured GPR/EIP/EFLAGS/x87 state, ordered access/fault, fixture/global/stack
byte and modeled call trace agrees. There is no original-code fallback.

Explicit models are the differing spatial-audio, publisher and notification
boundaries, plus _output's string/log formatting interface. Real sprintf/vsprintf
create their FILE frames, consume the modeled result and append the NUL. Real
Log_Printf runs active/inactive paths with echo/file flags zero. Its native echo/
file APIs and both wrappers' overflow-flush branches remain unexercised (48 helper
starts are uncovered); no full formatter/log/audio/notification/native-game proof
is claimed. Modeled memory faults remain distinct from processor faults.

The accepted complete object appends134 .data bytes:109 declared string bytes
and25 bytes of compiler-produced alignment; all previous6734 .data bytes remain
identical. Its .rdata adds8 semantic numeric bytes before unchanged private
literals. These object offsets do not recover original executable data layout.
Full workflow,171 tests, fidelity, source/data/ownership/provenance/history/export
audits and the normal staged rebuild protect all617 prior matches. SQLite, SQL,
inventory and both dashboards record fresh comparisons. Production linking still
has missing storage/roots; exact executable equality remains unfinished.

## Pure C port

`Race_UpdateElimination` (`0x23620`, race elimination check) now has an assembly-free C
implementation in `decomp/src/race.c`, reading `g_raceNetworkState[0]` and
preserving the `g_RaceTimer < 0.0` reset gates, localized notifications,
last-survivor finish and blowup emission. Contract `race-elimination-check-v1`
(`tracking/behavior/0x23620.json`, 14 cases, 12 mutation detections) checks
final state digests, ordered calls and a native Wine caller. Limits:
uninitialized-stack fallback when zero candidates exist, caller-saved
registers/flags and full gameplay are excluded.
