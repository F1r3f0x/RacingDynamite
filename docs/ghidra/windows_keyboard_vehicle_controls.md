# Keyboard vehicle control routing

Input owns RVA21BC0, the complete1766-byte zero-argument cdecl routine at
VA00421BC0..004222A5. Its one direct caller420E88 is the established input
dispatcher20E60. Race owns the full sink42030 and gear selector44E20; scalar_math
owns461D0. This input body reuses their real production calls and the existing
held-key reader56070. No joystick replacement or partial control sink is added.
The original source filename and return value are unknown; the caller ignores
the return. Existing reconstruction symbol Input_ApplyKeyboardVehicleControls is retained.

Identity-first read-only build/keyboard-vehicle-ghidra.json authenticates target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
all487 instructions, decompilation and caller references. The complete independent
native listing is build/keyboard-vehicle-original.txt. Additional identity-first
build/keyboard-vehicle-data-ghidra.json authenticates the caller window, two
distinct readonly doubles479A30=1.5707963267949 and479A38=.25, plus road-pointer
references. Analysis changes are discarded. Named original behavior derives from
instructions, not the decompiler's incomplete live FP expressions.

No new mutable arena or capacity is declared. Existing76-byte player,484Ch racer,
256-byte held-key and road-sequence pointer backing are reused. Road records use
24-byte stride, the double at+4 for nonnegative node indices and+16 for wrapped
absolute negative indices. INT_MIN remains wrapped; unknown allocation capacity
and malformed-index fault behavior are not repaired or replaced with a bound.
Source pointer arithmetic is explicit modulo32.

Player device+8==0 runs keyboard movement/action controls and calls the full sink.
Every device value still executes the gear/latch suffix. Acceleration/brake use
bindings+1E/+1F and only exact key state1; automatic throttle requires player+18==1
and no brake. Steering keys+1C/+1D publish their key latch, heading-minus-pi/2,
50/-50 steering decay counters and-100/+100 instantaneous steering. When both
keys return zero, the signed counter approaches zero through the actual sign
helper and conversion, then instantaneous steering is cleared. Noncanonical
nonzero key states suppress that decay without activating steering.

Reverse-control flag+558 negates steering modulo32. Action+22 requires three
clear inhibit fields, becomes action2 on an ordered/unordered C0 early-time test
and clear previous action/state. Binding+23 maintains its separate edge latch.
The sink receives throttle, brake, current steering and action in native order.
Gear keys+20/+21 are edge-gated through player+28 and manual mode0; release
clears the edge latch. Mode1/nonzero gear then calls the actual indexed selector.
Every path copies the final current action52C into previous action530.

The original key-call words retain pointer-derived high24 bits, although the
real reader consumes only the low byte. The first movement key uses the selected
player pointer's upper bytes; later reads use the freshly loaded player-base
pointer's upper bytes. Exact-one and nonzero key tests remain distinct. Repeated
active/player/racer reads and cached counter stores preserve native call-boundary
mutation behavior.

## Keyboard controls in the C port

[The Windows input owner](../../decomp/src/input.c) reads the first binding
using the selected player's upper address bytes. Later reads use the player
table base. Only state 1 activates steering. State 2 can prevent the decay
step without triggering a turn. Pressing both directions writes both headings
in order and leaves the second direction active. An unordered time comparison
takes the same early-action branch as a time below 0.25.

[The comparison](../../tests/keyboard_vehicle/controls.py) exercises all
256 binding combinations, both road directions, wrapped indices, manual and
automatic gear selection, changed player state at calls and first faults.
It observes the stack distance to the control sink because earlier
[engine volume probes](windows_vehicle_control_sink_reconstruction.md#caller-frame-and-assembly-boundary)
found an alias of a deeper temporary. The sink and gear selector are modeled
at the call boundary. The real held-key and sign routines from the original
and the pinned conversion helper supply results on both sides.

[The native fixture](../../tests/keyboard_vehicle/caller.c) uses the race
dispatcher to test shifting without keyboard movement, suppressing another
shift while the key stays held and releasing the latch. It also checks the
alternate heading and four control words at the first gear read in the real
sink. That read intentionally faults in the fixture. These checks do not
prove the remaining physics, engine voice mixing, arbitrary pointer aliases
or unmasked floating-point exceptions.

## Historical reconstruction

An eight-byte scratch union provides explicit integer, double and pointer-word
views with size/high-word offset assertions. Steering decay remains ordinary C:
cache the integer as a double, call the actual sign helper, subtract and convert.
A scoped symbolic x87 exception retains the road-heading operation and the native
unordered-inclusive C0 early-action predicate. No copied instruction bytes,
forced padding, comparison masks or guessed data extents produce matching claims.
Different code remains unfinished.

## Complete-unit and component validation

The retained C-decay development build is
build/matching/13f010a3eab24b75a900d5a60b1f248f/build.json. The source body is1913
bytes versus1766 original and remains different. An earlier explicit sign-call
assembly variant is1894 bytes and passed the initial component cases; the
ordinary C expression passes the same checks and is retained. Its three saved
registers and twelve-byte locals give the native total24-byte caller depth,
including the two Root/engine scratch aliases. No native frame-pointer or final
stack-slot identity is inferred merely from that total.

The fresh component links43 actual functions from16 complete production units:
input, scalar math, race, audio, RNG and the complete selected CRT math chain.
The receipt separately lists functions actually entered. Actual key reads,
full control sink, gear selector, sign helper, conversion, voices and particle
publisher execute. Spatial sound is the sole explicit nine-slot boundary model,
checking arguments, return handles, caller registers and optional state mutation;
this does not execute the audio subsystem itself. The source side cannot execute
original instruction sections and supplies no successful replacement services.

614 cases include all256 key combinations, noncanonical key bytes2/128/255,
eleven-slot address behavior, keyboard/device branches, duplicate bindings,
wrapped road indices including INT_MIN, negative/extreme steering counters,
reverse/automatic throttle, action inhibits, early/NaN time, gear edges, latches,
rounding/precision and nonempty x87 stacks. Ten deliberate faults cover player,
racer, road, keyboard, native operands and read-only storage. Mutations at actual
key/sound/sign boundaries test cached/live pointers and state. Two scratch aliases
propagate through both caller frames into the actual engine implementation.

596 independent oracles check exact key-read order and all raw argument words,
control-sink and selector arguments, sign input, steering decay, action, auxiliary
and gear latches, and prior-action publication. Full ordered measured game
accesses/calls/fault prefixes, final fixture data, cdecl cleanup, preserved
registers and measured x87 control/status/tag/eight physical registers agree.
All full general processor states remain different. Native unmasked exceptions,
whole-game input/race acceptance, complete link layout and executable equality
remain unproven. These are component results, never function-match claims.

Source and headers outside this appended input routine/new private header and
an updated boundary comment are preserved. Both initialized numeric cells are
authenticated; old assertions, initialized data and COMMON backing remain intact.
Completion and actual-index staged comparisons must preserve all495 established
relocation-aware matches and refresh the authoritative database and both dashboards.
The new real definition can resolve the existing21BC0 link dependency; it cannot
stand in for the remaining joystick, physics, scene or track-loader bodies.
