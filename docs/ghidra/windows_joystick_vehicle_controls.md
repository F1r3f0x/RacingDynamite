# Windows joystick vehicle, pause and results input

## Identity and ownership

The authenticated Windows image has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base `0x00400000`. The zero-argument cdecl parent at RVA `0x41390`,
VA `0x00441390`, occupies a complete 3229-byte FPO extent (828 instructions).
It belongs to the reconstruction input module beside dispatcher20E60 and keyboard
parent21BC0; the actual poller459A20 remains joystick-owned. Original source
translation-unit identity is unknown.

Read-only Ghidra sessions checked program identity first and closed without saving
analysis changes. `build/joystick-vehicle-ghidra.json` retains the complete
instructions, decompilation and caller xrefs; `build/joystick-vehicle-data-ghidra.json`
retains numeric/state reads, latch xrefs and caller windows. The complete Capstone
listing is `build/joystick-vehicle-original.txt`. Call instructions at417A02
(Game_StateDispatcher) and420E83 (the input dispatcher) supply no stack arguments.
Ghidra's inferred ECX/EDX parameters propagate into the already proven
zero-argument poller; they do not establish fastcall parameters.

## Data and existing callees

| Input-owned C name suffix (`g_inputJoystick`) | Original VA | Type/value |
|---|---|---|
| AxisScale | 0047A9C0 | immutable double 0.01 |
| AngleScale | 0047A9C8 | immutable double 1.5707963267949 |
| NegativeSpan | 0047A9D0 | immutable double -100.0 |
| PositiveSpan | 0047A9D8 | immutable double 100.0 |
| EarlyTime | 0047A9E0 | immutable double 0.25 |
| TrackBias | 0047A9E8 | immutable double 1.0 |
| GearLatch | 0049499C | zero-initialized signed DWORD |
| AxisX / AxisY | 004949CC / 004949D0 | zero-initialized signed DWORDs |
| PreviousX / PreviousY | 004949D4 / 004949D8 | zero-initialized signed DWORDs |

Instruction operands and authenticated data reads establish all eleven
correspondences. Latch xrefs belong to this parent; the five mutable definitions
supply 20 bytes, and six distinct immutable definitions supply 48 bytes. They do
not alias or replace any existing backing. Original linker placement remains open.

The source reuses canonical joystick records, the 76-byte player records and
0x484C-byte racer stride, network phase, race state, 480000-byte platform surface,
CD state and RNG. The packed CD mode at639497 is the existing field at offset0xF7
of `g_gameSavedSettings`; no overlapping scalar is added. The track table at497EB8
retains its existing seven-DWORD view and unchecked index. No arena is enlarged.

Production calls are the real Joystick_PollDevices459A20, control sink42030,
indexed automatic selector44E20, spatial sound43E710, CD routines57B50/57DA0/57ED0,
Random_GetUnitFloat46180 and CRT `_ftol`6950C. The new parent has no success stub,
DOS implementation or copied instruction body. It always polls before its gates,
even when polling returns a recognized WinMM error.

## Recovered behavior

During unpaused gameplay (choice5530A8 equals zero), the routine selects device1
only when both players use modes1/3 and the active player equals one. It converts
signed X with FILD, two double multiplies, FCOS and signed span/bias, then keeps
`_ftol`'s low DWORD. Modes1/2 derive throttle/brake from signed Y; mode3 derives
them from **signed bytes** times100, clamping only negative results. Noncanonical
button values therefore remain observable.

The original split/player/device eligibility expression controls action and
auxiliary latches, but does not suppress gear handling or the sink. Button mode
uses exact-one action and auxiliary tests, with exact-zero release. Mode3 uses
Y<-50 for action, Y>50 for auxiliary set, Y<50 for release; exactly50 leaves the
auxiliary latch unchanged. Inhibits354/35C/358 clear action. The early-time test
uses x87 C0 (including unordered NaN) and requires action1, previous0 and state53C0
before promoting action to2. Previous action52C is published to530 **before**
gear handling and the full sink, unlike the keyboard parent.

Sequential mode2 gears use joystick0's absolute button1/0, even when a different
joystick was selected for motion. The global gear edge latch is2 for down and1
for up; exact-one tests and rereads govern release. Local/split sound uses the
native nine words (bank0/group4/sample2/loops0/volume0xD000/frequency22000/priority0,
X/Z floats). Manual setting1 invokes the actual automatic selector when gear is
nonzero. Auto throttle, reverse state and track style3 then adjust the sink inputs.

