# Complete vehicle control sink

Race owns RVA42030, the complete1595-byte four-argument cdecl function at
VA00442030..0044266A. Original source names are unknown. The prior descendant
batches are described in windows_vehicle_control_sink.md; this batch recovers
the parent after all direct callees acquired source implementations.

Identity-first read-only build/control-sink-recovery-ghidra.json binds target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
all437 original instructions, decompilation and five caller references420E97,
4220CE,42355C,414B1E,441ACE. The independent complete original listing is
build/control-sink-recovery-original.txt. build/control-sink-recovery-data-ghidra.json
authenticates five64-byte caller windows, the176-byte cache and raw input DWORDs,
plus the seven-double operand window. Read-only analysis discards changes.

The canonical176-byte g_raceControlCache backing already exists and is cleared by
the original race initializer. It contains eleven16-byte records; no second
cache, inferred allocation or new capacity is supplied. The active index is read
before publication of raw first/second words at563D58/563D5C. Sentinel1F02 then
loads all four cached control words; otherwise the four incoming words are
published in order. The raw sentinel remains visible. New mutable COMMONs are
exactly the two consumed DWORDs, initially loader-zeroed. Six distinct readonly
double cells retain operand identity:47A9F0=-1.5707963267949,
47A9F8=1.5707963267949,47AA00=4.7123889803847,47AA08=2,
47AA10=100,47AA20=20. The unused47AA18 gap is not allocated.

All direct children are actual production calls: powertrain42670, transition
42EC0, model8 emitter44450, surface voice44FA0, engine voice452C0, camera42D70,
smoothing44C20, burst43320, voice resolver57AA0 and spatial sound3E710. A wrong
Ghidra prototype suggests an argument for44450; original instructions push none,
and the established source interface is void(void). The native unused return
value remains unspecified. Input's existing public declaration has the same
four-slot ABI; this opt-in header does not disturb earlier source definitions.

Full control flow retains gear-dependent throttle/mode selection, signed low32
negation, cached controls, automatic-camera thresholds, two gear change sounds,
and action1/action2 effects. State1 requires ordered energy>=100, state0,
negative countdown and no finish flag. Otherwise the warning requires state0,
nonpositive cooldown, ordered energy>20 and non-AI player. Warning cooldown30 is
immediately decremented to29. Action2 unconditionally stores state2, clears the
cooldown and emits the distinct sample15. Voice frequency is cleared only for a
nonzero valid handle. Returned handles are published through cached racer
pointers after the sound call; later counters reload live active/base state.

Scoped x87 comparisons preserve unordered C0/ZF conditions. Sound coordinates
retain original Z conversion, live X, narrowed signed low32 Z, X conversion and
narrowed signed low32 X. The actual private _ftol implementation is used. These
symbolic instructions preserve native arithmetic lifetime without copied opcode
bytes, forced padding, comparison relaxation or substituted production callees.
Complete-unit comparison, full workflow, data/caller audits and fresh component
checks are required. Different/blocked results remain unfinished; this document
does not certify original link layout or whole-executable equality.

## Camera and burst dependencies

The integrated run exposed differences in the old camera/smoothing reconstruction.
The first ordinary case in build/control-sink-paired.log shows the old camera
publishing1 before0 where the original publishes0 once. The corrected volatile
store and live reloads preserve native accesses. Identity-first
build/control-camera-ghidra.json authenticates both complete322/499-byte bodies,
all their caller references,24/56 bytes of coefficient data and the contiguous
original model-table window. Camera uses .4 at47AAB8, -1 at47AAC0 and2 at47AAC8.
Smoothing uses .01,4,.1,.3,5,0,.5 at47AC30..47AC60. All are distinct readonly
cells. Its existing twelve-entry mutable tables at492418/492478/4924D8 acquire
correspondences; all240 compiled table bytes agree. No new table backing is added.

Smoothing keeps the signed speed in the numerator after its absolute comparison,
uses element11 for AI thresholds, reloads the racer base at the original phase,
compares the extended zoom before spilling and halves the divisor for zero or
unordered C3. The direct-assignment path writes the high then low DWORD of the
unaligned camera double. Explicit union/size assertions preserve those views.
The previous C expression could split/read/reorder table data and lose physical
FP lifetime; native symbolic arithmetic preserves the original sequence.

