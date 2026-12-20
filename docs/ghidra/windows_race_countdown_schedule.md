# Native countdown register and x87 schedule

Owner: `decomp/src/race_countdown.c`, `Race_UpdateCountdown`, RVA `0x20D10`, VA
`0x420D10`, complete 325-byte cdecl procedure. Authenticated executable SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Complete original procedure SHA-256:
`27e2c28f89b3280587a29808dad99cff0ac33e38c28d6bc14e97108de4ef74bb`.
The original source filename remains unknown. This work preserves the public
name, declarations, storage owners, numeric data and layout assertions.

## Authentication and callers

A fresh discard-only Ghidra session checked `get_program_info` and the target
hash before reading the entire procedure, its xrefs/calls and a 64-byte caller
window. Independent reads from the authenticated PE agree with every returned
byte. `Game_StateDispatcher` at RVA `0x172B0` calls the no-argument procedure
at VA `0x417475`. The original children remain the actual `_ftol`, timer,
racer-timing reset, lap updater and resolution selector, with no substitute
helper or repaired success check. Evidence is retained in
`/tmp/ignition-countdown-evidence.json` and its launcher script; the batch
index under `build/countdown-native-schedule/` binds the retained trial records.
The existing `windows_race_countdown_matching.md` describes the state and
numeric evidence; its historical 339-byte comparison is not a current match.

## Complete translation-unit experiments

The starting production C body is 339 bytes. A total of 112 complete-owner
pinned-VC++4.2 trials explore typed memory views, locals and barriers, processor
flags, branch order, equivalent wraparound arithmetic, switches and single-test
control flow. Five rejected wide-integer trials fail to compile because their
trial spelling uses an unavailable typedef; corrected vintage `__int64` forms
compile but do not match. These failures are investigation artifacts, separate
from the production queue's zero blockers.

| Retained directory under build | Trials |
| --- | ---: |
| countdown-c-trials | 18 |
| countdown-processor-trials | 24 |
| countdown-native-schedule-trials | 12 |
| countdown-branch-trials | 25 |
| countdown-control-trials | 32 |
| countdown-final-control-trials | 1 |

Each results.json retains the complete comparison, command, source/object
hashes, relocations and disassembly; each trial retains its complete source,
object and compiler log. Whole owners use the locked compiler and SDK. No
instruction initializer, copied library object, emitted byte directive, filler,
new callee or comparison change is used.

Three final forms match all 325 bytes and all references: while/for variants
that leave their body by goto, and the simpler adopted negative if/goto form.
Their compiled code SHA-256 is
`23abe918cad812859d0e41d0aac32546de2d8c34b3f38c1f70c878eda3496d01`.
Production uses `/O2` and the evidenced per-owner `/G5`; the trial's explicit
`/Ot` is already implied by `/O2`. This local result does not qualify the
compiler flags universally or change the profile's unqualified status.

## Recovered source requirements

`/G5` recovers the original separate integer loads and compare/test operations,
including the state, split-screen fields and trial counter. The other complete
translation units retain their existing processor choices.

A read-only unsigned 32-bit view of the elapsed-time cell preserves the native
MOV EAX timestamp, MOV ECX elapsed, SUB EAX,ECX sequence. Subtraction still wraps
as a DWORD before its signed conversion for FILD. Read-only signed views of
the clock and trial count recover the original direct memory FILD operations.
The shared volatile declarations are unchanged. These views introduce no new
backing or addresses: the full comparison proves the actual distinct reads,
widths, order and references rather than assuming that casting a qualifier
away preserves those properties under arbitrary compilers or flags. Future
changes must preserve this established complete match.

The floating countdown comparison remains before the store of its rounded
binary64 timer: FCOM, FSTP global, FNSTSW, TEST. A temporary-fence experiment
recovered the integer load pair but forced a local binary64 spill and moved
the comparison after rounding; that candidate is rejected. Arithmetic equivalence
or a convenient extent does not excuse a changed x87 precision boundary.

The inner guard uses `if (!(timer >= boundary))`, followed by its forced-start
calculation and a goto to common publication. The timer/reset path follows the
guard. This yields the native JE to reset, signed FILD clock, FSUBR skip,
FCHS, real `_ftol`, elapsed store and JMP past the timer/reset calls. Unordered
values follow the forced-start calculation, as the native AH bit test requires.
A positive if/else form has the same size with 40 differing bytes: its blocks
are reversed. It is rejected in favor of the complete matching form.

The ordinary local racer pointer stays in EAX. The one empty `__asm { }`
publication barrier prevents VC++ from moving its base load after state=2,
without the former volatile local's private stack spill. This is a documented
compiler scheduling exception; it emits no machine instructions. The native
order is timer=-1, load racer base, state=2, racer field+0x4844=10. Neither a
new null guard nor an extra mutable publication is added.

The finish comparison remains ordered >=120, with its original short circuit
field reads and ignored graphics result. The positive trial-count path still
performs its second signed read, live delta addition, real QWORD `_ftol`
conversion and low-DWORD publication. No NaN/overflow clamp or DWORD-FISTP
replacement is introduced. The original counter wrap, signed timestamp bugs,
precision, call order and failure behavior remain in the complete code.

## Native frame and limits

The compiler emits the native four-byte frame automatically. Original FPO:
`(RVA=0x20D10, size=325, locals=1, parameters=0, flags=15)`.
The source .debug$F row is `(0,325,1,0,15)` with its real DIR32NB relocation
to `_Race_UpdateCountdown`. No frame metadata producer, code patch, label mapping,
range truncation, address correspondence or weakened assertion is added.

A focused relocation-aware function match establishes this complete procedure,
not a matching executable. Full workflow completion, the actual-index gate and
fresh link must preserve all established matches and runtime contributions.
Original executable layout, whole-file equality and native game acceptance
remain unfinished.

## Recovering the countdown publication in C

The dispatcher calls the 325-byte procedure at VA 0x420D10 from 0x417475
without stack arguments. The common start path resets the double timer,
loads the first racer's base, publishes game state 2 and writes 10 at base
offset 0x4844. The load precedes the global state store even when the data
locations alias. Both entry paths reach this sequence.

The earlier reconstruction captured the racer base and used an empty
assembly block between that load and the global store. In ordinary C the
lifetime that reproduces the sequence is the address of the DWORD receiving
10. Capture it in the start branch, publish the game state and write through
the captured pointer. The offset and its volatile four-byte access follow
the original instructions. The field's original name remains unknown.

Of 80 complete-owner publication controls, 43 have the original 325 bytes
and operands, including the hybrid reference. Capturing the final field
address preserves the production object's symbol definitions, initialized
storage and FPO row. Extending named record views to the finish path changes
the x87 comparison and status test. The C++ source spelling with default
linkage emits 333 bytes, and the explicit C-linkage C++ control emits 344.
The pinned production C frontend emits all 325. This supports the choice of
frontend for this reconstruction while leaving the original language open.

Twelve normal alias fixtures and 50 guarded cases exercise the common
publication sequence up to the call to Race_UpdateLapTimes. The original
and candidate agree on registers, flags, observed reads, faults and page
contents. The complete relocated procedure hashes to
`27e2c28f89b3280587a29808dad99cff0ac33e38c28d6bc14e97108de4ef74bb`.
Commands, complete sources, objects, authenticated caller evidence and
fixture results are under `build/countdown-state-publication`.