Paused state1 processes signed axis edges with inclusive +/-25 thresholds and
native rereads, wraps the four pause entries, and skips entry1 in network state4.
Horizontal edges select CD mode/track using actual CD/RNG code, irrespective of
pause selection. Track mode0 uses the current-track table with an upper cap;
mode-1 computes random*track_count+1 with the live x87 return before truncation.
Previous X/Y are published before exact-one button acceptance. Resume clears the
signed-positive low-DWORD width*height byte count using DWORD writes plus a byte
tail; overflow and nonpositive counts are preserved. Restart/quit selections use
the original eligibility and confirmation fields.

Choice7 separately handles unpaused result-selection edges and retry/leave
acceptance, including wrapped signed increments/decrements, credits, trial state,
early returns and paused acceptance. Other non-game choices merely return after
the relevant original gates; there is no invented menu behavior.

## Floating-point and stack reconstruction

The source is ordinary vintage C with scoped assembly for the evidenced live x87
computations and AX C0 test. FCOS and RNG arithmetic must retain their extended
intermediates. Gear sound converts Z first, loads live X before converting the
integer Z to float, then converts X; the eight-byte union gives these phases
named pointer/integer/float views. The assembly does not encode original bytes.

The first merged C action path and explicit stack sound construction produced a
deeper caller frame. Separate native button/axis paths and the single shared
scratch union let VC4.2 retain the native depth24: eight local bytes plus four
saved registers. The compiler emits the sound's nine arguments from named float
fields; no permanent extra float local or helper function is introduced. The
complete sink enters at parent ESP-44 and its engine scratch aliases remain
observable. The deeper-frame trial is retained at
`build/matching/3d3d402a10c842bb821aecdf99b4635a`; the frame assertion rejects
it (`build/joystick-vehicle-frame-negative.log`). It also changes a native
engine alias volume from33476 to0, motivating the correction.

The final complete parent emits3297 bytes against3229 original bytes. It remains
**different**, not a relocation-aware match. Physical x87 agreement and behavioral
checks do not replace the full-extent byte comparison. Processor register/flag
encodings still differ; original executable equality is not established.

## Component checks and remaining work

`/tmp/probe-joystick-vehicle.py` loads69 actual compiled function COMDATs from23
complete translation units, including real poller, race control/powertrain/camera,
CD handlers/parsers, RNG, integer/string CRT and x87 support. It erases original
executable sections in the source engine and rejects any execution fallback.
Only WinMM joyGetPosEx and mciSendStringA are supplied OS-service boundaries;
spatial sound is an explicit nine-argument component boundary. This does not
claim actual hardware or native whole-game acceptance. Source function entries
are recorded separately from the loaded closure;34 are entered in these cases.

The 1620 paired cases cover signed axes, every motion mode, both joystick choices,
split/player combinations, all gear boundaries/latches, exact and noncanonical
buttons, auxiliary threshold/release states, inhibits and NaN action times,
pause/network/CD modes and MCI error prefixes, results/credits/trial paths, signed
screen-size products/tails, six x87 control words, populated x87 stacks, real
poller errors, four memory faults, callee-induced active/racer changes, and both
engine scratch aliases. There are1115 independent control-input oracles. Ordered
game writes, calls/arguments, API requests, fault points and final observed data
agree; all measured x87 registers agree. The ordinary cdecl stack and saved GPRs
agree on returns. Full GPR/flag states are measured separately and differ; this
is not full processor-state or arbitrary concurrent-access equivalence.

`/tmp/audit-joystick-vehicle.py` checks every pre-existing input body, all98 other
runtime units, canonical data/constants, complete identity-bound instructions and
callers, all pre-existing headers, current object/probe hashes and all495 established
matches. The actual-index staged gate must rebuild the full queue and renew these
checks. Matching reports, append-only SQLite evidence and both dashboard exports
remain authoritative for counts. Whole production linking, original layout,
unmatched functions, the Lisa range blocker and final executable certification
remain unfinished.

The production-link diagnostic uses99 complete code objects, eight import
libraries and one code-free SEH metadata object. Supplying this parent removes
`_Input_PollJoystickControls` from the unresolved set, reducing it from11 to10, with no duplicate
definitions, substitute helpers or original instruction bytes. Linking still
fails; neither production layout nor executable equality is certified. The
reconstructed queue grows1001->1002, with495 matches unchanged, differences
505->506 and the single existing blocker unchanged. The added function therefore
represents validated reconstruction progress, not an added byte match.