The burst's earlier documented physical-FP limitation becomes visible at a
subsequent guarded sink X read. build/control-guard-fp-debug.log isolates the
first divergence at burst return: native physical FP6 retains integer17, previous
source retains-45. Identity-first build/control-burst-fp-ghidra.json authenticates
the complete790-byte child and its callers. Native443553..443584 keeps the
scaled RNG live across the active/base reload, FILD racer+5B8 and FADDP, then
calls actual _ftol. Restoring this sequence removes the premature binary64 spill
and preserves particle output; the source is852 versus790 bytes, still different.
The former burst body and all historical receipts remain in Git/build history.

## Caller frame and assembly boundary

The initial complete sink with C float argument locals uses40 total stack bytes
before zero-argument calls versus20 native. A real engine ghost pointer into
its scratch then changes optional volume from33476 to0, recorded in
build/control-sink-negative-scratch.log against whole-unit
build/matching/c5a5bb52e2ed49eb96ae02e4826f0ac1/build.json. Matching final values
on ordinary fixtures would miss that behavior. The retained implementation uses
one scoped symbolic sound-call sequence, building the two float argument slots
with PUSH/FILD/FSTP and seven normal DWORD slots before the actual production
call, then restoring ESP. Comparison status stays in AX; the small camera index
calculation shares that scope to avoid an additional addressable C temporary.

The retained caller has PUSH EBP, a four-byte local and three additional saved
registers:20 bytes total. Its engine calls therefore use the native incoming ESP
and both engine scratch slots remain at the original absolute addresses. Four
low/high-word and split-screen scratch aliases are exercised in the integrated
run. No guessed addresses, copied instruction bytes, naked byte blobs or forced
padding establish that result. The complete sink is1592 versus1595 original
bytes and remains different. Camera is337/322 and smoothing523/499, also different.

## Fresh component validation

The retained development build is
build/matching/b56374efc6014d7d954c2eed449f9146/build.json. Its adjacent
control-sink-paired.json binds243 original/source cases,10 deliberate faults,
four root scratch-alias cases and221 independent control/cache/callee-argument
oracles. The linked component contains39 actual functions from14 whole compiled
units, including the CRT remainder/conversion/RNG paths, particle publisher,
voice resolver and all sink children. The receipt lists the functions actually
entered, separately from the linked closure. Spatial sound is one explicit
nine-argument component boundary: arguments, return handle, caller-register
clobbers and caller-visible mutation are checked, but its audio internals are
not executed in this component. No other successful service models or source
execution fallback into original instruction sections is supplied.

All ordered measured game accesses, calls, fault prefixes and final fixture data,
cdecl cleanup, preserved registers and full measured x87 control/status/tag/eight
physical registers agree. All243 full general processor states differ. The
independent oracle verifies incoming raw/sentinel publication, cache contents,
signed throttle/mode choice and camera/smoothing arguments; it does not model
successful descendant services.

control-camera-paired.json separately checks275 cases,11 faults and240 independent
camera/rational smoothing oracles against the two actual functions in race.c.
It exercises progress boundaries, finish suppression, negative/countdown/NaN
conditions, all twelve model records, local/AI/device branches, signed speed,
zero/nonfinite height and alternate precision/rounding. No service model executes.
control-burst-paired.json checks117 cases/seven faults/73 particle oracles with
zero full physical x87 differences, compared with111 in the earlier batch.
Fresh standalone powertrain625, selector305, surface252 and engine428 cases also
pass after the complete-unit changes. These checks do not certify arbitrary
unmasked native FP exceptions or whole-game startup/audio/race acceptance.

The source outside the three repaired descendants and the appended sink remains
unchanged; all old layout assertions and named initialized data are preserved.
VC4.2 reschedules several other differing bodies after new declarations; fresh
strict completion/staged comparisons must protect every established495 match.
The Lisa region blocker, all differing routines, final executable section layout
and whole-file equality remain unfinished. The sink supplies its real definition
for production linking; no stub/helper substitution closes an unresolved symbol.
